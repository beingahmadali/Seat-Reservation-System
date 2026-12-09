/*
- File: display_stats.cpp
- Project: Multi-Domain Seat Reservation System
- Author: Muhammad Mudassir (2601619)
- Description: Implementation of 2-D seat map display, row/column boundary checks,
-              ticket printing, and 1-D array summary statistics.
 */
#include "display_stats.h"
#include "booking.h"
#include "iostream"
#include "iomanip"
#include "string"

using namespace std;
static string domainToString(DomainType domain)
{
    switch (domain)
    {
    case DomainType::BUS:
        return "BUS";
    case DomainType::TRAIN:
        return "TRAIN";
    case DomainType::AIRLINE:
        return "AIRLINE";
    default:
        return "UNKNOWN";
    }
}
static double getDomainBaseFare(DomainType domain)
{
    switch (domain)
    {
    case DomainType::BUS:
        return 2500.0;
    case DomainType::TRAIN:
        return 4800.0;
    case DomainType::AIRLINE:
        return 18500.0;
    default:
        return 2500.0;
    }
}
#include "display_stats.h"
#include "booking.h"
#include "iostream"
#include "iomanip"
#include "string"
#include "types.h"
using namespace std;
extern Seat busSeats[BUS_ROWS][BUS_COLUMNS];
void initializeBusSeats()
{
    for (int row = 0; row < BUS_ROWS; ++row)
    {
        for (int column = 0; column < BUS_COLUMNS; ++column)
        {
            busSeats[row][column].seatCode =
                string(1, static_cast<char>('A' + row)) +
                to_string(column + 1);
            busSeats[row][column].state = SeatState::Available;
            busSeats[row][column].tier = SeatTier::Standard;
            busSeats[row][column].bookingID = "";
        }
    }
}

void displayBusSeatMap()
{
    const string GREEN = "\033[32m";
    const string RED = "\033[31m";
    const string YELLOW = "\033[33m";
    const string RESET = "\033[0m";

    cout << "\n========== BUS SEAT MAP ==========\n\n";

    for (int row = 0; row < BUS_ROWS; ++row)
    {
        for (int column = 0; column < BUS_COLUMNS; ++column)
        {
            Seat &seat = busSeats[row][column];

            if (seat.state == SeatState::Available)
                cout << GREEN;
            else if (seat.state == SeatState::Booked)
                cout << RED;
            else
                cout << YELLOW;

            cout << seat.seatCode;

            if (seat.state == SeatState::Available)
                cout << "[A]";
            else if (seat.state == SeatState::Booked)
                cout << "[B]";
            else
                cout << "[R]";

            cout << RESET << " ";

            if (column == 1)
                cout << "    ";
        }
        cout << '\n';
    }

    cout << '\n'
         << GREEN << "[A] Available" << RESET
         << "   " << RED << "[B] Booked" << RESET
         << "   " << YELLOW << "[R] Reserved" << RESET << '\n';
}

static double getDomainBaseFare(DomainType domain)
{
    switch (domain)
    {
    case DomainType::BUS:
        return 2500.0;
    case DomainType::TRAIN:
        return 4800.0;
    case DomainType::AIRLINE:
        return 18500.0;
    default:
        return 2500.0;
    }
}

static void getDomainLayout(DomainType domain, int totalSeats, int &rows, int &cols)
{
    if (domain == DomainType::AIRLINE)
    {
        cols = 6; // 3 + 3 seating
        rows = (totalSeats > 0) ? ((totalSeats + cols - 1) / cols) : 15;
    }
    else
    {
        cols = BUS_COLUMNS; // 4 columns (2 + 2 seating)
        rows = (totalSeats > 0) ? ((totalSeats + cols - 1) / cols) : BUS_ROWS;
    }

    if (rows > 26)
        rows = 26;
}

// ------------------------------------------------------------
// Boundary & Validation Functions
// ------------------------------------------------------------

bool isWithinBounds(int row, int col, int maxRows, int maxCols)
{
    return row >= 0 && row < maxRows && col >= 0 && col < maxCols;
}
string formatSeatCode(int row, int col)
{
    if (row < 0 || row >= 26 || col < 0)

        return "INVALID";

    char rowLetter = static_cast<char>('A' + row);
    return string(1, rowLetter) + to_string(col + 1);
}

