// Prevent this header from being included more than once in one source file.
#ifndef DISPLAY_STATS_H
#define DISPLAY_STATS_H

// Include the shared data structures and enums used by display functions.
#include "types.h"

// Set up the bus seat data and display its seat map.
void initializeBusSeats();
void displayBusSeatMap();

// Display the seat grid for one schedule.
void displayScheduleSeatGrid(const Schedule &schedule);

// Print the details for one booking as a ticket.
void printTicket(const Booking &booking);

// Display a list of schedules.
void displaySchedulesList(const Schedule schedules[], int scheduleCount);

// Calculate and display occupancy and revenue information.
void displayOccupancyAndRevenueReport(
    const Schedule schedules[],
    int scheduleCount,
    const Booking bookingsList[],
    int totalBookings
);

// Calculate and display booking totals grouped by service tier.
void displaySummaryReport(
    const Booking bookingsList[],
    int totalBookings
);

// Check whether a row and column are inside the given grid.
bool isWithinBounds(int row, int col, int maxRows, int maxCols);

// Convert zero-based row and column numbers into a seat code.
string formatSeatCode(int row, int col);

// Convert a transport type into readable text.
string domainToString(DomainType domain);

// End the header guard started at the top of this file.
#endif
