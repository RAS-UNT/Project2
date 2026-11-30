PROJECT 2 - SMART CAMPUS NAVIGATION AND FACILITY ANALYTICS

Repository: https://github.com/RAS-UNT/Project2

PURPOSE AND STATUS
C++17 console application that loads campus data files and lets a user look up
facilities (by ID, name, or category), explore building connections, find
reachable buildings and shortest routes with BFS, browse and extend the
department hierarchy, and view facility-category and graph-connectivity
reports. All Milestone 1 and Final features are integrated in the 17-option
Final menu and verified locally (WSL/GCC). Execution on an actual UNT CSE CELL
machine must be confirmed with the CELL CHECK commands below.

MODULE OWNERS
Rami Badr: facilities, custom ID hash table, ID/name/category search, category
  report, and shared application integration (menu, tests, documentation).
Sulav Bhattarai: CampusGraph, building/connection loading, BFS reachability,
  shortest path, and the graph connectivity report.
Aqani: department tree, loading, menu actions, postorder/level-order traversals,
  department statistics, and department component tests.
See CONTRIBUTIONS.txt for completed tasks and integration fixes.

BUILD AND RUN WITH CMAKE
From the project root, with a C++17 compiler and CMake 3.10 or newer:
  cmake -S . -B build
  cmake --build build
  ./build/campus
  ./build/campus testdata/hash-collision
  ./build/campus testdata/integration-invalid
  ./build/campus testdata/final-features

Run tests:
  cd build
  ctest --output-on-failure
  cd ..

Nine component/startup suites are always registered. A working Python 3
interpreter adds the tenth suite, containing 92 full-application menu cases.

