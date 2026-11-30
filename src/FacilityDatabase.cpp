// Purpose: Loads validated facilities and exposes ordered display, custom-hash ID search,
//          name and category searches, and the facility category report.
// Author: Rami Badr (category report draft by Aqani)
#include "FacilityDatabase.h"
#include "TextUtils.h"
#include <fstream>
#include <iomanip>
#include <ostream>
#include <sstream>

namespace {
// Returns the first accepted building spelling without changing internal spaces.
std::string canonicalBuilding(const std::string& reference,
                              const std::vector<std::string>& acceptedBuildings) {
    const std::string key = TextUtils::normalizeKey(reference);
    for (const std::string& building : acceptedBuildings) {
        if (TextUtils::normalizeKey(building) == key) return TextUtils::trim(building);
    }
    return "";
}

// Formats a percentage with exactly one decimal place without changing the stream's state.
std::string oneDecimalPercent(std::size_t part, std::size_t total) {
    std::ostringstream text;
    text << std::fixed << std::setprecision(1)
         << 100.0 * static_cast<double>(part) / static_cast<double>(total) << '%';
    return text.str();
}

// Pads a report cell to a minimum width so columns line up for typical names.
std::string padded(const std::string& text, std::size_t width) {
    return text.size() >= width ? text + ' ' : text + std::string(width - text.size(), ' ');
}
}

// Lets the hash table enforce its positive-capacity requirement.
FacilityDatabase::FacilityDatabase(std::size_t capacity) : table(capacity) {}

// Loads complete lines, reports rejected records, and treats a missing file as empty.
FacilityLoadSummary FacilityDatabase::loadFromFile(
    const std::string& filename,
    const std::vector<std::string>& acceptedBuildings,
    std::ostream& output
) {
    table = HashTable(table.capacity());
    FacilityLoadSummary summary;
    std::ifstream input(filename);
    if (!input) {
        output << "Error: cannot open facility file '" << filename << "'.\n";
        displayLoadSummary(filename, summary, output);
        return summary;
    }
    summary.opened = true;

    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (TextUtils::isBlankOrComment(line)) continue;
        auto reject = [&](const std::string& reason) {
            ++summary.rejected;
            output << "Warning: " << filename << ':' << lineNumber << ": " << reason << '\n';
        };

        const std::vector<std::string> fields = TextUtils::splitFields(line);
        if (fields.size() != 4) {
            reject("expected exactly four pipe-delimited fields");
            continue;
        }
        if (fields[0].empty() || fields[1].empty() || fields[2].empty() || fields[3].empty()) {
            reject("empty required field");
            continue;
        }

        const std::string id = normalizeFacilityId(fields[0]);
        if (!isValidFacilityId(id)) {
            reject("invalid facility ID; use F followed by exactly three digits");
            continue;
        }
        const std::string building = canonicalBuilding(fields[2], acceptedBuildings);
        if (building.empty()) {
            reject("unknown building '" + fields[2] + "'");
            continue;
        }

        Facility facility{id, fields[1], building, canonicalCategory(fields[3])};
        HashTable::InsertResult result = table.insert(facility);
        if (result == HashTable::InsertResult::Inserted) {
            ++summary.accepted;
        } else if (result == HashTable::InsertResult::DuplicateId) {
            reject("duplicate facility ID '" + id + "'");
        } else {
            reject("invalid facility ID; use F followed by exactly three digits");
        }
    }

    if (input.bad()) output << "Error: could not finish reading facility file '" << filename << "'.\n";
    displayLoadSummary(filename, summary, output);
    return summary;
}

// A rejected record cannot register a category because only accepted records are scanned.
std::string FacilityDatabase::canonicalCategory(const std::string& category) const {
    const std::string key = TextUtils::normalizeKey(category);
    for (const Facility& facility : table.records()) {
        if (TextUtils::normalizeKey(facility.category) == key) return facility.category;
    }
    return category;
}

// Uses the table's current values rather than expected sample totals.
void FacilityDatabase::displayLoadSummary(const std::string& filename,
                                         const FacilityLoadSummary& summary,
                                         std::ostream& output) const {
    output << filename << ": accepted=" << summary.accepted << " rejected=" << summary.rejected << ' ';
    table.displayDiagnostics(output);
    output << '\n';
}

