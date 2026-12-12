// Provide console input and output.
#include <iostream>
// Provide numeric limits so the input line can be cleared safely.
#include <limits>
// Store filtered schedules on the heap instead of a large local array.
#include <vector>
// Include booking operations and shared booking declarations.
#include "booking.h"
// Include schedule and booking file operations.
#include "file_io.h"
// Include functions that display schedules, seats, and reports.
#include "display_stats.h"

// Let this file use standard library names without the std:: prefix.
using namespace std;

bool adminLogin()
{
    string username, password;
    cout << "Enter admin username: ";
    getline(cin, username);

    cout << "Enter password: ";
    getline(cin, password);

    // Check if the entered credentials are correct.
    if (username == "admin" && password == "admin123")
    {
        return true;
    }
    else
    {
        cout << "Invalid credentials Try again.\n";
        return false;
    }
}
// Store all schedules for the running program.
Schedule schedules[MAX_SCHEDULES];
// Track how many entries in the schedules array are in use.
int scheduleCount = 0;
// Store the extra bus seat details used by the bus seat map.
Seat busSeats[BUS_ROWS][BUS_COLUMNS];

// Read one integer choice while handling non-number input.
static int readChoice()
{
    // Store the number entered by the user.
    int choice;
    // Keep reading until the input can be read as an integer.
    while (!(cin >> choice))
    {
        // Return a special value when the input stream has ended.
        if (cin.eof())
            return -1;

        // Clear the failed input state so another read can be attempted.
        cin.clear();
        // Discard the rest of the invalid input line.
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        // Ask the user to enter a number.
        cout << "Invalid input. Enter a number: ";
    }
    // Discard any remaining characters on the valid input line.
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    // Return the number entered by the user.
    return choice;
}

// Show and handle the menu for one transport type.
static void showDomainMenu(DomainType domain)
{
    // Keep showing this menu until the user chooses to go back or input ends.
    while (true)
    {
        // Print the name of the selected transport type and its options.
        cout << "\n========== " << domainToString(domain) << " RESERVATION ==========";
        cout << "\n[1] View schedules";
        cout << "\n[2] Show seat grid";
        cout << "\n[3] Book a seat";
        cout << "\n[4] Cancel a reservation";
        cout << "\n[5] Back to main menu";
        cout << "\nEnter choice: ";

        // Read the user's menu selection.
        int choice = readChoice();
        // Leave this menu if the input stream has ended.
        if (choice == -1)
            return;
        // Leave this menu when the user selects the back option.
        if (choice == 5)
            return;

        // Show only schedules that belong to this transport type.
        if (choice == 1)
        {
            // Make a heap-backed list for schedules of the selected type.
            vector<Schedule> domainSchedules;
            // Reserve enough space for every loaded schedule.
            domainSchedules.reserve(scheduleCount);
            // Check every loaded schedule.
            for (int i = 0; i < scheduleCount; ++i)
            {
                // Copy matching schedules into the temporary list.
                if (schedules[i].domain == domain)
                    domainSchedules.push_back(schedules[i]);
            }
            // Display the filtered schedule list.
            displaySchedulesList(domainSchedules.data(),
                                 static_cast<int>(domainSchedules.size()));
        }
        else
        {
            // Ask for a schedule ID for seat-grid, booking, or cancellation actions.
            if (choice >= 2 && choice <= 4)
            {
                // Store the schedule ID entered by the user.
                string scheduleID;
                cout << "Enter schedule ID: ";
                // Read the full schedule ID, including any spaces.
                getline(cin, scheduleID);

                // Find the schedule's position in the main schedule array.
                int index = findScheduleIndex(schedules, scheduleCount, scheduleID);
                // Report when no schedule has the entered ID.
                if (index == -1)
                {
                    cout << "Schedule not found.\n";
                }
                // Do not allow this menu to act on another transport type's schedule.
                else if (schedules[index].domain != domain)
                {
                    cout << "That schedule belongs to a different transport type.\n";
                }
                // Display the selected schedule's seat grid.
                else if (choice == 2)
                {
                    displayScheduleSeatGrid(schedules[index]);
                }
                // Start booking a seat on the selected schedule.
                else if (choice == 3)
                {
                    bookSeat(scheduleID);
                }
                else
                {
                    // Cancel a booking after the schedule has been checked.
                    cancelBooking();
                }
            }
            else
            {
                // Report choices that are not valid in this menu.
                cout << "Invalid choice.\n";
            }
        }
    }
}

