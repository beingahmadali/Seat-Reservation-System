// Include declarations for booking functions and booking data types.
#include "booking.h"
// Include schedule lookup and booking file operations.
#include "file_io.h"
// Include functions that display seat maps and tickets.
#include "display_stats.h"
// Provide the min function used when calculating schedule dimensions.
#include <algorithm>
// Provide character checks for numeric passenger information.
#include <cctype>
// Provide date and time functions.
#include <ctime>    
// Provide console input and output.
#include <iostream>
// Provide standard exception types.
#include <stdexcept>
// Provide the standard string type.
#include <string>

// Let this file use standard library names without the std:: prefix.
using namespace std;
// Use the schedule array defined in main.cpp.
extern Schedule schedules[MAX_SCHEDULES];
// Use the schedule count defined in main.cpp.
extern int scheduleCount;
// Use the bus seat grid defined in main.cpp.
extern Seat busSeats[BUS_ROWS][BUS_COLUMNS];
// Store all booking records in one fixed-size global array.
Booking bookings[MAX_BOOKINGS];
// Track how many entries in the bookings array are currently in use.
int bookingCount = 0;

// Check whether a seat code has a letter and a supported column digit.
bool isValidSeatCode(string seatCode)
{
    // Seat codes must contain exactly two characters.
    if (seatCode.length() != 2)
        return false;

    // Read the first character as the row letter.
    char row = seatCode[0];
    // Read the second character as the column digit.
    char column = seatCode[1];

    // Accept row letters A-Z and column digits 1-6.
    return row >= 'A' && row <= 'Z' &&
           column >= '1' && column <= '6';
}

// Convert a seat code such as A1 to zero-based row and column values.
SeatPos getSeatPosition(string seatCode)
{
    // Create a value to hold the converted seat position.
    SeatPos position;
    // Convert the row letter A-Z to a row number starting at zero.
    position.row = seatCode[0] - 'A';
    // Convert the column digit 1-6 to a column number starting at zero.
    position.col = seatCode[1] - '1';
    // Return the converted position.
    return position;
}

// Check that a seat position is inside the specified grid dimensions.
bool isValidSeatPosition(SeatPos position, int rows, int columns)
{
    // Require both row and column values to be within their limits.
    return position.row >= 0 && position.row < rows &&
           position.col >= 0 && position.col < columns;
}

// Convert a service-tier enum into its readable name.
string seatTierToString(SeatTier tier)
{
    // Select the matching text for the given tier.
    switch (tier)
    {
    // Convert economy tier to text.
    case SeatTier::Economy:
        return "Economy";
    // Convert standard tier to text.
    case SeatTier::Standard:
        return "Standard";
    // Convert executive tier to text.
    case SeatTier::Executive:
        return "Executive";
    // Convert air-conditioned business tier to text.
    case SeatTier::ACBusiness:
        return "ACBusiness";
    // Convert berth tier to text.
    case SeatTier::Berth:
        return "Berth";
    // Convert sleeper tier to text.
    case SeatTier::Sleeper:
        return "Sleeper";
    // Convert economy-plus tier to text.
    case SeatTier::EconomyPlus:
        return "EconomyPlus";
    // Convert business tier to text.
    case SeatTier::Business:
        return "Business";
    // Convert first-class tier to text.
    case SeatTier::FirstClass:
        return "FirstClass";
    // Return a safe label if the enum value is not recognized.
    default:
        return "Unknown";
    }
}

// Convert service-tier text from a file into its enum value.
SeatTier parseSeatTier(string tier)
{
    // Match the text against each supported tier name.
    if (tier == "Economy")
        return SeatTier::Economy;
    if (tier == "Executive")
        return SeatTier::Executive;
    if (tier == "Standard")
        return SeatTier::Standard;

    if (tier == "ACBusiness")
        return SeatTier::ACBusiness;
    if (tier == "Berth")
        return SeatTier::Berth;
    if (tier == "Sleeper")
        return SeatTier::Sleeper;
    if (tier == "EconomyPlus")
        return SeatTier::EconomyPlus;
    if (tier == "Business")
        return SeatTier::Business;
    if (tier == "FirstClass")
        return SeatTier::FirstClass;

    // Use standard tier when the text does not match a known value.
    return SeatTier::Standard;
}

