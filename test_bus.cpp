#include <iostream>
#include "src/file_io.h"

using namespace std;

Seat busSeats[BUS_ROWS][BUS_COLUMNS];

int main()
{
    try
    {
        Schedule *schedules = new Schedule[MAX_SCHEDULES];
        int scheduleCount = 0;

        loadSchedules("data/schedules.txt", schedules, scheduleCount);
        cout << "Loaded schedules: " << scheduleCount << "\n";

        Booking *bookings = new Booking[MAX_BOOKINGS];
        int bookingCount = 0;

        loadBookings("data/bookings.csv", bookings, bookingCount, schedules, scheduleCount);
        cout << "Loaded bookings: " << bookingCount << "\n";

        logEvent("data/system.log", "TEST", "Bus file_io & booking link test passed.");
        cout << "Log written successfully.\n";

        delete[] bookings;
        delete[] schedules;
    }
    catch (const exception &e)
    {
        cerr << "Error: " << e.what() << "\n";
    }
    return 0;
}
