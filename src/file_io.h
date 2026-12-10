#ifndef FILE_IO_H
#define FILE_IO_H

#include "types.h"
#include <string>

using namespace std;

int findScheduleIndex(
    const Schedule schedules[],
    int scheduleCount,
    const string &scheduleID
);

void loadSchedules(
    const string &filePath,
    Schedule schedules[],
    int &scheduleCount
);

void loadBookings(
    const string &filePath,
    Booking bookings[],
    int &bookingCount,
    Schedule schedules[],
    int scheduleCount
);

void saveBookings(
    const string &filePath,
    const Booking bookings[],
    int bookingCount
);

void logEvent(
    const string &logPath,
    const string &tag,
    const string &message
);

Seat **allocateSeatGrid(int rows, int cols);
int freeSeatGrid(Seat **&grid, int rows);

#endif