// Return the configured fare for a service tier.
double calculateFare(SeatTier tier)
{
    // Select the fare that belongs to the tier.
    switch (tier)
    {
    case SeatTier::Economy:
        return 2000;
    case SeatTier::Standard:
        return 2500;
    case SeatTier::Executive:
        return 3250;
    case SeatTier::Berth:
        return 6240;
    case SeatTier::Sleeper:
        return 7200;
    case SeatTier::EconomyPlus:
        return 24050;
    case SeatTier::Business:
        return 37000;
    case SeatTier::ACBusiness:
        return 6240;
    case SeatTier::FirstClass:
        return 55500;
    default:
        // Use the standard fare if the tier value is not recognized.
        return 2500;
    }
}

// Return the discount amount for a fare.
double calculateDiscount(double)
{
    // No discount is currently applied.
    return 0;
}

// Create the next booking ID using the largest existing numeric ID.
string generateBookingID()
{
    // Start the highest known booking number at 1000.
    int highest = 1000;

    // Check each booking currently stored in the array.
    for (int i = 0; i < bookingCount; ++i)
    {
        // Only process IDs that start with the booking prefix.
        if (bookings[i].bookingID.rfind("BKG-", 0) == 0)
        {
            // Try to read the numeric part after the prefix.
            try
            {
                // Convert the ID suffix to an integer.
                int number = stoi(bookings[i].bookingID.substr(4));
                // Keep the largest number found so far.
                if (number > highest)
                    highest = number;
            }
            catch (...)
            {
                // Ignore IDs whose suffix is not a valid number.
            }
        }
    }

    // Return the next ID after the largest number found.
    return "BKG-" + to_string(highest + 1);
}

// Return the current local date and time in a fixed text format.
string getCurrentDateTime()
{
    // Read the current system time.
    time_t currentTime = time(nullptr);

    // Convert the system time to local time.
    tm *localTime = localtime(&currentTime);

    // Reserve a character buffer for the formatted date and time.
    char buffer[20];

    // Format the local time as year-month-day and hour:minute.
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", localTime);

    // Return the formatted buffer as a string.
    return string(buffer);
}

// Calculate the seat-grid dimensions used by one schedule.
static void getScheduleSeatDimensions(const Schedule &schedule,
                                      int &rows,
                                      int &columns)
{
    // Airlines have six columns; buses and trains use the bus column count.
    columns = schedule.domain == DomainType::AIRLINE ? 6 : BUS_COLUMNS;
    // Round up to include a partial final row, or use the bus row count as fallback.
    rows = schedule.totalSeats > 0
               ? (schedule.totalSeats + columns - 1) / columns
               : BUS_ROWS;
    // Limit rows to the number of row letters supported by seat codes.
    rows = min(rows, 26);
}

