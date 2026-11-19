import subprocess
import sys


def check(name, commands, expected):
    result = subprocess.run(
        [sys.argv[1]], input=commands, text=True, capture_output=True, timeout=10
    )
    actual = result.stdout.splitlines()
    if result.returncode != 0 or result.stderr or len(actual) != len(expected):
        raise AssertionError(f"{name}: unexpected process result: {result!r}")
    for index, (line, wanted) in enumerate(zip(actual, expected), 1):
        matches = line.startswith("error: ") if wanted == "<error>" else line == wanted
        if not matches:
            raise AssertionError(
                f"{name}, output line {index}: expected {wanted!r}, got {line!r}"
            )
    print(f"OK: {name}")


check(
    "sample, ordering and inspection",
    """add scooter s1 Spark 2.5 8
add bike b1 City 7
add helmet h1 Safe
add dock d1 Station 10.0
energy
list
report
add bike b2 brokenX 7
report
novice
count_novice
quit
""",
    ["12.5", "b1 City", "d1 Station", "h1 Safe", "s1 Spark",
     "items: 4, energy: 12.5", "<error>", "items: 4, energy: 12.5",
     "b1 City", "s1 Spark", "2"],
)

check(
    "numeric errors preserve state and execution continues",
    """add scooter s1 Spark 2.5 8
add dock d1 Station abc
report
add bike b1 City 11
report
add bike b1 City 6
novice
count_novice
quit
""",
    ["<error>", "items: 1, energy: 2.5", "<error>", "items: 1, energy: 2.5",
     "b1 City", "s1 Spark", "2"],
)

check(
    "focus lifetime and reused id with shared model still alive",
    """show_focus
add scooter s1 Shared 2.5 8
add scooter s2 Shared 4 5
focus s1
show_focus
focus missing
show_focus
remove missing
show_focus
remove s1
show_focus
add scooter s1 Shared 3 7
show_focus
focus s1
show_focus
energy
quit
""",
    ["expired", "s1 Shared", "<error>", "s1 Shared", "<error>", "s1 Shared",
     "expired", "expired", "s1 Shared", "7.0"],
)

check(
    "all item types, novice threshold and cars",
    """add bike b5 City 5
add bike b6 City 6
add ebike e1 Electric 1.5 10
add car a1 Toyota Corolla 6
add helmet h1 brokenHelmet
add dock d1 brokenDock 0
novice
count_novice
energy
report
add car a2 Toyota Corolla 11
add car a2 BROKENbrand Corolla 7
add car a2 Toyota preBROKENpost 7
report
quit
""",
    ["a1 Toyota Corolla", "b6 City", "e1 Electric", "3", "1.5",
     "items: 6, energy: 1.5", "<error>", "<error>", "<error>",
     "items: 6, energy: 1.5"],
)

invalid_commands = [
    "add", "add plane p1 Plane", "add bike b1 City", "add bike b1 City 7 extra",
    "add helmet h2 Safe extra", "list extra", "novice extra", "energy extra",
    "report extra", "count_novice extra", "focus", "remove", "show_focus extra",
    "quit extra", "unknown", "add dock d1 Dock -1", "add dock d1 Dock nan",
    "add dock d1 Dock inf", "add dock d1 Dock 1e999", "add dock d1 Dock 2x",
    "add bike b1 City 0", "add bike b1 City 6.5", "add bike b1 City 9999999999999",
    "add scooter s1 BrOkEnX 1 8", "add ebike e1 preBROKENpost 1 8",
    "add car a1 Toyota Corolla", "add car a1 Toyota Corolla 7 extra",
    "add car a1 Toyota Corolla abc", "add car a1 Toyota Corolla 0",
    "add car a1 Toyota Corolla 11", "add car a1 Toyota Corolla 6.5",
    'add car "" Toyota Corolla 7', 'add car a1 "" Corolla 7',
    'add car a1 Toyota "" 7', "add car h1 Toyota Corolla 7",
    "add helmet h1 Safe", 'add helmet h2 ""',
]
check(
    "invalid commands never mutate fleet",
    "add helmet h1 Safe\n" + "\n".join(invalid_commands) + "\nreport\nlist\n",
    ["<error>"] * len(invalid_commands) + ["items: 1, energy: 0.0", "h1 Safe"],
)

