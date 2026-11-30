#include "FacilityDatabase.h"
#include "TextUtils.h"
#include <fstream>
#include <iomanip>
#include <ostream>

namespace {
std::string canonicalBuilding(const std::string& reference,
                              const std::vector<std::string>& acceptedBuildings) {
    const std::string key = TextUtils::normalizeKey(reference);
    for (const std::string& building : acceptedBuildings) {
        if (TextUtils::normalizeKey(building) == key) return TextUtils::trim(building);
    }
    return "";
}
}

FacilityDatabase::FacilityDatabase(std::size_t capacity) : table(capacity) {}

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

std::string FacilityDatabase::canonicalCategory(const std::string& category) const {
    const std::string key = TextUtils::normalizeKey(category);
    for (const Facility& facility : table.records()) {
        if (TextUtils::normalizeKey(facility.category) == key) return facility.category;
    }
    return category;
}

void FacilityDatabase::displayLoadSummary(const std::string& filename,
                                         const FacilityLoadSummary& summary,
                                         std::ostream& output) const {
    output << filename << ": accepted=" << summary.accepted << " rejected=" << summary.rejected << ' ';
    table.displayDiagnostics(output);
    output << '\n';
}

void FacilityDatabase::displayAll(std::ostream& output) const {
    if (table.size() == 0) output << "No facilities are loaded.\n";
    for (const Facility& facility : table.records()) {
        displayFacility(facility, output);
        output << '\n';
    }
    output << "Total facilities: " << table.size() << '\n';
}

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

void FacilityDatabase::displaySearchByName(const std::string& query, std::ostream& output) const {
    const std::string key = TextUtils::normalizeKey(query);
    if (key.empty()) {
        output << "Error: facility name cannot be blank.\n";
        return;
    }
    std::size_t matches = 0;
    for (const Facility& facility : table.records()) {
        if (TextUtils::normalizeKey(facility.name).find(key) == std::string::npos) continue;
        if (matches == 0) output << "Facilities whose name contains \"" << TextUtils::trim(query) << "\":\n";
        displayFacility(facility, output);
        output << '\n';
        ++matches;
    }
    if (matches == 0) output << "No facilities found with a name containing \"" << TextUtils::trim(query) << "\".\n";
    else output << "Matches found: " << matches << '\n';
}

void FacilityDatabase::displaySearchByCategory(const std::string& category, std::ostream& output) const {
    const std::string key = TextUtils::normalizeKey(category);
    if (key.empty()) {
        output << "Error: category cannot be blank.\n";
        return;
    }
    std::size_t matches = 0;
    for (const Facility& facility : table.records()) {
        if (TextUtils::normalizeKey(facility.category) != key) continue;
        if (matches == 0) output << "Facilities in category \"" << facility.category << "\":\n";
        displayFacility(facility, output);
        output << '\n';
        ++matches;
    }
    if (matches == 0) output << "No facilities found in category \"" << TextUtils::trim(category) << "\".\n";
    else output << "Matches found: " << matches << '\n';
}

void FacilityDatabase::displayCategoryReport(std::ostream& output) const {
    const std::size_t total = table.size();
    output << "Facility Category Report\n";
    if (total == 0) {
        output << "No facilities exist.\n"
               << "Total facilities: 0\n";
        return;
    }
    std::vector<std::string> names;
    std::vector<std::string> keys;
    std::vector<std::size_t> counts;
    for (const Facility& facility : table.records()) {
        const std::string key = TextUtils::normalizeKey(facility.category);
        std::size_t index = 0;
        while (index < keys.size() && keys[index] != key) ++index;
        if (index == keys.size()) {
            names.push_back(facility.category);
            keys.push_back(key);
            counts.push_back(0);
        }
        ++counts[index];
    }
    const std::ios::fmtflags oldFlags = output.flags();
    const std::streamsize oldPrecision = output.precision();
    output << std::fixed << std::setprecision(1);
    for (std::size_t i = 0; i < names.size(); ++i) {
        const double percent = 100.0 * static_cast<double>(counts[i]) / static_cast<double>(total);
        output << names[i] << ": " << counts[i] << " (" << percent << "%)\n";
    }
    output.flags(oldFlags);
    output.precision(oldPrecision);
    output << "Total facilities: " << total << '\n';
}

const Facility* FacilityDatabase::findById(const std::string& id) const {
    return table.find(id);
}

std::size_t FacilityDatabase::size() const {
    return table.size();
}

std::size_t FacilityDatabase::capacity() const {
    return table.capacity();
}

std::size_t FacilityDatabase::collisions() const {
    return table.collisions();
}

const std::vector<Facility>& FacilityDatabase::records() const {
    return table.records();
}
