/*
 * File: display_stats.cpp
 * Project: Multi-Domain Seat Reservation System
 * Author: Muhammad Mudassir (2601619)
 * Description: Implementation of 2-D seat map display, row/column boundary checks,
 *              ticket printing, and 1-D array summary statistics.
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
if (row < 0 || row >=26 || col < 0 )

    return "INVALID";

    char rowLetter = static_cast<char>('A' + row);
    return string(1, rowLetter) + to_string(col + 1);
}

    // ------------------------------------------------------------
// 2-D Seat Grid & Ticket Display Functions
// ------------------------------------------------------------

void displayScheduleSeatGrid(const Schedule &schedule)
{
    string routeTitle = schedule.departureLocation + " _ " + schedule.arrivalLocation;
    double baseFare = getDomainBaseFare(schedule.domain);
    cout << "\n================================================================\n";
    cout << " Seat Grid for " << schedule.scheduleID 
     <<"(" << routeTitle << ") - Base Fare: Rs. " 
     << fixed << setprecision(0) << baseFare;

     if (schedule.domain == DomainType::BUS)
     {
         cout << " | Standard: " << baseFare
         << " | Executive: " << baseFare * 1.30;
     }else if (schedule.domain == DomainType::TRAIN)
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