// ------------------------------------------------------------
// 2-D Seat Grid & Ticket Display Functions
// ------------------------------------------------------------

string domainToString(DomainType domain)
{
    if (domain == DomainType::BUS)
        return "BUS";
    else if (domain == DomainType::TRAIN)
        return "TRAIN";
    else if (domain == DomainType::AIRLINE)
        return "AIRLINE";

    return "Unknown";
}
void displayScheduleSeatGrid(const Schedule &schedule)
{
    string routeTitle = schedule.departureLocation + " _ " + schedule.arrivalLocation;
    double baseFare = getDomainBaseFare(schedule.domain);
    cout << "\n================================================================\n";
    cout << " Seat Grid for " << schedule.scheduleID
         << "(" << routeTitle << ") - Base Fare: Rs. "
         << fixed << setprecision(0) << baseFare;

    if (schedule.domain == DomainType::BUS)
    {
        cout << " | Standard: " << baseFare
             << " | Executive: " << baseFare * 1.30;
    }
    else if (schedule.domain == DomainType::TRAIN)
    {
        cout << " | Economy: " << baseFare
             << " | AC-Business: " << (baseFare * 1.30);
    }
    else if (schedule.domain == DomainType::AIRLINE)
    {
        cout << " | Economy: " << baseFare
             << " | Business: " << (baseFare * 1.30);
    }
    cout << "\n====================================================================\n";

    int rows = 0;
    int cols = 0;
    getDomainLayout(schedule.domain, schedule.totalSeats, rows, cols);

    cout << "        ";
    for (int col = 0; col < cols; ++col)
    {
        cout << "Col " << setw(2) << left << (col + 1) << " ";
        if ((schedule.domain == DomainType::AIRLINE && col == 2) ||
            (schedule.domain != DomainType::AIRLINE && col == 1))
        {
            cout << "   ";
        }
    }
    cout << "\n";

    for (int row = 0; row < rows; ++row)
    {
        char rowChar = static_cast<char>('A' + row);
        cout << " Row " << rowChar << "  ";
        for (int col = 0; col < cols; ++col)
        {
            int seatIndex = row * cols + col;
            bool isBooked = false;
            bool isReserved = false;

            // 2D array check for seat state
            if (seatIndex < MAX_BOOKINGS)
            {
                if (schedule.seatStates[row][col] == SeatState::Booked)

                {
                    isBooked = true;
                }
                else if (schedule.seatStates[row][col] == SeatState::Reserved)

                {
                    isReserved = true;
                }
            }

            // GLOBAL BOOKING []
            for (int i = 0; i < bookingCount; ++i)
            {
                if (bookings[i].active && bookings[i].scheduleID == schedule.scheduleID &&
                    bookings[i].position.row == row && bookings[i].position.col == col)
                {
                    isBooked = true;
                    break;
                }
            }
            if (isBooked)
            {
                cout << "[XX]";
            }
            else if (isReserved)
            {
                cout << "[RR]";
            }
            else
            {
                string code = formatSeatCode(row, col);
                cout << "[" << setw(2) << left << code << "]";
            }
            if ((schedule.domain == DomainType::AIRLINE && col == 2) ||
                (schedule.domain != DomainType::AIRLINE && col == 1))
            {
                cout << "   ";
            }
        }
        cout << "\n";
    }
    cout << "\nLegend: [A1]= Availabe | [XX] = Booked\n";
}
void printTicket(const Booking &booking)
{
    string seatCode = formatSeatCode(booking.position.row, booking.position.col);
    cout << "\n+--------------------------------------------------+\n";
    cout << "|          OFFICIAL RESERVATION TICKET             |\n";
    cout << "+--------------------------------------------------+\n";
    cout << "| Booking ID   : " << left << setw(34) << booking.bookingID << "|\n";
    cout << "| Schedule ID  : " << left << setw(34) << booking.scheduleID << "|\n";
    cout << "| Passenger    : " << left << setw(34) << booking.passengerName << "|\n";
    cout << "| CNIC         : " << left << setw(34) << booking.cnicNumber << "|\n";
    cout << "| Contact      : " << left << setw(34) << booking.passengerContact << "|\n";
    cout << "| Seat Number  : " << left << setw(34) << seatCode << "|\n";
    cout << "| Travel Class : " << left << setw(34) << seatTierToString(booking.tier) << "|\n";
    cout << "| Booking Time : " << left << setw(34) << booking.bookingTime << "|\n";
    cout << "| Amount Paid  : Rs. " << left << setw(30) << fixed << setprecision(2) << booking.amountPaid << "|\n";
    cout << "| Status       : " << left << setw(34) << (booking.active ? "CONFIRMED" : "CANCELLED") << "|\n";
    cout << "+--------------------------------------------------+\n";
}
void displaySchedulesList(const Schedule schedules[], int scheduleCount)
{
    if (scheduleCount <= 0)
    {
        cout << "\nNo schedules available to display.\n";
        return;
    }

    cout << "\n+------------+-----------+-----------------------+---------------+-------------+---------------+\n";
    cout << "| ScheduleID | Domain    | Route                 | Timing        | Available   | Base Fare     |\n";
    cout << "+------------+-----------+-----------------------+---------------+-------------+---------------+\n";

    for (int i = 0; i < scheduleCount; ++i)
    {
        const Schedule &sch = schedules[i];
        int capacity = (sch.totalSeats > 0) ? sch.totalSeats : BUS_TOTAL_SEATS;
        int bookedCount = 0;

        for (int b = 0; b < bookingCount; ++b)
        {
            if (bookings[b].active && bookings[b].scheduleID == sch.scheduleID)
                ++bookedCount;
        }

        int availableSeats = (capacity > bookedCount) ? (capacity - bookedCount) : 0;
        string route = sch.departureLocation + "-" + sch.arrivalLocation;
        string timing = sch.departureTime + "-" + sch.arrivalTime;
        string availStr = to_string(availableSeats) + "/" + to_string(capacity);
        double baseFare = getDomainBaseFare(sch.domain);

        cout << "| " << left << setw(10) << sch.scheduleID
             << " | " << left << setw(9) << domainToString(sch.domain)
             << " | " << left << setw(21) << route
             << " | " << left << setw(13) << timing
             << " | " << left << setw(11) << availStr
             << " | Rs. " << right << setw(9) << fixed << setprecision(0) << baseFare
             << " |\n";
    }

    cout << "+------------+-----------+-----------------------+---------------+-------------+---------------+\n";
}

