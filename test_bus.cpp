#include <iostream>
#include "src/file_io.h"
#include "src/booking.h"

using namespace std;

int main()
{
    try
    {
        Schedule schedules[MAX_SCHEDULES];
        int scheduleCount = 0;

        loadSchedules("data/schedules.txt", schedules, scheduleCount);
        cout << "Loaded schedules: " << scheduleCount << "\n";

        Booking bookings[MAX_BOOKINGS];
        int bookingCount = 0;
        loadBookings("data/bookings.csv", bookings, bookingCount, schedules, scheduleCount);
        cout << "Loaded bookings: " << bookingCount << "\n";

        logEvent("data/system.log", "TEST", "Bus file_io & booking link test passed.");
        cout << "Log written successfully.\n";
    }
    catch (const exception &e)
    {
        cerr << "Error: " << e.what() << "\n";
    }
    return 0;
}
