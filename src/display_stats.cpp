
/*
- File: display_stats.h
- Project: Multi-Domain Seat Reservation System
- Author: Muhammad Mudassir (2601619)
- Description: Declarations for 2-D seat map display, row/column boundary checks,
-              ticket printing, and 1-D array summary statistics.
*/

#ifndef DISPLAY_STATS_H
#define DISPLAY_STATS_H

#include "types.h"
#include <string>
using namespace std;

// ------------------------------------------------------------
// Boundary & Validation Functions
// ------------------------------------------------------------


bool isWithinBounds(int row, int col, int maxRows, int maxCols);
string formatSeatCode(int row, int col);

// ------------------------------------------------------------
// 2-D Seat Grid & Ticket Display Functions
// ------------------------------------------------------------

void displayScheduleSeatGrid(const Schedule &schedule);
void displayBusGridFormatted(const string &scheduleID, const string &routetitle, double baseFare);

//print a formatted passenger tickets for a given booking records
void printTicket(const Booking &booking);

//display all schedules in a formatted table with
void displaySchedulesList(const Schedule schedules[], int scheduleCount);

// ------------------------------------------------------------
// 1-D Array Summary Statistics & Reporting
// ------------------------------------------------------------

void displayOccupancyAndRevenueReport(const Schedule schedules[], int scheduleCount, const Booking bookings[], int bookingCount);
void displaySummaryReport(const Booking bookings[], int bookingCount);

#endif