BUILD AND TEST WITHOUT CMAKE ON LINUX
The application itself needs only a C++17 compiler:
  mkdir -p build
  g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/*.cpp -o build/campus
  ./build/campus

For all component and menu checks, using GCC and Python 3:
  bash tests/run_linux_checks.sh

The script builds under build/linux and runs the four component executables,
the collision fixture, and all 92 application menu cases. You can also run:
  python3 tests/MenuIntegrationTests.py build/linux/campus

STARTUP AND DATA
The optional argument selects a data directory; the default is data/ relative
to the working directory. Run from the project root for the default files.
Startup loads buildings.txt, connections.txt, facilities.txt, departments.txt
in that order. Facilities refer only to accepted graph building names.
Warnings show filename, physical line, and rejection reason. Each file has an
accepted/rejected summary; facilities also show capacity, entries, collisions.
Missing files are treated as empty without stopping the remaining startup/menu.
All counts and search results come from accepted input records.

The four instructor files in data/ remain unchanged. Own static fixtures live
in testdata/. Generated CRLF and menu-test inputs stay under ignored build/.
Department menu additions affect memory only and disappear when the app exits.

FINAL MENU (exact Section 6.9 numbering)
  1. View all facilities
  2. Search facility by ID
  3. Search facility by name
  4. Search facility by category
  5. View campus graph
  6. Display graph counts and degrees
  7. Find reachable buildings (BFS)
  8. Find shortest path (BFS)
  9. Add department
  10. Search department
  11. Display department hierarchy
  12. Preorder traversal
  13. Postorder traversal
  14. Level-order traversal
  15. Department statistics
  16. Facility category report
  17. Graph connectivity report
  0. Exit

Names accept spaces and ignore capitalization and surrounding whitespace;
internal spaces remain significant. ID inputs normalize to uppercase F plus
exactly three digits. ID search distinguishes invalid input, valid not found,
and a complete matching record. Name search (3) lists every facility whose
name contains the entered text, ignoring case, so a complete name such as
Room 101 returns both Room 101 facilities. Category search (4) matches the
complete category ignoring case. Both list ID | Name | Building | Category in
file order followed by "Matches: N"; zero matches print a message and 0.

The graph preserves neighbor insertion order; BFS includes the starting
building at distance zero and prints its reachable count out of all buildings.
Shortest path (8) prints one building per line and the number of connections;
same start and destination gives 0, unknown buildings are named, unreachable
destinations print a no-path message, and ties follow neighbor insertion order.

A department added to an empty tree becomes the root without a parent prompt.
Otherwise enter an existing parent. Hierarchy output (11) indents four spaces
per depth; preorder (12) prints the same order without indentation. Postorder
(13) lists children before parents; level-order (14) uses a queue and prints
one depth level per line. Statistics (15) show total departments, leaf
departments, tree height, and the maximum number of children; an empty tree
shows zeros and height N/A, and a root-only tree has 1 leaf and height 0.

The category report (16) groups categories ignoring capitalization with the
first accepted spelling, shows each count and a one-decimal percentage, and
the total; with no facilities it says none are available and shows total 0.
The connectivity report (17) shows total buildings and connections, every
building tied for the highest degree, isolated buildings (or None), and the
number of connected components.

Invalid menu input reports an error and returns to the menu. Enter one whole
number from 0 to 17. Closing input also exits normally.

HASH FUNCTION AND COLLISIONS
Normalized IDs use a custom character hash:
  h = (31 * h + unsigned character value) % capacity, starting at zero
Capacity defaults to the named constant 17 and counts buckets, not a record
limit. Separate chains grow dynamically. One accepted insertion into a
nonempty bucket counts as one collision; duplicate/invalid IDs add none.
ID lookup scans only its bucket. The read-only accepted record list is used
for display and category spelling, not as a replacement for hashed ID lookup.

testdata/hash-collision uses F001, f014, and F027 in the same bucket. Run:
  ./build/campus testdata/hash-collision
The real startup summary includes:
  accepted=3 rejected=2 capacity=17 entries=3 collisions=2

GRAPH AND TREE REPRESENTATIONS
CampusGraph uses an adjacency list, updating both endpoints and counting each
edge once. BFS uses a queue and marks visited at enqueue. DepartmentTree is a
general tree with a vector of owned children per node, not a binary tree.
Shortest path is a BFS that records each building's parent when it is first
enqueued and rebuilds the path backward from the destination. Postorder is
recursive; level-order uses std::queue. Reports are computed from loaded data.
See design_document.txt for rationale, validation, and complexity details.

DIRECTORY LAYOUT
  include/           Module headers only
  src/               Implementations and main.cpp
  data/              Four unchanged instructor starter files
  testdata/          Collision, facility, department, integration, and
                     final-features (CRLF line endings) fixtures
  tests/             Component tests, menu tests, Linux test script
  CMakeLists.txt     Libraries, application, and test targets
  README.txt
  CONTRIBUTIONS.txt
  design_document.txt
  test_results.txt
  CODE_REVIEW.txt    Documented teammate code review (TEAM-4)
  .gitignore         Excludes builds, binaries, and editor files

VERIFICATION AND SUBMISSION
Local WSL/GCC and Windows/MSVC checks do not count as actual CELL execution.
See test_results.txt for recorded results and remaining verification.
Before submitting, commit/push the final source, test on CELL, and create the
ZIP from that committed source so required files match the GitHub repository.
Do not include executables or build directories.

CELL CHECK
After connecting to an actual UNT CSE CELL machine, use the final main branch.
For a fresh checkout:
  git clone https://github.com/RAS-UNT/Project2.git Project2-check
  cd Project2-check

Or upload and unzip the submission ZIP, then cd into Project2.
Minimal build and run on CELL:
  g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/*.cpp -o campus
  ./campus
  ./campus testdata/final-features

For an existing clean checkout instead, enter that directory and update it:
  git switch main
  git pull --ff-only origin main

Then record the machine, revision, compiler, and actual result:
  hostname
  git rev-parse --short HEAD
  g++ --version
  bash tests/run_linux_checks.sh

The script requires GCC and Python 3. If Python 3 is unavailable, use the direct
application build above, run its menu manually, and run the C++ component tests
through CMake when available. Do not label WSL output as a CELL result.