check(
    "quoted names, whitespace, scientific notation and EOF",
    '\n   \nadd scooter s1 "City Model" 2.5e0 6\r\n'
    'add car a1 "Land Rover" "Range Rover" 10\n'
    'rent a1 "0012" "000345"\nlist\nenergy\ncount_novice\n',
    ["rented: a1 Land Rover Range Rover", "a1 Land Rover Range Rover",
     "s1 City Model", "2.5", "2"],
)

check(
    "car rental accepts exact and leading-zero documents without changing fleet",
    """add car a1 Toyota Corolla 7
add car a2 Kia Rio 5
focus a2
rent a1 1234 567890
rent a1 0012 000345
rent a2 0000 000000
show_focus
list
novice
count_novice
energy
report
quit
""",
    ["rented: a1 Toyota Corolla", "rented: a1 Toyota Corolla",
     "rented: a2 Kia Rio", "a2 Kia Rio", "a1 Toyota Corolla", "a2 Kia Rio",
     "a1 Toyota Corolla", "1", "0.0", "items: 2, energy: 0.0"],
)

invalid_rentals = [
    "rent", "rent a1", "rent a1 1234", "rent a1 1234 567890 extra",
    'rent a1 "" 567890', "rent a1 123 567890", "rent a1 12345 567890",
    "rent a1 12a4 567890", "rent a1 +123 567890", "rent a1 -123 567890",
    "rent a1 1.23 567890", 'rent a1 "12 4" 567890',
    'rent a1 1234 ""', "rent a1 1234 56789", "rent a1 1234 5678901",
    "rent a1 1234 56789a", "rent a1 1234 +12345", "rent a1 1234 -12345",
    "rent a1 1234 123.45", 'rent a1 1234 "12 456"',
    "rent missing 1234 567890", "rent b1 1234 567890",
    "rent s1 1234 567890", "rent e1 1234 567890",
    "rent h1 1234 567890", "rent d1 1234 567890",
]
check(
    "rental errors preserve fleet and focus and execution continues",
    "add car a1 Toyota Corolla 7\nadd bike b1 City 6\n"
    "add scooter s1 Spark 2.5 8\nadd ebike e1 Electric 1.5 6\n"
    "add helmet h1 Safe\nadd dock d1 Station 10\nfocus a1\n"
    + "\n".join(invalid_rentals)
    + "\nshow_focus\nreport\ncount_novice\nrent a1 0012 000345\nlist\n",
    ["<error>"] * len(invalid_rentals)
    + ["a1 Toyota Corolla", "items: 6, energy: 14.0", "4",
       "rented: a1 Toyota Corolla", "a1 Toyota Corolla", "b1 City",
       "d1 Station", "e1 Electric", "h1 Safe", "s1 Spark"],
)

check(
    "car focus expires on removal and rental does not revive reused id",
    """add car a1 Toyota Corolla 7
add car a2 Toyota Corolla 5
focus a1
show_focus
remove a1
show_focus
rent a1 1234 567890
add car a1 Toyota Corolla 8
show_focus
rent a1 0012 000345
show_focus
focus a1
show_focus
count_novice
report
quit
""",
    ["a1 Toyota Corolla", "expired", "<error>", "expired",
     "rented: a1 Toyota Corolla", "expired", "a1 Toyota Corolla", "1",
     "items: 2, energy: 0.0"],
)

check(
    "exact assignment example",
    """add scooter S-1 ModelX 2.5 8
add bike B-1 City 4
add scooter S-2 brokenX 1.0 9
add helmet H-1 Pro
add dock D-1 Hub 10.0
list
novice
energy
quit
""",
    ["<error>", "B-1 City", "D-1 Hub", "H-1 Pro", "S-1 ModelX",
     "S-1 ModelX", "12.5"],
)

check("empty fleet", "list\nnovice\ncount_novice\nenergy\nreport\nshow_focus\n",
      ["0", "0.0", "items: 0, energy: 0.0", "expired"])
check("quit stops input", "quit\nenergy\n", [])
print("All 12 console scenarios passed")
