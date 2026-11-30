# Purpose: Tests the actual Final application with scripted menu input.
# Author: Rami Badr
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    """Runs isolated menu cases without changing the instructor's data files."""
    app = Path(sys.argv[1]).resolve()
    root = Path(__file__).resolve().parents[1]
    data = root / "data"
    originals = {path.name: hashlib.sha256(path.read_bytes()).hexdigest() for path in data.glob("*.txt")}
    passed = 0

    with tempfile.TemporaryDirectory(prefix="menu-cases-", dir=app.parent) as temporary:
        work = Path(temporary)

        def run(name, commands, expected=(), rejected=(), ordered=(), directory=None,
                arguments=None, exit_code=0):
            """Checks exit status, output markers, and their required ordering."""
            nonlocal passed
            args = arguments if arguments is not None else ([] if directory is None else [str(directory)])
            result = subprocess.run([str(app), *args], input=commands, text=True,
                                    capture_output=True, cwd=root, timeout=10)
            output = result.stdout + result.stderr
            if result.returncode != exit_code:
                raise RuntimeError(f"{name}: exit {result.returncode}, expected {exit_code}\n{output}")
            markers = ("Goodbye.", *expected) if exit_code == 0 else expected
            for marker in markers:
                if marker not in output:
                    raise RuntimeError(f"{name}: missing {marker!r}\n{output}")
            for marker in rejected:
                if marker in output:
                    raise RuntimeError(f"{name}: unexpected {marker!r}\n{output}")
            offset = 0
            for marker in ordered:
                position = output.find(marker, offset)
                if position < 0:
                    raise RuntimeError(f"{name}: missing or out-of-order {marker!r}\n{output}")
                offset = position + len(marker)
            print(f"PASS: {name}")
            passed += 1
            return output

        summaries = (
            "buildings.txt: 7 accepted, 0 rejected",
            "connections.txt: 6 accepted, 0 rejected",
            "facilities.txt: accepted=10 rejected=0 capacity=17 entries=10 collisions=0",
            "departments.txt: 7 accepted, 0 rejected",
        )
        menu_lines = (
            "1. View all facilities", "2. Search facility by ID", "3. Search facility by name",
            "4. Search facility by category", "5. View campus graph", "6. Display graph counts and degrees",
            "7. Find reachable buildings (BFS)", "8. Find shortest path (BFS)", "9. Add department",
            "10. Search department", "11. Display department hierarchy", "12. Preorder traversal",
            "13. Postorder traversal", "14. Level-order traversal", "15. Department statistics",
            "16. Facility category report", "17. Graph connectivity report", "0. Exit")
        run("startup_order_and_menu", "0\n", expected=(
            *summaries, *menu_lines), ordered=(*summaries, *menu_lines))
        run("all_facilities", "1\n0\n", expected=("ID: F001", "ID: F010", "Total facilities: 10"))
        run("facility_found", "2\n f004 \n0\n", expected=(
            "ID: F004\nName: Computer Lab A\nBuilding: Science Building\nCategory: Computer Lab",))
        run("facility_missing", "2\nf999\n0\n", expected=("Facility F999 was not found.",))
        for value in ("", "   ", "A001", "F01", "F0001", "F0A1", "F001suffix"):
            run("facility_invalid_" + repr(value), f"2\n{value}\n2\nf004\n0\n",
                expected=("Invalid facility ID.", "ID: F004"))
        run("graph_adjacency_order", "5\n0\n", expected=(
            "Library: Student Union, Business Building", "Observatory: (no connections)"))
        run("graph_counts_and_degrees", "6\n0\n", expected=(
            "Total buildings: 7", "Total connections: 6", "Library: 2", "Student Union: 3", "Observatory: 0"))
        run("bfs_connected", "7\n library \n0\n", expected=("Reachable: 6 of 7 buildings",), ordered=(
            "Library (distance 0)", "Student Union (distance 1)", "Business Building (distance 1)",
            "Science Building (distance 2)", "Gym (distance 2)", "Engineering Building (distance 3)"))
        run("bfs_isolated", "7\nOBSERVATORY\n0\n", expected=("Observatory (distance 0)", "Reachable: 1 of 7 buildings"))
        run("bfs_unknown_recovery", "7\nMissing Building\n6\n0\n", expected=(
            "unknown building 'Missing Building'", "Total buildings: 7"))
        run("bfs_blank", "7\n   \n0\n", expected=("building name cannot be blank",))
        run("bfs_internal_spaces", "7\nStudent  Union\n0\n", expected=("unknown building 'Student  Union'",))

        run("department_root_search", "10\n university \n0\n", expected=(
            "Department: University\nParent: None\nChildren: 2\nDepth: 0",))
        run("department_leaf_search", "10\n COMPUTER science \n0\n", expected=(
            "Department: Computer Science\nParent: College of Engineering\nChildren: 0\nDepth: 2",))
        run("department_missing", "10\nHistory\n0\n", expected=('Department "History" not found.',))
        run("department_blank_search", "10\n   \n0\n", expected=("department name cannot be blank",))
        hierarchy = ("University\n    College of Engineering\n        Computer Science\n"
                     "        Electrical Engineering\n    College of Science\n        Mathematics\n        Physics\n")
        preorder = ("University\nCollege of Engineering\nComputer Science\nElectrical Engineering\n"
                    "College of Science\nMathematics\nPhysics\n")
        run("department_hierarchy", "11\n0\n", expected=(hierarchy,))
        run("department_plain_preorder", "12\n0\n", expected=(preorder,), rejected=("    College of Engineering\n",))
        run("department_add_child", "9\nRobotics Lab\ncomputer science\n10\nrobotics lab\n11\n0\n",
            expected=('Added "Robotics Lab" under "Computer Science"', "Depth: 3", "hierarchy (8 departments)"))
        run("department_duplicate", "9\nCOMPUTER SCIENCE\nUniversity\n11\n0\n",
            expected=("duplicate department name", "hierarchy (7 departments)"))
        run("department_unknown_parent", "9\nRobotics\nMissing Parent\n0\n",
            expected=('parent department not found "Missing Parent"',))
        run("department_blank_add", "9\n  \n0\n", expected=("department name cannot be blank",),
            rejected=("Enter parent department name:",))
        run("department_blank_parent", "9\nRobotics\n   \n0\n", expected=("parent name cannot be blank",))

        empty = root / "testdata" / "facility-empty"
        run("all_empty", "1\n5\n6\n11\n12\n0\n", directory=empty, expected=(
            "buildings.txt: 0 accepted, 0 rejected", "connections.txt: 0 accepted, 0 rejected",
            "facilities.txt: accepted=0 rejected=0 capacity=17 entries=0 collisions=0",
            "departments.txt: 0 accepted, 0 rejected", "Total facilities: 0", "No buildings are loaded.",
            "The department tree is empty."))
        run("empty_add_root", "9\nSchool of Music\n10\nschool of music\n12\n0\n", directory=empty,
            expected=('Added "School of Music" as the root department.', "Parent: None\nChildren: 0\nDepth: 0"),
            rejected=("Enter parent department name:",))
        run("empty_root_then_child", "9\nSchool of Music\n9\nJazz Studies\nschool of music\n10\nJazz Studies\n0\n",
            directory=empty, expected=('Added "Jazz Studies" under "School of Music"', "Depth: 1"))
        invalid = root / "testdata" / "integration-invalid"
        output = run("invalid_records_recover", "5\n6\n1\n2\nf014\n7\nLIBRARY\n11\n12\n0\n", directory=invalid,
            expected=("buildings.txt: 3 accepted, 2 rejected", "connections.txt: 1 accepted, 5 rejected",
                      "facilities.txt: accepted=2 rejected=5 capacity=17 entries=2 collisions=1",
                      "departments.txt: 3 accepted, 7 rejected", "Library: Student Union",
                      "Observatory: (no connections)", "Total facilities: 2", "Category: Classroom",
                      "Reachable: 2 of 3 buildings", "University\nCollege\nLate Parent\n"))
        if output.count("WARNING: ") + output.count("Warning: ") != 19:
            raise RuntimeError("invalid_records_recover: expected one warning for each of 19 rejected records")
        run("collision_summary_in_app", "1\n2\nf014\n0\n", directory=root / "testdata" / "hash-collision",
            expected=("facilities.txt: accepted=3 rejected=2 capacity=17 entries=3 collisions=2",
                      "Name: Second Collision Facility", "Total facilities: 3"))

        components = root / "testdata" / "graph-components"
        run("disconnected_north_pair", "7\nnorth hub\n0\n", directory=components,
            expected=("North Hub (distance 0)", "South Hub (distance 1)", "Reachable: 2 of 5 buildings"),
            rejected=("East Wing (distance", "West Wing (distance", "Lone Tower (distance"))
        run("disconnected_east_pair", "7\nEast Wing\n0\n", directory=components,
            expected=("East Wing (distance 0)", "West Wing (distance 1)", "Reachable: 2 of 5 buildings"),
            rejected=("North Hub (distance", "South Hub (distance"))
        run("custom_isolated_building", "7\nLone Tower\n0\n", directory=components,
            expected=("Lone Tower (distance 0)", "Reachable: 1 of 5 buildings"))
        run("general_tree_unsorted_sibling_order", "12\n10\nCampus Offices\n0\n", directory=components,
            expected=("Campus Offices\nZeta Unit\nZeta Child\nAlpha Unit\nBeta Unit\n",
                      "Parent: None\nChildren: 3\nDepth: 0"))

        windows = work / "windows data"
        windows.mkdir()
        for path in data.glob("*.txt"):
            content = path.read_bytes().replace(b"\r\n", b"\n").replace(b"F004|", b"f004|")
            (windows / path.name).write_bytes(content.replace(b"\n", b"\r\n"))
        run("crlf_and_directory_spaces", "2\nf004\n7\nLibrary\n12\n0\n", directory=windows,
            expected=(*summaries, "ID: F004", "Building: Science Building", "Reachable: 6 of 7 buildings", preorder))
        missing = work / "missing-files"
        missing.mkdir()
        run("all_files_missing", "1\n6\n11\n0\n", directory=missing, expected=(
            "Could not open file buildings.txt", "Could not open file connections.txt", "cannot open facility file",
            "could not open", "departments.txt: 0 accepted, 0 rejected", "Total facilities: 0", "Total buildings: 0"))
        missing_departments = work / "missing-departments"
        missing_departments.mkdir()
        for path in data.glob("*.txt"):
            if path.name != "departments.txt":
                (missing_departments / path.name).write_bytes(path.read_bytes())
        run("missing_department_add_root", "9\nReplacement Root\n10\nReplacement Root\n0\n",
            directory=missing_departments, expected=("departments.txt: 0 accepted, 0 rejected",
            'Added "Replacement Root" as the root department.', "Parent: None\nChildren: 0\nDepth: 0"),
            rejected=("Enter parent department name:",))
        missing_buildings = work / "missing-buildings"
        missing_buildings.mkdir()
        for path in data.glob("*.txt"):
            if path.name != "buildings.txt":
                (missing_buildings / path.name).write_bytes(path.read_bytes())
        run("missing_buildings_reference_recovery", "6\n1\n10\nUniversity\n0\n", directory=missing_buildings,
            expected=("buildings.txt: 0 accepted, 0 rejected", "connections.txt: 0 accepted, 6 rejected",
                      "facilities.txt: accepted=0 rejected=10 capacity=17 entries=0 collisions=0",
                      "departments.txt: 7 accepted, 0 rejected", "Total facilities: 0",
                      "Department: University\nParent: None\nChildren: 2\nDepth: 0"))
        reserved = work / "department-named-none"
        reserved.mkdir()
        for name in ("buildings.txt", "connections.txt", "facilities.txt"):
            (reserved / name).write_text("", encoding="utf-8")
        (reserved / "departments.txt").write_text("NONE|NONE\nChild|NONE\n", encoding="utf-8")
        run("existing_parent_named_none", "10\nChild\n12\n0\n", directory=reserved,
            expected=("departments.txt: 2 accepted, 0 rejected", "Parent: NONE\nChildren: 0\nDepth: 1", "NONE\nChild\n"))

        # Final features on the instructor data.
        run("name_search_duplicates", "3\n  room 101 \n0\n", expected=(
            "F005 | Room 101 | Engineering Building | Classroom\n"
            "F007 | Room 101 | Business Building | Classroom\nMatches: 2",))
        run("name_search_partial_case", "3\nLAB\n0\n", expected=(
            "F004 | Computer Lab A |", "F006 | Computer Lab B |", "Matches: 2"))
        run("name_search_none", "3\nCafeteria\n0\n", expected=(
            "No facilities found with a name matching 'Cafeteria'.", "Matches: 0"))
        run("name_search_blank", "3\n   \n1\n0\n", expected=(
            "facility name cannot be blank", "Total facilities: 10"))
        run("category_search_case", "4\n computer LAB \n0\n", expected=(
            "F004 | Computer Lab A | Science Building | Computer Lab\n"
            "F006 | Computer Lab B | Engineering Building | Computer Lab\nMatches: 2",))
        run("category_search_none", "4\nCafeteria\n0\n", expected=(
            "No facilities found in category 'Cafeteria'.", "Matches: 0"))
        run("category_search_blank", "4\n\n0\n", expected=("facility category cannot be blank",))
        run("shortest_path_three", "8\n library \nengineering building\n0\n", expected=(
            "Shortest path:\nLibrary\nStudent Union\nScience Building\nEngineering Building\n"
            "Number of connections: 3",))
        run("shortest_path_tie_uses_neighbor_order", "8\nLibrary\nGym\n0\n", expected=(
            "Shortest path:\nLibrary\nStudent Union\nGym\nNumber of connections: 2",),
            rejected=("Business Building\nGym",))
        run("shortest_path_same_building", "8\nLibrary\nLIBRARY\n0\n", expected=(
            "Shortest path:\nLibrary\nNumber of connections: 0",))
        run("shortest_path_no_route", "8\nLibrary\nObservatory\n0\n", expected=(
            "No path exists between Library and Observatory.",))
        run("shortest_path_unknown_start", "8\nMissing Hall\nLibrary\n6\n0\n", expected=(
            "unknown start building 'Missing Hall'", "Total buildings: 7"))
        run("shortest_path_unknown_destination", "8\nLibrary\nMissing Hall\n0\n", expected=(
            "unknown destination building 'Missing Hall'",))
        run("shortest_path_blank", "8\n  \n0\n", expected=("building name cannot be blank",))
        run("postorder", "13\n0\n", expected=(
            "Computer Science\nElectrical Engineering\nCollege of Engineering\nMathematics\nPhysics\n"
            "College of Science\nUniversity\n",))
        run("level_order", "14\n0\n", expected=(
            "Level 0: University\nLevel 1: College of Engineering, College of Science\n"
            "Level 2: Computer Science, Electrical Engineering, Mathematics, Physics\n",))
        run("department_statistics", "15\n0\n", expected=(
            "Total departments: 7\nLeaf departments: 4\nTree height: 2\n",))
        run("statistics_after_add", "9\nData Science\nComputer Science\n15\n0\n", expected=(
            "Total departments: 8\nLeaf departments: 4\nTree height: 3\n",))
        run("category_report", "16\n0\n", expected=(
            "Library                  2      20.0%", "Classroom                3      30.0%",
            "Recreation               1      10.0%", "Total                    10     100.0%"))
        run("connectivity_report", "17\n0\n", expected=(
            "Total buildings: 7\nTotal connections: 6\nHighest degree (3): Student Union\n"
            "Isolated buildings: Observatory\nConnected components: 2",))
        run("empty_final_reports", "13\n14\n15\n16\n17\n3\nRoom\n8\nA\nB\n0\n", directory=empty, expected=(
            "The department tree is empty.", "Total departments: 0\nLeaf departments: 0\nTree height: N/A",
            "No facilities are available.\nTotal: 0", "No buildings are loaded.", "Matches: 0"))
        run("root_only_statistics", "9\nSolo Department\n15\n0\n", directory=empty, expected=(
            "Total departments: 1\nLeaf departments: 1\nTree height: 0",))
        final = root / "testdata" / "final-features"
        run("final_fixture_load_crlf", "0\n", directory=final, expected=(
            "buildings.txt: 6 accepted, 1 rejected", "duplicate building 'GAMMA HALL'",
            "self-connection on 'Beta Hall'", "duplicate connection between 'Delta Hall' and 'Gamma Hall'",
            "connections.txt: 6 accepted, 2 rejected", "facilities.txt:7: empty required field",
            "facilities.txt:8: empty required field", "accepted=5 rejected=2 capacity=17 entries=5 collisions=0",
            'line 4: duplicate department name "ARTS"', "departments.txt: 7 accepted, 1 rejected"))
        run("final_fixture_own_tie_path", "8\nalpha hall\nDELTA HALL\n0\n", directory=final, expected=(
            "Shortest path:\nAlpha Hall\nGamma Hall\nDelta Hall\nNumber of connections: 2",),
            rejected=("Alpha Hall\nBeta Hall\nDelta Hall",))
        run("final_fixture_degree_tie_report", "17\n0\n", directory=final, expected=(
            "Highest degree (3): Alpha Hall, Delta Hall\nIsolated buildings: Lone Tower\nConnected components: 2",))
        run("final_fixture_category_capitalization", "16\n4\nlab\n2\nf002\n3\n#7\n0\n", directory=final, expected=(
            "Study Space  2      40.0%", "Lab          2      40.0%", "Dining       1      20.0%",
            "Total        5      100.0%", "F004 | Lab Annex | Delta Hall | Lab",
            "ID: F002\nName: Quiet Room\nBuilding: Beta Hall\nCategory: Study Space", "F003 | Room #7 | Gamma Hall | Lab"),
            rejected=("LAB ", "study space "))
        run("final_fixture_tree", "13\n14\n15\n0\n", directory=final, expected=(
            "Music\nArts\nBiology\nChemistry\nPhysics\nSciences\nCampus\n",
            "Level 2: Music, Biology, Chemistry, Physics",
            "Total departments: 7\nLeaf departments: 4\nTree height: 2\nMaximum number of children: 3"))
        ties = root / "testdata" / "graph_ties"
        run("graph_ties_path_and_report", "8\nAlpha Hall\nDelta Tower\n17\n0\n", directory=ties, expected=(
            "Shortest path:\nAlpha Hall\nBeta Center\nDelta Tower\nNumber of connections: 2",
            "Highest degree (2): Alpha Hall, Beta Center, Gamma Lab, Delta Tower\n"
            "Isolated buildings: None\nConnected components: 1"))
        run("repeated_operations_after_errors", "abc\n\n3\n\n99\n8\nNowhere\nGym\n8\nLibrary\nGym\n3\nRoom 101\n0\n",
            expected=("Invalid menu choice.", "facility name cannot be blank", "unknown start building 'Nowhere'",
                      "Library\nStudent Union\nGym\nNumber of connections: 2", "Matches: 2"))

        for value in ("", " ", "abc", "-1", "18", "1abc", "1.5", "2147483648", "1 2"):
            run("invalid_menu_" + repr(value), value + "\n6\n0\n",
                expected=("Invalid menu choice.", "Total buildings: 7"))
        for name, commands in (("eof_at_menu", ""), ("eof_at_id", "2\n"), ("eof_at_bfs", "7\n"),
                               ("eof_at_department", "9\n"), ("eof_at_parent", "9\nRobotics\n"), ("eof_at_name", "3\n"), ("eof_at_category", "4\n"), ("eof_at_path_start", "8\n"), ("eof_at_path_destination", "8\nLibrary\n")):
            run(name, commands)
        run("exit_without_final_newline", "0")
        run("blank_directory_argument", "", arguments=[" "], exit_code=1, expected=("cannot be blank",))
        run("extra_arguments", "", arguments=["first", "second"], exit_code=1, expected=("Usage:",))

    after = {path.name: hashlib.sha256(path.read_bytes()).hexdigest() for path in data.glob("*.txt")}
    if originals != after:
        raise RuntimeError("Instructor data changed during menu operations")
    print(f"All {passed} integrated menu cases passed; instructor data unchanged.")


if __name__ == "__main__":
    main()
