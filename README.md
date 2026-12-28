## Seat Reservation System

A C++17 seat reservation application for managing bus, train, and airline schedules. It ships with both a **console (CLI)** interface and an **SFML 3.1.0 desktop GUI** with high-contrast dark theme, interactive seat selection, live reports, search, and an admin management tab. All schedule, booking, and event-log data persist in local files under `data/`.

## Team Members & Responsibilities

- **Muhammad Ahmad Ali** _(Team Lead)_: `src/main.cpp`, `src/gui_main.cpp`, `src/file_io.h`, `src/file_io.cpp` — menu loop, SFML 3.1 GUI integration, input handling, file loading/saving, logging, exception handling, dynamic memory, and module integration.
- **Muhammad Momin**: `src/booking.cpp` — seat booking, cancellation, fare calculation, booking search, and recursive active-booking counting.
- **Muhammad Mudassir**: `src/display_stats.cpp` — seat-grid display, boundary checks, tickets, and summary reports.

## Project Structure

Seat-Reservation-System/
├── src/
│ ├── types.h # Shared constants, enum classes, and structs
│ ├── main.cpp # CLI startup, menus, admin panel, and program flow
│ ├── gui_main.cpp # SFML 3.1.0 desktop GUI (6 views, DPI mapping, caching)
│ ├── booking.h # Booking function declarations and shared booking storage
│ ├── booking.cpp # Booking, cancellation, search, validation, and fares
│ ├── file_io.h # File, logging, schedule lookup, and seat-grid declarations
│ ├── file_io.cpp # Schedule/booking persistence, parsing, and logging
│ ├── display_stats.h # Display and report function declarations
│ └── display_stats.cpp # Seat grids, tickets, schedule lists, and reports
├── data/
│ ├── schedules.txt # Schedule definitions
│ ├── bookings.csv # Saved booking records (pipe-separated table format)
│ ├── seats.txt # Empty placeholder; not read by the current application
│ └── system.log # Append-only event log
├── test_bus.cpp # Separate file-I/O smoke-test program
└── README.md

## SFML 3.1.0 Desktop GUI Features

The desktop GUI (`src/gui_main.cpp`) is built with **SFML 3.1.0** via **MSYS2 UCRT64** and includes:

- **6 Navigation Tabs:** `Bus`, `Train`, `Airline`, `Search`, `Reports`, and `Admin`.
- **Interactive Seat Grid:** High-contrast dark theme (`#0F172A` background, `#1E293B` panels) with emerald (`#16A34A`) available, crimson (`#DC2626`) booked, and amber (`#F59E0B`) selected seat indicators.
- **DPI-Aware Mouse Mapping:** Click and hover hit-detection uses `window.mapPixelToCoords()` so Windows scaling never offsets seat clicks.
- **Persistent Action Panel:** `Auto-Allocate`, `Book Seat`, `Cancel Reservation`, and `Save` buttons with live Occupancy and Revenue summary.
- **Enhanced Text Inputs:** Focus highlight, blinking cursor (`|`), and keyboard shortcuts (`Ctrl+A`, `Ctrl+V`, `Backspace`, `Delete`).
- **Search View:** Filter active bookings by Ticket ID or CNIC.
- **Reports View:** Live occupancy/revenue breakdown and recent `data/system.log` activity.
- **Admin Tab:**
  - Reload persisted data from disk (`schedules.txt`, `bookings.csv`, `system.log`).
  - Full scrollable `system.log` preview using the mouse wheel.
  - Add or edit schedule entries in `data/schedules.txt`.
  - Two-click confirmation (within 5 seconds) to clear logs or reset all bookings (active and cancelled).
- **Performance Caching:** Seat shapes, labels, and report text are cached to avoid unnecessary per-frame allocations.

## Build and Run (Windows PowerShell)

Open PowerShell in the **repository root** because both executables use relative paths (`data/schedules.txt`, `data/bookings.csv`, `data/system.log`).

### 1. SFML 3.1.0 GUI (MSYS2 UCRT64) — Recommended

Prerequisites (one-time MSYS2 UCRT64 install):
C:\msys64\usr\bin\pacman.exe -S mingw-w64-ucrt-x86_64-sfml

Compile with -O2 optimization:
C:\msys64\ucrt64\bin\g++.exe -std=c++17 -O2 -Wall -Wextra -Isrc src\gui_main.cpp src\file_io.cpp -o SeatReservationGUI.exe -lsfml-graphics -lsfml-window -lsfml-system

Run (adds UCRT64 DLLs to temporary PATH to avoid 0xC0000135 / missing DLL errors):
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
.\SeatReservationGUI.exe

Optional (check exit code after closing; 0 means clean exit):
$LASTEXITCODE

### 2. Console (CLI) Version

Compile:
g++ -std=c++17 -Wall -Wextra -Isrc src/main.cpp src/booking.cpp src/file_io.cpp src/display_stats.cpp -o seat-reservation.exe

Run:
.\seat-reservation.exe

Note: test_bus.cpp is a separate smoke-test program with its own main() and must not be linked into either seat-reservation.exe or SeatReservationGUI.exe.

## CLI Walkthrough & Sample Output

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

### Booking Tiers and Fares

| Transport type | Tier (`SeatTier`) |       Fare |
| -------------- | ----------------- | ---------: |
| Bus            | `Economy`         |  Rs. 2,000 |
| Bus            | `Standard`        |  Rs. 2,500 |
| Bus            | `Executive`       |  Rs. 3,250 |
| Train          | `Economy`         |  Rs. 4,800 |
| Train          | `Berth`           |  Rs. 6,240 |
| Train          | `Sleeper`         |  Rs. 7,200 |
| Airline        | `Economy`         | Rs. 18,500 |
| Airline        | `EconomyPlus`     | Rs. 24,050 |
| Airline        | `Business`        | Rs. 37,000 |
| Airline        | `FirstClass`      | Rs. 55,500 |

## Data Persistence

- **`data/schedules.txt`** — Space-separated schedule definitions (transport type, schedule ID, route, rows, columns, base value).
- **`data/bookings.csv`** — Pipe-separated ASCII table format (loader also supports legacy CSV rows). Active bookings restore occupied seats; cancelled bookings remain as history.
- **`data/system.log`** — Append-only event log (`SAVE`, `BOOK`, `CANCEL`, `ADMIN`).
- **`data/seats.txt`** — Placeholder file; not read by the current application.

## Implementation Notes

- Shared types are defined in `src/types.h`: `DomainType`, `SeatState`, `SeatTier`, `SeatPos`, `Seat`, `Schedule`, and `Booking`.
- Demo CLI admin credentials are hardcoded in `src/main.cpp` (`admin` / `admin123`) for demonstration only and are not production authentication.

## Push to GitHub (PowerShell)


