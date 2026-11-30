// Purpose: Coordinates campus file loading and the Final console menu.
// Author: Rami Badr
#include "CampusGraph.h"
#include "DepartmentLoader.h"
#include "DepartmentMenu.h"
#include "DepartmentTree.h"
#include "FacilityDatabase.h"
#include "TextUtils.h"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
// Builds paths from the selected directory without machine-specific locations.
std::string dataPath(const std::string& directory, const std::string& filename) {
    const char last = directory.back();
    return directory + ((last == '/' || last == '\\') ? "" : "/") + filename;
}

// Keeps exactly the Final menu numbering (Section 6.9), including option 0 for exit.
void displayMenu() {
    std::cout << "\nCampus Navigation Menu\n"
              << "1. View all facilities\n"
              << "2. Search facility by ID\n"
              << "3. Search facility by name\n"
              << "4. Search facility by category\n"
              << "5. View campus graph\n"
              << "6. Display graph counts and degrees\n"
              << "7. Find reachable buildings (BFS)\n"
              << "8. Find shortest path (BFS)\n"
              << "9. Add department\n"
              << "10. Search department\n"
              << "11. Display department hierarchy\n"
              << "12. Preorder traversal\n"
              << "13. Postorder traversal\n"
              << "14. Level-order traversal\n"
              << "15. Department statistics\n"
              << "16. Facility category report\n"
              << "17. Graph connectivity report\n"
              << "0. Exit\n"
              << "Choose an option: ";
}

// Reads one prompted line; returns false at end of input so the caller can stop safely.
bool promptLine(const std::string& prompt, std::string& line) {
    std::cout << prompt;
    return static_cast<bool>(std::getline(std::cin, line));
}
}

// Loads modules in dependency order and delegates operations to their owners.
int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: campus [data-directory]\n";
        return 1;
    }
    const std::string dataDirectory = argc == 2 ? argv[1] : "data/";
    if (TextUtils::trim(dataDirectory).empty()) {
        std::cerr << "The data directory cannot be blank.\n";
        return 1;
    }
    std::cout << "Smart Campus Navigation and Facility Analytics System\n"
              << "Data directory: " << dataDirectory << '\n';

    CampusGraph graph;
    FacilityDatabase facilities;
    DepartmentTree departments;
    graph.loadBuildings(dataPath(dataDirectory, "buildings.txt"), "buildings.txt");
    graph.loadConnections(dataPath(dataDirectory, "connections.txt"), "connections.txt");
    std::vector<std::string> acceptedBuildings;
    for (int index = 0; index < graph.buildingCount(); ++index) {
        acceptedBuildings.push_back(graph.buildingName(index));
    }
    facilities.loadFromFile(dataPath(dataDirectory, "facilities.txt"), acceptedBuildings, std::cout);
    DepartmentLoader::load(dataPath(dataDirectory, "departments.txt"), departments, std::cout);

    while (true) {
        displayMenu();
        std::string line;
        if (!std::getline(std::cin, line)) break;
        std::istringstream input(line);
        int choice = -1;
        if (!(input >> choice) || !(input >> std::ws).eof() || choice < 0 || choice > 17) {
            std::cout << "Invalid menu choice. Enter a whole number from 0 to 17.\n";
            continue;
        }
        if (choice == 0) break;

        switch (choice) {
            case 1:
                facilities.displayAll(std::cout);
                break;
            case 2:
                if (promptLine("Facility ID: ", line)) facilities.displaySearchById(line, std::cout);
                break;
            case 3:
                if (promptLine("Facility name: ", line)) facilities.displaySearchByName(line, std::cout);
                break;
            case 4:
                if (promptLine("Facility category: ", line)) facilities.displaySearchByCategory(line, std::cout);
                break;
            case 5:
                graph.displayGraph();
                break;
            case 6:
                graph.displayCountsAndDegrees();
                break;
            case 7:
                bfsReachableInteractive(graph);
                break;
            case 8:
                shortestPathInteractive(graph);
                break;
            case 9:
                DepartmentMenu::addDepartment(departments, std::cin, std::cout);
                break;
            case 10:
                DepartmentMenu::searchDepartment(departments, std::cin, std::cout);
                break;
            case 11:
                DepartmentMenu::displayHierarchy(departments, std::cout);
                break;
            case 12:
                departments.printPreorder(std::cout);
                break;
            case 13:
                departments.printPostorder(std::cout);
                break;
            case 14:
                departments.printLevelOrder(std::cout);
                break;
            case 15:
                departments.printStatistics(std::cout);
                break;
            case 16:
                facilities.displayCategoryReport(std::cout);
                break;
            case 17:
                graph.displayConnectivityReport();
                break;
        }
    }
    std::cout << "Goodbye.\n";
    return 0;
}