static void showAdminPanel()
{
    while (true)
    {
        cout << "\n========== ADMIN PANEL ==========";
        cout << "\n[1] View Occupancy and Revenue Report";
        cout << "\n[2] Booking summary report";
        cout << "\n[3] Back to main menu";
        cout << "\nEnter choice: ";
        int choice = readChoice();

        if (choice == -1 || choice == 3)
        {
            return;
        }

        else if (choice == 1)
        {
            displayOccupancyAndRevenueReport(schedules, scheduleCount, bookings, bookingCount);
        }

        else if (choice == 2)
        {
            displaySummaryReport(bookings, bookingCount);
        }

        else
        {
            cout << "Invalid choice. Please enter 1-3.\n";
        }
    }
}

// Start the reservation system and handle its main menu.
int main()
{
    // Catch startup and menu errors that are reported as standard exceptions.
    try
    {
        // Give every bus seat its initial values.
        initializeBusSeats();
        // Load schedules from the schedule data file.
        loadSchedules("data/schedules.txt", schedules, scheduleCount);
        // Load bookings and restore booked seat states.
        loadBookings("data/bookings.csv", bookings, bookingCount,
                     schedules, scheduleCount);

        // Keep showing the main menu until the user exits.
        while (true)
        {
            // Print the main menu options.
            cout << "\n============================================\n";
            cout << "       SEAT RESERVATION SYSTEM (C++17)\n";
            cout << "============================================\n";
            cout << "[1] Bus Reservation\n";
            cout << "[2] Train Reservation\n";
            cout << "[3] Airline Reservation\n";
            cout << "[4] Search Booking\n";
            cout << "[5] Admin Panel\n";
            cout << "[6] Save All Records and Exit\n";
            cout << "Enter choice: ";

            // Read the user's main-menu selection.
            int choice = readChoice();
            // Exit successfully if the input stream has ended.
            if (choice == -1)
                return 0;
            // Open the bus menu.
            if (choice == 1)
                showDomainMenu(DomainType::BUS);
            // Open the train menu.
            else if (choice == 2)
                showDomainMenu(DomainType::TRAIN);
            // Open the airline menu.
            else if (choice == 3)
                showDomainMenu(DomainType::AIRLINE);
            // Search bookings by their identifying information.
            else if (choice == 4)
                searchBooking();
            // Open the admin panel after successful login.
            else if (choice == 5)
            {
                if (adminLogin())
                    // {
                    //     displayOccupancyAndRevenueReport(schedules, scheduleCount,
                    //                                      bookings, bookingCount);
                    // }
                    showAdminPanel();
                else
                    cout << "Access denied. Returning to main menu.\n";
            }
            // Save all bookings and leave the main menu.
            else if (choice == 6)
            {
                // Handle a save error without terminating unexpectedly.
                try
                {
                    // Write all current booking records to the data file.
                    saveBookings("data/bookings.csv", bookings, bookingCount);
                    // Add a log entry confirming the save.
                    logEvent("data/system.log", "SAVE", "All bookings saved successfully.");
                    // Tell the user that saving completed.
                    cout << "All records saved successfully. Goodbye!\n";
                }
                // Show the reason if saving fails.
                catch (const exception &error)
                {
                    cout << "Could not save records: " << error.what() << '\n';
                }
                // Leave the main menu after the save attempt.
                break;
            }
            else
                // Report a choice outside the available main-menu options.
                cout << "Invalid choice. Please enter 1-6.\n";
        }
    }
    // Report startup or other uncaught standard exceptions.
    catch (const exception &error)
    {
        cout << "Fatal error: " << error.what() << '\n';
        // Return a non-zero value to indicate that the program failed.
        return 1;
    }
    // Return zero when the program finishes normally.
    return 0;
}
