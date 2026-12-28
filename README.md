## Seat Reservation System

A C++17 console application for managing seat reservations across bus, train, and airline schedules. Users can view schedules and seat grids, make or cancel bookings, and search active bookings. Schedule and booking data are loaded from and saved to files; the application also appends events to a system log.

## Team Members & Responsibilities

- **Muhammad Ahmad Ali** _(Team Lead)_: `src/main.cpp`, `src/file_io.h`, `src/file_io.cpp` — menu loop, input handling, file loading/saving, logging, exception handling, dynamic memory, and module integration.
- **Muhammad Momin**: `src/booking.cpp` — seat booking, cancellation, fare calculation, booking search, and recursive active-booking counting.
- **Muhammad Mudassir**: `src/display_stats.cpp` — seat-grid display, boundary checks, tickets, and summary reports.

## Project Structure

```text
Seat-Reservation-System/
├── src/
│   ├── types.h              # Shared constants, enum classes, and structs
│   ├── main.cpp             # Startup, menus, admin panel, and program flow
│   ├── gui_main.cpp         # SFML 3.1 desktop GUI entry point
│   ├── booking.h            # Booking function declarations and shared booking storage
│   ├── booking.cpp          # Booking, cancellation, search, validation, and fares
│   ├── file_io.h            # File, logging, schedule lookup, and seat-grid declarations
│   ├── file_io.cpp          # Schedule/booking persistence, parsing, and logging
│   ├── display_stats.h      # Display and report function declarations
│   └── display_stats.cpp    # Seat grids, tickets, schedule lists, and reports
├── data/
│   ├── schedules.txt        # Schedule definitions
│   ├── bookings.csv         # Saved booking records (pipe-separated table format)
│   ├── seats.txt            # Empty placeholder; not read by the current application
│   └── system.log           # Append-only event log
├── test_bus.cpp             # Separate file-I/O smoke-test program
└── README.md
```

## CLI Walkthrough & Sample Output

The program starts by initializing the bus seat grid, loading schedules from `data/schedules.txt`, and loading saved bookings from `data/bookings.csv`. It then displays the main menu:

```text
============================================
       SEAT RESERVATION SYSTEM (C++17)
============================================
[1] Bus Reservation
[2] Train Reservation
[3] Airline Reservation
[4] Search Booking
[5] Admin Panel
[6] Save All Records and Exit
Enter choice:
```

Choose a transport type to open its submenu. For example, option `1` opens the bus menu:

```text
========== BUS RESERVATION ==========
[1] View schedules
[2] Show seat grid
[3] Book a seat
[4] Cancel a reservation
[5] Back to main menu
Enter choice:
```

The current schedule data uses IDs such as `BUS-101`, `TRAIN-201`, and `AIR-301`; all listed routes are Islamabad to Lahore. For options 2–4, the program asks for a schedule ID and checks that it belongs to the selected transport type. Cancelling also asks for the booking ID.

### Example seat grid

The following is a representative example for `BUS-101` using the current `data/bookings.csv` records. Exact occupied seats depend on the saved bookings when the program is run.

```text
Seat Grid for BUS-101 (Islamabad _ Lahore)
Base Fare   : Rs. 2500
Standard    : Rs. 2500
Executive   : Rs. 3250

        Col 1  Col 2  Col 3  Col 4
 Row A  [XX]   [XX]       [XX]   [XX]
 Row B  [B1]   [XX]       [B3]   [B4]
 Row C  [XX]   [XX]       [C3]   [XX]

Legend: [A1] Available | [XX] Booked | [RR] Reserved
```

The display code emits ANSI terminal color sequences for available (green), booked (red), and reserved (white) seats; color support depends on the terminal. The booked marker is `[XX]`, available seats show their seat codes, and reserved seats use `[RR]`. The example above shows markers without terminal color codes.

### Booking tiers and fares

The choices used by `bookSeat()` in `src/booking.cpp` are:

