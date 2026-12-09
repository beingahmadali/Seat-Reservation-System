# Seat Reservation System

A standard C++17 console-based application built for the **Programming Fundamentals** semester project (**Deadline: December 15, 2026**)[cite: 1, 2]. The system manages seat reservations, cancellations, seat availability display, fare calculations, file persistence, and activity logging using modular C++ code[cite: 2, 4, 5].

---

## Team Members & Responsibilities

- **Muhammad Ahmad Ali** _(Team Lead)_: `src/main.cpp`, `src/file_io.h`, `src/file_io.cpp` — menu loop, input validation, file loading/saving, append-mode logging, `try/catch` exception handling, dynamic memory (`new` / `delete []`), and module integration[cite: 2, 5, 22].
- **Muhammad Momin**: `src/booking.cpp` — seat booking, cancellation, fare & discount calculation, ticket search, and recursive counting.
- **Muhammad Mudassir**: `src/display_stats.cpp` — 2-D seat map display, row/column boundary checks, 1-D summary statistics, and summary reporting.

---

## Folder & File Structure

````text
seat-reservation-system/
├── src/
│   ├── types.h              # Shared constants, enum class types, and nested structs
│   ├── file_io.h            # Declarations for file I/O, logging, and input validation
│   ├── file_io.cpp          # File read/write, system.log append, exceptions, dynamic arrays
│   ├── booking.h            # Declarations for booking, fare, search, cancel, and recursion
│   ├── booking.cpp          # Booking and cancellation logic, fares, search, recursion
│   ├── display_stats.h      # Declarations for seat map rendering and statistics
│   ├── display_stats.cpp    # 2-D seat grid display, bounds validation, 1-D array statistics
│   └── main.cpp             # Main do-while + switch menu and program flow
├── data/
│   ├── seats.txt            # Initial seat layout / map file
│   ├── bookings.csv         # Saved reservation records in a readable table
│   └── system.log           # Append-only activity and error log
├── .gitignore               # Ignores build artifacts (.exe, .o, temporary files)
└── README.md                # Project overview, team roles, structure, and technical stack

## Build and Run

Open a terminal in the project root folder.

### 1. Compile the program

Run this command when you first build the program or after changing source code:

```powershell
g++ -std=c++17 src/main.cpp src/booking.cpp src/file_io.cpp -o seat-reservation.exe
````

### 2. Run the program

```powershell
.\seat-reservation.exe
```

The selected operation depends on the active function call in `src/main.cpp`:

- **Place a new booking:** keep `bookSeat("B-101");` uncommented and `searchBooking();` commented. This is the current setting. Enter the requested seat and passenger details; the booking is saved in `data/bookings.csv`.
- **Search existing bookings:** comment out `bookSeat("B-101");` and uncomment `searchBooking();`. Then compile again and run the executable. Enter a booking ID, CNIC, passenger name, or contact number to search.

The compile command creates the executable; it does not run the program. Use the run command after compiling.

# Expected Output:

```text
    SEAT RESERVATION SYSTEM  (C++17)

==================================================
[1] Bus Reservation
[2] Train Reservation
[3] Airline Reservation
[4] Search (Ticket ID / CNIC)
[5] Occupancy and Revenue Report
[6] Save All Records and Exit

---

Enter choice (1-6): \_

If I press [1] then:
--- Bus Sub-Menu --- {B-101 ISL-LHR}
[1] View schedules
[2] Show seat grid
[3] Book a seat (choose row and column)
[4] Auto-allocate seats (recursive finder)
[5] Cancel a reservation
[6] Back to main menu

Then IF I Press 2 for Show Seat Grid then:
Seat Grid for B-101 (Islamabad-Lahore) - Standard: 2500 | Executive: 3250
Col 1 Col 2 Col 3 Col 4
Row A [ A1 ] [ XX ] [ A3 ] [ A4 ]
Row B [ B1 ] [ B2 ] [ B3 ] [ B4 ]
Row C [ C1 ] [ C2 ] [ C3 ] [ C4 ]

Legend: [A1] = Available [XX] = Booked

```