// Run the full process of booking a seat on a schedule.
void bookSeat(string scheduleID)
{

    // Find the requested schedule in the loaded schedule array.
    int scheduleIndex = findScheduleIndex(
        schedules,
        scheduleCount,
        scheduleID);

    // Stop if the requested schedule does not exist.
    if (scheduleIndex == -1)
    {
        cout << "Error: Schedule not found.\n";
        return;
    }

    // Store the seat code entered by the user.
    string seatCode;
    cout << "\nEnter seat number: ";
    // Read the seat code from standard input.
    cin >> seatCode;

    // Prepare variables for the schedule's seat grid size.
    int rows = 0;
    int columns = 0;
    // Calculate the actual grid size for this schedule.
    getScheduleSeatDimensions(schedules[scheduleIndex], rows, columns);

    // Reject a seat code with an invalid format.
    if (!isValidSeatCode(seatCode))
    {
        cout << "Error: Invalid seat code.\n";
        return;
    }

    // Convert the seat code into array row and column indexes.
    SeatPos position = getSeatPosition(seatCode);
    // Reject a position outside this schedule's grid dimensions.
    if (!isValidSeatPosition(position, rows, columns))
    {
        cout << "Error: Invalid seat position.\n";
        return;
    }

    // Reject positions that are inside the grid shape but beyond total capacity.
    if (position.row * columns + position.col >=
        schedules[scheduleIndex].totalSeats)
    {
        cout << "Error: That seat does not exist in this schedule.\n";
        return;
    }

    // Stop if this seat is already booked or reserved.
    if (schedules[scheduleIndex].seatStates[position.row][position.col] != SeatState::Available)
    {
        cout << "Error: Seat " << seatCode
             << " is already booked or reserved.\n";
        return;
    }

    // Stop if no more booking records can fit in the array.
    if (bookingCount >= MAX_BOOKINGS)
    {
        cout << "Error: Booking storage is full.\n";
        return;
    }

    // Create a booking whose fields start with their default values.
    Booking newBooking{};
    // Assign the next available booking ID.
    newBooking.bookingID = generateBookingID();
    // Link this booking to the selected schedule.
    newBooking.scheduleID = scheduleID;
    // Store the selected seat position.
    newBooking.position = position;

    // Remove the leftover newline from reading the seat code.
    cin.ignore();

    // Ask for and read the passenger's full name.
    cout << "Enter passenger name: ";
    getline(cin, newBooking.passengerName);

    // Keep asking until a valid 11-digit contact number is entered.
    while (true)
    {
        cout << "Enter passenger contact (11 digits): ";
        // Read the full contact number and stop if input has ended.
        if (!getline(cin, newBooking.passengerContact))
        {
            cout << "Error: Could not read passenger contact.\n";
            return;
        }

        // Accept only exactly 11 characters, all of which are digits.
        if (newBooking.passengerContact.length() == 11 &&
            all_of(newBooking.passengerContact.begin(),
                   newBooking.passengerContact.end(),
                   [](unsigned char ch)
                   { return isdigit(ch) != 0; }))
            break;

        // Explain why the contact number was rejected.
        cout << "Error: Invalid contact number. Must be 11 digits. Please try again.\n";
    }

    // Keep asking until a valid 13-digit CNIC number is entered.
    while (true)
    {
        cout << "Enter CNIC number (13 digits): ";
        // Read the full CNIC and stop if input has ended.
        if (!getline(cin, newBooking.cnicNumber))
        {
            cout << "Error: Could not read CNIC number.\n";
            return;
        }

        // Accept only exactly 13 characters, all of which are digits.
        if (newBooking.cnicNumber.length() == 13 &&
            all_of(newBooking.cnicNumber.begin(),
                   newBooking.cnicNumber.end(),
                   [](unsigned char ch)
                   { return isdigit(ch) != 0; }))
            break;

        // Explain why the CNIC number was rejected.
        cout << "Error: Invalid CNIC number. Must be 13 digits. Please try again.\n";
    }

    // Store the service-tier option entered by the user.
    int tierChoice = 0;
    // Print the tier options that match this schedule's transport type.
    cout << "\n========== SELECT SEAT TIER ==========\n";
    if (schedules[scheduleIndex].domain == DomainType::BUS)
    {
        cout << "1. Economy   - Rs. 2000\n";
        cout << "2. Standard  - Rs. 2500\n";
        cout << "3. Executive - Rs. 3250\n";
    }
    else if (schedules[scheduleIndex].domain == DomainType::TRAIN)
    {
        cout << "1. Economy - Rs. 4800\n";
        cout << "2. Berth   - Rs. 6240\n";
        cout << "3. Sleeper - Rs. 7200\n";
    }
    else
    {
        cout << "1. Economy     - Rs. 18500\n";
        cout << "2. EconomyPlus - Rs. 24050\n";
        cout << "3. Business    - Rs. 37000\n";
        cout << "4. FirstClass  - Rs. 55500\n";
    }
    cout << "Enter your choice: ";
    // Read the selected tier number.
    cin >> tierChoice;

    // Map option one to economy.
    if (tierChoice == 1)
        newBooking.tier = SeatTier::Economy;
    // Map option two to the correct tier for this transport type.
    else if (tierChoice == 2)
        newBooking.tier = schedules[scheduleIndex].domain == DomainType::TRAIN ? SeatTier::Berth : schedules[scheduleIndex].domain == DomainType::AIRLINE ? SeatTier::EconomyPlus
                                                                                                                                                          : SeatTier::Standard;
    // Map option three to the correct tier for this transport type.
    else if (tierChoice == 3)
        newBooking.tier = schedules[scheduleIndex].domain == DomainType::TRAIN ? SeatTier::Sleeper : schedules[scheduleIndex].domain == DomainType::AIRLINE ? SeatTier::Business
                                                                                                                                                            : SeatTier::Executive;
    // Allow option four only for airline first class.
    else if (tierChoice == 4 && schedules[scheduleIndex].domain == DomainType::AIRLINE)
        newBooking.tier = SeatTier::FirstClass;
    else
    {
        // Stop if the entered tier option is not valid for this schedule.
        cout << "Error: Invalid tier choice.\n";
        return;
    }

    // Calculate the default fare for the selected tier.
    double fare = calculateFare(newBooking.tier);
    // Apply the train economy fare.
    if (schedules[scheduleIndex].domain == DomainType::TRAIN && newBooking.tier == SeatTier::Economy)
        fare = 4800;
    // Set the fare prices for airline tiers.
    if (schedules[scheduleIndex].domain == DomainType::AIRLINE)
    {
        if (newBooking.tier == SeatTier::Economy)
            fare = 18500;
        if (newBooking.tier == SeatTier::EconomyPlus)
            fare = 24050;
        if (newBooking.tier == SeatTier::Business)
            fare = 37000;
        if (newBooking.tier == SeatTier::FirstClass)
            fare = 55500;
    }
    // Calculate any discount for the fare.
    double discount = calculateDiscount(fare);
    // Store the amount the passenger will pay after the discount.
    newBooking.amountPaid = fare - discount;
    // Store the time when this booking is created.
    newBooking.bookingTime = getCurrentDateTime();
    // Mark the new booking as active.
    newBooking.active = true;

    // Place the new booking in the next unused array slot.
    bookings[bookingCount] = newBooking;

    // Save the booking before marking the seat as occupied.
    try
    {
        // Write the existing records plus this new booking to the data file.
        saveBookings("data/bookings.csv", bookings, bookingCount + 1);
    }
    // Undo the temporary array entry if the file save fails.
    catch (const exception &error)
    {
        bookings[bookingCount] = Booking{};
        // Show the reason the booking could not be saved.
        cout << "Error: " << error.what() << '\n';
        return;
    }

    // Increase the number of stored bookings after the save succeeds.
    ++bookingCount;
    // Mark the selected schedule seat as booked.
    schedules[scheduleIndex].seatStates[position.row][position.col] =
        SeatState::Booked;

    // Keep the separate bus seat grid in sync for bus bookings.
    if (schedules[scheduleIndex].domain == DomainType::BUS &&
        isValidSeatPosition(position, BUS_ROWS, BUS_COLUMNS))
    {
        // Refer to the matching bus seat without copying it.
        Seat &seat = busSeats[position.row][position.col];
        // Mark the bus seat as booked.
        seat.state = SeatState::Booked;
        // Store the selected service tier on the bus seat.
        seat.tier = newBooking.tier;
        // Link the bus seat to this booking ID.
        seat.bookingID = newBooking.bookingID;
    }

    // Tell the user the booking was saved successfully.
    cout << "\nBooking saved successfully.\n";

    // Display the complete ticket for this booking.
    printTicket(newBooking);
}

