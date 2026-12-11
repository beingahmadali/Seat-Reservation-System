#include <iostream>
#include <limits>
#include "booking.h"
#include "file_io.h"
#include "display_stats.h"

using namespace std;

Schedule schedules[MAX_SCHEDULES];
int scheduleCount = 0;
Seat busSeats[BUS_ROWS][BUS_COLUMNS];

static int readChoice()
{
    int choice;
    while (!(cin >> choice))
    {
        if (cin.eof())
            return -1;

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter a number: ";
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return choice;
}

static void showDomainMenu(DomainType domain)
{
    while (true)
    {
        cout << "\n========== " << domainToString(domain) << " RESERVATION ==========";
        cout << "\n[1] View schedules";
        cout << "\n[2] Show seat grid";
        cout << "\n[3] Book a seat";
        cout << "\n[4] Cancel a reservation";
        cout << "\n[5] Back to main menu";
        cout << "\nEnter choice: ";

        int choice = readChoice();
        if (choice == -1)
            return;
        if (choice == 5)
            return;

        if (choice == 1)
        {
            Schedule domainSchedules[MAX_SCHEDULES];
            int domainScheduleCount = 0;
            for (int i = 0; i < scheduleCount; ++i)
            {
                if (schedules[i].domain == domain)
                    domainSchedules[domainScheduleCount++] = schedules[i];
            }
            displaySchedulesList(domainSchedules, domainScheduleCount);
        }
        else
        {
            if (choice >= 2 && choice <= 4)
            {
                string scheduleID;
                cout << "Enter schedule ID: ";
                getline(cin, scheduleID);

                int index = findScheduleIndex(schedules, scheduleCount, scheduleID);
                if (index == -1)
                {
                    cout << "Schedule not found.\n";
                }
                else if (schedules[index].domain != domain)
                {
                    cout << "That schedule belongs to a different transport type.\n";
                }
                else if (choice == 2)
                {
                    displayScheduleSeatGrid(schedules[index]);
                }
                else if (choice == 3)
                {
                    bookSeat(scheduleID);
                }
                else
                {
                    cancelBooking();
                }
            }
            else
            {
                cout << "Invalid choice.\n";
            }
        }
    }
}

int main()
{
    try
    {
        initializeBusSeats();
        loadSchedules("data/schedules.txt", schedules, scheduleCount);
        loadBookings("data/bookings.csv", bookings, bookingCount,
                     schedules, scheduleCount);

        while (true)
        {
            cout << "\n============================================\n";
            cout << "       SEAT RESERVATION SYSTEM (C++17)\n";
            cout << "============================================\n";
            cout << "[1] Bus Reservation\n";
            cout << "[2] Train Reservation\n";
            cout << "[3] Airline Reservation\n";
            cout << "[4] Search Booking\n";
            cout << "[5] Occupancy and Revenue Report\n";
            cout << "[6] Save All Records and Exit\n";
            cout << "Enter choice: ";

            int choice = readChoice();
            if (choice == -1)
                return 0;
            if (choice == 1)
                showDomainMenu(DomainType::BUS);
            else if (choice == 2)
                showDomainMenu(DomainType::TRAIN);
            else if (choice == 3)
                showDomainMenu(DomainType::AIRLINE);
            else if (choice == 4)
                searchBooking();
            else if (choice == 5)
                displayOccupancyAndRevenueReport(schedules, scheduleCount,
                                                 bookings, bookingCount);
            else if (choice == 6)
            {
                try
                {
                    saveBookings("data/bookings.csv", bookings, bookingCount);
                    logEvent("data/system.log", "SAVE", "All bookings saved successfully.");
                    cout << "All records saved successfully. Goodbye!\n";
                }
                catch (const exception &error)
                {
                    cout << "Could not save records: " << error.what() << '\n';
                }
                break;
            }
            else
                cout << "Invalid choice. Please enter 1-6.\n";
        }
    }
    catch (const exception &error)
    {
        cout << "Fatal error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
