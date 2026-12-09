#include <iostream>

#include "booking.h"
#include "file_io.h"
#include "display_stats.h"

using namespace std;

// These are the actual variables.
// They are created here so the whole program can use them.
Schedule schedules[MAX_SCHEDULES];
int scheduleCount = 0;

Seat busSeats[BUS_ROWS][BUS_COLUMNS];
int main()
{
    // Mudassir's function
    initializeBusSeats();

    // Ahmad's functions
    loadSchedules(
        "data/schedules.txt",
        schedules,
        scheduleCount
    );

    loadBookings(
        "data/bookings.csv",
        bookings,
        bookingCount,
        schedules,
        scheduleCount
    );

    // Mudassir's display functions
    displaySchedulesList(
        schedules,
        scheduleCount
    );

    displaySummaryReport(
        bookings,
        bookingCount
    );

    // Mudassir's bus map
    displayBusSeatMap();

    // Your booking operation
    // bookSeat("BUS001");
    cancelBooking();

    return 0;
}