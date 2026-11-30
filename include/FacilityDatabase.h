#ifndef FACILITY_DATABASE_H
#define FACILITY_DATABASE_H

#include "HashTable.h"
#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

struct FacilityLoadSummary {
    bool opened = false;
    std::size_t accepted = 0;
    std::size_t rejected = 0;
};

class FacilityDatabase {
public:
    explicit FacilityDatabase(std::size_t capacity = HashTable::DEFAULT_CAPACITY);

    FacilityLoadSummary loadFromFile(const std::string& filename,
                                    const std::vector<std::string>& acceptedBuildings,
                                    std::ostream& output);

    void displayAll(std::ostream& output) const;

    void displaySearchById(const std::string& id, std::ostream& output) const;

    void displaySearchByName(const std::string& query, std::ostream& output) const;

    void displaySearchByCategory(const std::string& category, std::ostream& output) const;

    void displayCategoryReport(std::ostream& output) const;

    const Facility* findById(const std::string& id) const;

    std::size_t size() const;

    std::size_t capacity() const;

    std::size_t collisions() const;

    const std::vector<Facility>& records() const;

private:
    HashTable table;

    std::string canonicalCategory(const std::string& category) const;

    void displayLoadSummary(const std::string& filename, const FacilityLoadSummary& summary,
                            std::ostream& output) const;
};

#endif
