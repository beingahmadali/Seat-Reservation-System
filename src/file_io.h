// Prevent this header from being included more than once in one source file.
#ifndef FILE_IO_H
#define FILE_IO_H

// Include the shared schedule, booking, and seat data structures.
#include "types.h"
// Provide the standard string type used in file paths and IDs.
#include <string>

// Let this header use standard library names without the std:: prefix.
using namespace std;

// Find a schedule by ID and return its array index, or -1 if it is missing.
int findScheduleIndex(
    const Schedule schedules[],
    int scheduleCount,
    const string &scheduleID
);

// Read schedule records from a file and update the schedule count.
void loadSchedules(
    const string &filePath,
    Schedule schedules[],
    int &scheduleCount
);

// Read booking records and restore their occupied seats.
void loadBookings(
    const string &filePath,
    Booking bookings[],
    int &bookingCount,
    Schedule schedules[],
    int scheduleCount
);

// Write all booking records to a file.
void saveBookings(
    const string &filePath,
    const Booking bookings[],
    int bookingCount
);

// Append one tagged event message to a log file.
void logEvent(
    const string &logPath,
    const string &tag,
    const string &message
);

// Create a dynamic two-dimensional seat grid and return its row pointers.
Seat **allocateSeatGrid(int rows, int cols);

// Release a dynamic seat grid and set its pointer to null.
int freeSeatGrid(Seat **&grid, int rows);

// End the header guard started at the top of this file.
#endif