// Traverses accepted file order, independently of collision-bucket order.
void FacilityDatabase::displayAll(std::ostream& output) const {
    if (table.size() == 0) output << "No facilities are loaded.\n";
    for (const Facility& facility : table.records()) {
        displayFacility(facility, output);
        output << '\n';
    }
    output << "Total facilities: " << table.size() << '\n';
}

// Validates search input before using the custom ID hash table.
void FacilityDatabase::displaySearchById(const std::string& id, std::ostream& output) const {
    const std::string key = normalizeFacilityId(id);
    if (!isValidFacilityId(key)) {
        output << "Invalid facility ID. Use F followed by exactly three digits.\n";
        return;
    }
    const Facility* facility = findById(key);
    if (facility == nullptr) output << "Facility " << key << " was not found.\n";
    else displayFacility(*facility, output);
}

// Name searches may scan because only the ID requires the custom hash table.
void FacilityDatabase::displaySearchByName(const std::string& query, std::ostream& output) const {
    const std::string key = TextUtils::normalizeKey(query);
    if (key.empty()) {
        output << "Error: facility name cannot be blank.\n";
        return;
    }
    std::size_t matches = 0;
    for (const Facility& facility : table.records()) {
        if (TextUtils::normalizeKey(facility.name).find(key) == std::string::npos) continue;
        displayFacilityLine(facility, output);
        ++matches;
    }
    if (matches == 0) {
        output << "No facilities found with a name matching '" << TextUtils::trim(query) << "'.\n";
    }
    output << "Matches: " << matches << '\n';
}

// Category searches compare the complete category, never a partial substring.
void FacilityDatabase::displaySearchByCategory(const std::string& category, std::ostream& output) const {
    const std::string key = TextUtils::normalizeKey(category);
    if (key.empty()) {
        output << "Error: facility category cannot be blank.\n";
        return;
    }
    std::size_t matches = 0;
    for (const Facility& facility : table.records()) {
        if (TextUtils::normalizeKey(facility.category) != key) continue;
        displayFacilityLine(facility, output);
        ++matches;
    }
    if (matches == 0) {
        output << "No facilities found in category '" << TextUtils::trim(category) << "'.\n";
    }
    output << "Matches: " << matches << '\n';
}

// Keeps categories in first-accepted order; stored categories already use the first spelling.
std::vector<CategoryCount> FacilityDatabase::categoryCounts() const {
    std::vector<CategoryCount> groups;
    for (const Facility& facility : table.records()) {
        const std::string key = TextUtils::normalizeKey(facility.category);
        std::size_t index = 0;
        while (index < groups.size() && TextUtils::normalizeKey(groups[index].category) != key) ++index;
        if (index == groups.size()) groups.push_back(CategoryCount{facility.category, 0});
        ++groups[index].count;
    }
    return groups;
}

// Computes every percentage from loaded data and never divides when no facilities exist.
void FacilityDatabase::displayCategoryReport(std::ostream& output) const {
    const std::size_t total = table.size();
    output << "Facility Category Report\n";
    if (total == 0) {
        output << "No facilities are available.\n"
               << "Total: 0\n";
        return;
    }
    const std::vector<CategoryCount> groups = categoryCounts();
    std::size_t width = 8;
    for (const CategoryCount& group : groups) {
        if (group.category.size() + 2 > width) width = group.category.size() + 2;
    }
    output << padded("Category", width) << padded("Count", 7) << "Percentage\n";
    for (const CategoryCount& group : groups) {
        output << padded(group.category, width) << padded(std::to_string(group.count), 7)
               << oneDecimalPercent(group.count, total) << '\n';
    }
    output << padded("Total", width) << padded(std::to_string(total), 7)
           << oneDecimalPercent(total, total) << '\n';
}

// ID searches never scan the full record sequence.
const Facility* FacilityDatabase::findById(const std::string& id) const {
    return table.find(id);
}

// Counts only accepted, unique facility IDs.
std::size_t FacilityDatabase::size() const {
    return table.size();
}

// Keeps diagnostics available without exposing mutable table storage.
std::size_t FacilityDatabase::capacity() const {
    return table.capacity();
}

// Rejected duplicates and invalid references do not add collisions.
std::size_t FacilityDatabase::collisions() const {
    return table.collisions();
}

// Reuses the table's insertion-ordered record storage.
const std::vector<Facility>& FacilityDatabase::records() const {
    return table.records();
}