// ------------------------------------------------------------
// 1-D Array Summary Statistics & Reporting
// ------------------------------------------------------------

void displayOccupancyAndRevenueReport(const Schedule schedules[], int scheduleCount,
                                      const Booking bookingsList[], int totalBookings)
{
    // 1-D Arrays for Domain Statistics: Index 0 = Bus, 1 = Train, 2 = Airline
    const string domainNames[3] = {"Bus", "Train", "Airline"};
    int domainTotalSeats[3] = {0, 0, 0};
    int domainBookedSeats[3] = {0, 0, 0};
    double domainRevenue[3] = {0.0, 0.0, 0.0};

    // 1-D Arrays for Per-Schedule Statistics (busiest schedule nikalne ke liye)
    int scheduleBookedCount[MAX_SCHEDULES] = {0};
    double scheduleRevenue[MAX_SCHEDULES] = {0.0};

    // 1. Har schedule ki total seats 1-D array mein jama karna
    for (int i = 0; i < scheduleCount && i < MAX_SCHEDULES; ++i)
    {
        int dIdx = 0;
        if (schedules[i].domain == DomainType::TRAIN)
            dIdx = 1;
        else if (schedules[i].domain == DomainType::AIRLINE)
            dIdx = 2;

        int capacity = (schedules[i].totalSeats > 0) ? schedules[i].totalSeats : BUS_TOTAL_SEATS;
        domainTotalSeats[dIdx] += capacity;
    }

    // 2. Active bookings se domain aur schedule booked seats + revenue calculate karna
    double grandTotalRevenue = 0.0;
    int totalActiveBookings = 0;

    for (int b = 0; b < totalBookings; ++b)
    {
        if (!bookingsList[b].active)
            continue;

        totalActiveBookings++;
        grandTotalRevenue += bookingsList[b].amountPaid;

        for (int s = 0; s < scheduleCount && s < MAX_SCHEDULES; ++s)
        {
            if (schedules[s].scheduleID == bookingsList[b].scheduleID)
            {
                scheduleBookedCount[s]++;
                scheduleRevenue[s] += bookingsList[b].amountPaid;

                int dIdx = 0;
                if (schedules[s].domain == DomainType::TRAIN)
                    dIdx = 1;
                else if (schedules[s].domain == DomainType::AIRLINE)
                    dIdx = 2;

                domainBookedSeats[dIdx]++;
                domainRevenue[dIdx] += bookingsList[b].amountPaid;
                break;
            }
        }
    }

    // 3. Busiest schedule find karna (1-D array traversal)
    int busiestIndex = -1;
    int maxBooked = -1;
    for (int i = 0; i < scheduleCount && i < MAX_SCHEDULES; ++i)
    {
        if (scheduleBookedCount[i] > maxBooked)
        {
            maxBooked = scheduleBookedCount[i];
            busiestIndex = i;
        }
    }

    // 4. Report Print Karna
    cout << "\n====================================================================\n";
    cout << "              OCCUPANCY & REVENUE ANALYTICS REPORT                  \n";
    cout << "====================================================================\n";
    cout << left << setw(12) << "Domain"
         << setw(15) << "Total Seats"
         << setw(15) << "Booked Seats"
         << setw(15) << "Occupancy %"
         << "Revenue (PKR)\n";
    cout << "--------------------------------------------------------------------\n";

    for (int d = 0; d < 3; ++d)
    {
        double occupancyPct = (domainTotalSeats[d] > 0)
                                  ? (static_cast<double>(domainBookedSeats[d]) * 100.0 / domainTotalSeats[d])
                                  : 0.0;

        cout << left << setw(12) << domainNames[d]
             << setw(15) << domainTotalSeats[d]
             << setw(15) << domainBookedSeats[d]
             << setw(14) << fixed << setprecision(1) << occupancyPct << "%"
             << "Rs. " << fixed << setprecision(2) << domainRevenue[d] << "\n";
    }

    cout << "--------------------------------------------------------------------\n";
    cout << "Total Active Bookings : " << totalActiveBookings << "\n";
    cout << "Grand Total Revenue   : Rs. " << fixed << setprecision(2) << grandTotalRevenue << "\n";

    if (busiestIndex != -1)
    {
        string busiestRoute = schedules[busiestIndex].departureLocation + "-" +
                              schedules[busiestIndex].arrivalLocation;
        cout << "Busiest Schedule      : " << schedules[busiestIndex].scheduleID
             << " (" << busiestRoute << ") - "
             << scheduleBookedCount[busiestIndex] << " seats booked (Rs. "
             << fixed << setprecision(2) << scheduleRevenue[busiestIndex] << ")\n";
    }
    cout << "====================================================================\n";
}

