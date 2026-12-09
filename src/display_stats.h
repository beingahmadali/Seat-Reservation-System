#ifndef DISPLAY_STATS_H
#define DISPLAY_STATS_H

#include "types.h"

// Bus seat map
void initializeBusSeats();
void displayBusSeatMap();

// Seat grid
void displayScheduleSeatGrid(const Schedule &schedule);

// Ticket
void printTicket(const Booking &booking);

// Schedule and reports
void displaySchedulesList(const Schedule schedules[], int scheduleCount);

void displayOccupancyAndRevenueReport(
    const Schedule schedules[],
    int scheduleCount,
    const Booking bookingsList[],
    int totalBookings
);

void displaySummaryReport(
    const Booking bookingsList[],
    int totalBookings
);

// Helper functions
bool isWithinBounds(int row, int col, int maxRows, int maxCols);
string formatSeatCode(int row, int col);
string domainToString(DomainType domain);



#endif