// Find and cancel an active booking.
void cancelBooking()
{
    // Store the booking ID entered by the user.
    string bookingID;
    cout << "\nEnter Booking ID to cancel: ";
    // Read the booking ID.
    cin >> bookingID;

    // Use -1 to mean that no matching booking has been found yet.
    int foundIndex = -1;

    // Search through all stored bookings.
    for (int i = 0; i < bookingCount; ++i)
    {
        // Save the array index when the booking ID matches.
        if (bookings[i].bookingID == bookingID)
        {
            foundIndex = i;
            break;
        }
    }

    // Stop if no booking with this ID exists.
    if (foundIndex == -1)
    {
        cout << "Booking not found.\n";
        return;
    }

    // Stop if this booking was cancelled earlier.
    if (!bookings[foundIndex].active)
    {
        cout << "This booking is already cancelled.\n";
        return;
    }

    // Keep the seat position so the seat can be made available again.
    SeatPos position = bookings[foundIndex].position;
    // Find the schedule linked to this booking.
    const int scheduleIndex = findScheduleIndex(
        schedules,
        scheduleCount,
        bookings[foundIndex].scheduleID);

    // Mark the booking as cancelled.
    bookings[foundIndex].active = false;

    // Save the cancellation to the booking file.
    try
    {
        // Write all records, including the updated cancelled status.
        saveBookings("data/bookings.csv", bookings, bookingCount);
    }
    // Restore the active flag if saving the cancellation fails.
    catch (const exception &error)
    {
        bookings[foundIndex].active = true;
        // Show why the cancellation could not be saved.
        cout << "Error: " << error.what() << '\n';
        return;
    }

    // Update seat state if the related schedule still exists.
    if (scheduleIndex != -1)
    {
        // Prepare the dimensions used to validate the seat position.
        int rows = 0;
        int columns = 0;
        // Calculate the seat grid dimensions for this schedule.
        getScheduleSeatDimensions(schedules[scheduleIndex], rows, columns);

        // Release the schedule seat only if it is a real seat in the grid.
        if (isValidSeatPosition(position, rows, columns) &&
            position.row * columns + position.col <
                schedules[scheduleIndex].totalSeats)
        {
            schedules[scheduleIndex].seatStates[position.row][position.col] =
                SeatState::Available;
        }

        // Also release the matching seat in the separate bus seat grid.
        if (schedules[scheduleIndex].domain == DomainType::BUS &&
            isValidSeatPosition(position, BUS_ROWS, BUS_COLUMNS))
        {
            // Refer to the bus seat without copying it.
            Seat &seat = busSeats[position.row][position.col];
            // Mark the bus seat as available.
            seat.state = SeatState::Available;
            // Restore its default service tier.
            seat.tier = SeatTier::Standard;
            // Remove the booking ID from the seat.
            seat.bookingID.clear();
        }
    }

    // Confirm that the booking was cancelled.
    cout << "\nBooking " << bookingID
         << " cancelled successfully.\n";
}