| Transport type | Tier (`SeatTier`) | Fare |
|---|---|---:|
| Bus | `Economy` | Rs. 2,000 |
| Bus | `Standard` | Rs. 2,500 |
| Bus | `Executive` | Rs. 3,250 |
| Train | `Economy` | Rs. 4,800 |
| Train | `Berth` | Rs. 6,240 |
| Train | `Sleeper` | Rs. 7,200 |
| Airline | `Economy` | Rs. 18,500 |
| Airline | `EconomyPlus` | Rs. 24,050 |
| Airline | `Business` | Rs. 37,000 |
| Airline | `FirstClass` | Rs. 55,500 |

The seat-grid heading is not a complete list of booking tiers: for example, the current bus grid heading omits `Economy`, and the airline grid heading omits `FirstClass`. The booking menu in `booking.cpp` is the authoritative list of selectable tiers and fares.

### Search and admin options

- Main-menu option `4` searches active bookings by exact booking ID, CNIC, passenger name, or contact number.
- Main-menu option `5` asks for the admin credentials and opens a submenu for the occupancy/revenue report and booking summary report. The current demo credentials are hardcoded in `src/main.cpp` (`admin` / `admin123`); this is not production authentication.
- Main-menu option `6` saves all bookings, appends a `SAVE` event to `data/system.log`, and exits.

## Data Persistence

- **`data/schedules.txt`** — Current schedule rows are compact, space-separated values containing transport type, schedule ID, route, row count, column count, and a final fare-like value. The compact parser uses the row and column counts to calculate seat capacity; it does not use that final value to set fares.
- **`data/bookings.csv`** — Despite the `.csv` extension, `saveBookings()` currently writes a readable pipe-separated ASCII table. The loader also accepts a legacy comma-separated booking format. Active bookings are loaded and used to restore occupied seat states; cancelled records remain stored as history.
- **`data/system.log`** — `logEvent()` appends tagged messages, such as a successful save, without replacing earlier log entries.
- **`data/seats.txt`** — Currently empty and not read by the application source. Seat states are initialized from schedules and active bookings instead.

Booking creation and cancellation save changes to `bookings.csv`. Option `6` saves all booking records again before exiting.

## Build and Run (Windows PowerShell)

Open PowerShell in the repository root.

### Compile

```powershell
g++ -std=c++17 -Wall -Wextra -Isrc src/main.cpp src/booking.cpp src/file_io.cpp src/display_stats.cpp -o seat-reservation.exe
```

### Run

```powershell
.\seat-reservation.exe
```

Run the executable from the repository root because the program uses relative paths such as `data/schedules.txt` and `data/bookings.csv`. Compile again after changing source files; compiling creates the executable but does not run it.

`test_bus.cpp` is a separate smoke-test program with its own `main()` and must not be linked into the application executable alongside `src/main.cpp`.

### SFML 3.1 GUI (MSYS2 UCRT64)

From the repository root, compile and run the GUI with the UCRT64 compiler and SFML 3.1.0 libraries:

```powershell
C:\msys64\ucrt64\bin\g++.exe -std=c++17 -O2 -Wall -Wextra -Isrc src\gui_main.cpp src\file_io.cpp -o SeatReservationGUI.exe -lsfml-graphics -lsfml-window -lsfml-system
.\SeatReservationGUI.exe
```

Run from the repository root so the GUI can access `data/schedules.txt`, `data/bookings.csv`, and `data/system.log`.

## Implementation Notes

- Seat and schedule types are defined in `src/types.h`: `DomainType`, `SeatState`, `SeatTier`, `SeatPos`, `Seat`, `Schedule`, and `Booking`.
- The current submenu does **not** implement automatic seat allocation or a recursive seat finder. The recursive function in `booking.cpp` counts active bookings; it does not allocate seats.
- `displayBusSeatMap()` and the dynamic `Seat**` grid allocation/free helpers exist, but the normal menu flow uses each schedule's `seatStates` array for its seat grid.
- Admin credentials are hardcoded for demonstration only. They are visible in source code and are not secure authentication.