void displaySummaryReport(const Booking bookingsList[], int totalBookings)
{
    int activeCount = 0;
    int cancelledCount = 0;
    double totalRevenue = 0.0;

    // 1-D array for tier-wise booking counts: 0=Economy, 1=Standard, 2=Executive, 3=Other
    int tierCounts[4] = {0, 0, 0, 0};

    for (int i = 0; i < totalBookings; ++i)
    {
        if (bookingsList[i].active)
        {
            activeCount++;
            totalRevenue += bookingsList[i].amountPaid;

            if (bookingsList[i].tier == SeatTier::Economy)
                tierCounts[0]++;
            else if (bookingsList[i].tier == SeatTier::Standard)
                tierCounts[1]++;
            else if (bookingsList[i].tier == SeatTier::Executive)
                tierCounts[2]++;
            else
                tierCounts[3]++;
        }
        else
        {
            cancelledCount++;
        }
    }

    cout << "\n================ BOOKING SUMMARY REPORT ================\n";
    cout << "Total Records Processed : " << totalBookings << "\n";
    cout << "Active Bookings         : " << activeCount << "\n";
    cout << "Cancelled Bookings      : " << cancelledCount << "\n";
    cout << "--------------------------------------------------------\n";
    cout << "Class Breakdown (Active):\n";
    cout << "  - Economy             : " << tierCounts[0] << "\n";
    cout << "  - Standard            : " << tierCounts[1] << "\n";
    cout << "  - Executive           : " << tierCounts[2] << "\n";
    cout << "  - Other (Train/Air)   : " << tierCounts[3] << "\n";
    cout << "--------------------------------------------------------\n";
    cout << "Total Revenue Collected : Rs. " << fixed << setprecision(2) << totalRevenue << "\n";
    cout << "========================================================\n";
}