// Search active bookings by ID, CNIC, passenger name, or contact number.
void searchBooking()
{
    // Store the search text entered by the user.
    string searchValue;
    cout << "\nEnter Booking ID, CNIC, passenger name, or contact number: ";
    // Read the full search value from the input line.
    getline(cin, searchValue);

    // Track whether at least one active booking matches.
    bool found = false;
    // Check every stored booking.
    for (int i = 0; i < bookingCount; ++i)
    {
        // Match only active records and compare each supported search field.
        if (bookings[i].active &&
            (bookings[i].bookingID == searchValue ||
             bookings[i].cnicNumber == searchValue ||
             bookings[i].passengerName == searchValue ||
             bookings[i].passengerContact == searchValue))
        {
            // Print the booking heading and its main details.
            cout << "\n========== BOOKING FOUND ==========\n";
            cout << "Booking ID       : " << bookings[i].bookingID << '\n';
            cout << "Schedule ID      : " << bookings[i].scheduleID << '\n';
            cout << "Passenger Name   : " << bookings[i].passengerName << '\n';
            cout << "Contact Number   : " << bookings[i].passengerContact << '\n';
            cout << "CNIC             : " << bookings[i].cnicNumber << '\n';
            cout << "Seat             : "
                 << static_cast<char>('A' + bookings[i].position.row)
                 << bookings[i].position.col + 1 << '\n';
            cout << "Seat Tier        : "
                 << seatTierToString(bookings[i].tier) << '\n';
            cout << "Booking Time     : "
                 << bookings[i].bookingTime << '\n';
            cout << "Amount Paid      : "
                 << bookings[i].amountPaid << '\n';
            cout << "Status           : Active\n";
            cout << "===================================\n";

            // Remember that a matching booking was printed.
            found = true;
        }
    }

    // Tell the user if no active booking matched the search value.
    if (!found)
        cout << "No booking found with that information.\n";
}

// Count active bookings recursively, starting at the given array index.
int countActiveBookings(int index)
{
    // Stop recursion after reaching the end of the booking array in use.
    if (index >= bookingCount)
        return 0;

    // Count this record as one only when it is active.
    int current = bookings[index].active ? 1 : 0;
    // Add this record's count to the count of all later records.
    return current + countActiveBookings(index + 1);
}

// Return the number of active bookings in the array.
int getTotalActiveBookings()
{
    // Start the recursive count at the first booking.
    return countActiveBookings(0);
}