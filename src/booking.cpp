#include "booking.h"

#include <iostream>
#include <string>
#include <ctime>
#include <fstream>

using namespace std;

// ------------------------------------------------------------
// Global seat map and booking storage
// ------------------------------------------------------------

// 2-D array representing the 14 x 4 bus seat map
Seat busSeats[BUS_ROWS][BUS_COLUMNS];

// Array that stores all booking records
Booking bookings[MAX_BOOKINGS];

// Number of bookings currently stored in the array
int bookingCount = 0;

// ------------------------------------------------------------
// Initialize all bus seats
// ------------------------------------------------------------
void initializeBusSeats()
{
    for (int row = 0; row < BUS_ROWS; row++)
    {
        for (int column = 0; column < BUS_COLUMNS; column++)
        {
            // Create seat codes such as A1, A2, A3, A4
            busSeats[row][column].seatCode =
                string(1, char('A' + row)) + char('1' + column);

            // Initially all seats are available
            busSeats[row][column].state = SeatState::Available;

            // Default tier
            busSeats[row][column].tier = SeatTier::Standard;

            // No booking is connected to the seat
            busSeats[row][column].bookingID = "";
        }
    }
}

// ------------------------------------------------------------
// Display the 2-D bus seat map
// ------------------------------------------------------------
void displayBusSeatMap()
{
    // ANSI color codes for Windows terminal
    const string GREEN = "\033[32m";
    const string RED = "\033[31m";
    const string YELLOW = "\033[33m";
    const string RESET = "\033[0m";

    cout << "\n========== BUS SEAT MAP ==========\n\n";

    for (int row = 0; row < BUS_ROWS; row++)
    {
        for (int column = 0; column < BUS_COLUMNS; column++)
        {
            // Choose the color according to the seat state
            if (busSeats[row][column].state == SeatState::Available)
            {
                cout << GREEN;
            }
            else if (busSeats[row][column].state == SeatState::Booked)
            {
                cout << RED;
            }
            else
            {
                cout << YELLOW;
            }

            // Print seat code
            cout << busSeats[row][column].seatCode;

            // Print state symbol
            if (busSeats[row][column].state == SeatState::Available)
            {
                cout << "[A]";
            }
            else if (busSeats[row][column].state == SeatState::Booked)
            {
                cout << "[B]";
            }
            else
            {
                cout << "[R]";
            }

            // Reset color so the rest of the terminal
            // does not remain colored.
            cout << RESET << " ";

            // Create an aisle after the second seat
            if (column == 1)
            {
                cout << "    ";
            }
        }

        cout << endl;
    }

    cout << "\n"
         << GREEN << "[A] Available" << RESET
         << "   " << RED << "[B] Booked" << RESET
         << "   " << YELLOW << "[R] Reserved" << RESET << endl;
}

// ------------------------------------------------------------
// Validate the seat code entered by the user
// ------------------------------------------------------------
bool isValidSeatCode(string seatCode)
{
    // A valid seat code must contain exactly 2 characters
    if (seatCode.length() != 2)
    {
        return false;
    }

    char row = seatCode[0];
    char column = seatCode[1];

    // Valid rows are A to N
    if (row < 'A' || row > 'N')
    {
        return false;
    }

    // Valid columns are 1 to 4
    if (column < '1' || column > '4')
    {
        return false;
    }

    return true;
}

// ------------------------------------------------------------
// Convert a seat code into its array position
//
// Example:
// A1 -> row 0, column 0
// A3 -> row 0, column 2
// B1 -> row 1, column 0
// ------------------------------------------------------------
SeatPos getSeatPosition(string seatCode)
{
    SeatPos position;

    position.row = seatCode[0] - 'A';
    position.col = seatCode[1] - '1';

    return position;
}

// ------------------------------------------------------------
// Check whether a seat position is inside the array
// ------------------------------------------------------------
bool isValidSeatPosition(SeatPos position, int rows, int columns)
{
    if (position.row < 0 || position.row >= rows)
    {
        return false;
    }

    if (position.col < 0 || position.col >= columns)
    {
        return false;
    }

    return true;
}

// ------------------------------------------------------------
// Convert SeatTier enum into text
// ------------------------------------------------------------
string seatTierToString(SeatTier tier)
{
    if (tier == SeatTier::Economy)
    {
        return "Economy";
    }
    else if (tier == SeatTier::Standard)
    {
        return "Standard";
    }
    else if (tier == SeatTier::Executive)
    {
        return "Executive";
    }

    return "Unknown";
}

// ------------------------------------------------------------
// Convert text into SeatTier enum
// ------------------------------------------------------------
SeatTier parseSeatTier(string tier)
{
    if (tier == "Economy")
    {
        return SeatTier::Economy;
    }
    else if (tier == "Standard")
    {
        return SeatTier::Standard;
    }
    else if (tier == "Executive")
    {
        return SeatTier::Executive;
    }

    // Standard is used as the default if the text is invalid
    return SeatTier::Standard;
}

// ------------------------------------------------------------
// Calculate fare according to selected bus tier
// ------------------------------------------------------------
double calculateFare(SeatTier tier)
{
    if (tier == SeatTier::Economy)
    {
        return 2000;
    }
    else if (tier == SeatTier::Standard)
    {
        return 2500;
    }
    else if (tier == SeatTier::Executive)
    {
        return 3250;
    }

    // Default fare
    return 2500;
}

// ------------------------------------------------------------
// Calculate discount
// ------------------------------------------------------------
double calculateDiscount(double)
{
    // No discount for now.
    return 0;
}

// ------------------------------------------------------------
// Generate a new booking ID
// ------------------------------------------------------------
string generateBookingID()
{
    // Example:
    // If there are already 3 bookings:
    // BKG-1004 will be generated.
    int number = 1001 + bookingCount;

    return "BKG-" + to_string(number);
}

// ------------------------------------------------------------
// Get current date and time
// Format: YYYY-MM-DD HH:MM
// ------------------------------------------------------------
string getCurrentDateTime()
{
    time_t currentTime = time(0);

    tm *localTime = localtime(&currentTime);

    string dateTime = "";

    dateTime += to_string(localTime->tm_year + 1900);
    dateTime += "-";

    if (localTime->tm_mon + 1 < 10)
    {
        dateTime += "0";
    }

    dateTime += to_string(localTime->tm_mon + 1);
    dateTime += "-";

    if (localTime->tm_mday < 10)
    {
        dateTime += "0";
    }

    dateTime += to_string(localTime->tm_mday);
    dateTime += " ";

    if (localTime->tm_hour < 10)
    {
        dateTime += "0";
    }

    dateTime += to_string(localTime->tm_hour);
    dateTime += ":";

    if (localTime->tm_min < 10)
    {
        dateTime += "0";
    }

    dateTime += to_string(localTime->tm_min);

    return dateTime;
}

// ------------------------------------------------------------
// Save all bookings to bookings.csv
// ------------------------------------------------------------

// void saveBookings(
//     const string &filePath,
//     const Booking bookings[],
//     int bookingCount)
// {
//     // Open the CSV file for writing.
//     ofstream file(filePath);

//     // Check whether the file opened successfully.
//     if (!file)
//     {
//         cout << "Error: Could not open bookings file.\n";
//         return;
//     }

//     // Write the CSV header.
//     file << "BookingID,ScheduleID,PassengerName,PassengerContact,CNIC,"
//          << "Row,Column,Tier,BookingTime,AmountPaid,Active\n";

<<<<<<< HEAD
//     // Write each booking from the array into the CSV file.
//     for (int i = 0; i < bookingCount; i++)
//     {
//         file << bookings[i].bookingID << ","
//              << bookings[i].scheduleID << ","
//              << bookings[i].passengerName << ","
//              << bookings[i].passengerContact << ","
//              << bookings[i].cnicNumber << ","
//              << bookings[i].position.row << ","
//              << bookings[i].position.column << ","
//              << seatTierToString(bookings[i].tier) << ","
//              << bookings[i].bookingTime << ","
//              << bookings[i].amountPaid << ","
//              << bookings[i].active
//              << "\n";
//     }
== == == =
             // Write each booking from the array into the CSV file.
    for (int i = 0; i < bookingCount; i++)
{
    file << bookings[i].bookingID << ","
         << bookings[i].scheduleID << ","
         << bookings[i].passengerName << ","
         << bookings[i].passengerContact << ","
         << bookings[i].cnicNumber << ","
         << bookings[i].position.row << ","
         << bookings[i].position.col << ","
         << seatTierToString(bookings[i].tier) << ","
         << bookings[i].bookingTime << ","
         << bookings[i].amountPaid << ","
         << bookings[i].active
         << "\n";
}

// Close the file after saving.
file.close();
}
>>>>>>> 0b92a5ae45f92433688ee1099e38280072b8df7e

//     // Close the file after saving.
//     file.close();
// }

// ------------------------------------------------------------
// Load all bookings to bookings.csv
// ------------------------------------------------------------

void loadBookings(const string &filePath)
{
    // Open the CSV file for reading.
    ifstream file(filePath);

    // Check whether the file opened successfully.
    if (!file)
    {
        cout << "No bookings file found. Starting with empty bookings.\n";
        return;
    }

    string line;

    // Read and ignore the first line because it contains
    // the CSV column names.
    getline(file, line);

    // Start with an empty booking array.
    bookingCount = 0;

    // Read the file one line at a time.
    while (getline(file, line))
    {
        if (bookingCount >= MAX_BOOKINGS)
        {
            cout << "Warning: Maximum booking limit reached.\n";
            break;
        }

        Booking loadedBooking;

        // Temporary variables used to read CSV values.
        string row;
        string column;
        string tier;
        string active;

        // Read each value separated by commas.
        size_t position = 0;

        // Booking ID
        position = line.find(",");
        loadedBooking.bookingID = line.substr(0, position);
        line.erase(0, position + 1);

        // Schedule ID
        position = line.find(",");
        loadedBooking.scheduleID = line.substr(0, position);
        line.erase(0, position + 1);

        // Passenger name
        position = line.find(",");
        loadedBooking.passengerName = line.substr(0, position);
        line.erase(0, position + 1);

        // Passenger contact
        position = line.find(",");
        loadedBooking.passengerContact = line.substr(0, position);
        line.erase(0, position + 1);

        // CNIC
        position = line.find(",");
        loadedBooking.cnicNumber = line.substr(0, position);
        line.erase(0, position + 1);

        // Row
        position = line.find(",");
        row = line.substr(0, position);
        line.erase(0, position + 1);

        loadedBooking.position.row = stoi(row);

        // Column
        position = line.find(",");
        col = line.substr(0, position);
        line.erase(0, position + 1);

        loadedBooking.position.col = stoi(column);

        // Seat tier
        position = line.find(",");
        tier = line.substr(0, position);
        line.erase(0, position + 1);

       int loadedBooking.tier = parseSeatTier(tier);

        // Booking time
        position = line.find(",");
        loadedBooking.bookingTime = line.substr(0, position);
        line.erase(0, position + 1);

        // Amount paid
        position = line.find(",");
        loadedBooking.amountPaid = stod(line.substr(0, position));
        line.erase(0, position + 1);

        // Active status
        loadedBooking.active = (line == "1");

        // Store the loaded booking in the global array.
        bookings[bookingCount] = loadedBooking;
        bookingCount++;

        // ----------------------------------------------------
        // Mark the corresponding seat as booked
        // ----------------------------------------------------

        if (loadedBooking.active &&
            isValidSeatPosition(
                loadedBooking.position,
                BUS_ROWS,
                BUS_COLUMNS))
        {
            int rowIndex = loadedBooking.position.row;
            int columnIndex = loadedBooking.position.col;

            busSeats[rowIndex][columnIndex].state =
                SeatState::Booked;

            busSeats[rowIndex][columnIndex].tier =
                loadedBooking.tier;

            busSeats[rowIndex][columnIndex].bookingID =
                loadedBooking.bookingID;
        }
    }

    file.close();

    cout << bookingCount << " booking(s) loaded successfully.\n";
}

// ------------------------------------------------------------
// Book a seat
// ------------------------------------------------------------
void bookSeat(string scheduleID)
{
    string seatCode;

    cout << "\nEnter seat code: ";
    cin >> seatCode;

    // --------------------------------------------------------
    // Step 1: Validate the seat code
    // --------------------------------------------------------

    if (!isValidSeatCode(seatCode))
    {
        cout << "Error: Invalid seat code.\n";
        cout << "Please enter a code such as A1, B2 or N4.\n";

        return;
    }

    // --------------------------------------------------------
    // Step 2: Convert seat code into array position
    // --------------------------------------------------------

    SeatPos position = getSeatPosition(seatCode);

    // Extra safety check
    if (!isValidSeatPosition(position, BUS_ROWS, BUS_COLUMNS))
    {
        cout << "Error: Invalid seat position.\n";

        return;
    }

    // --------------------------------------------------------
    // Step 3: Check whether the seat is already booked
    // --------------------------------------------------------

<<<<<<< HEAD
    if (busSeats[position.row][position.col].state != SeatState::Available)
        == == == =
                     if (busSeats[position.row][position.col].state != SeatState::Available)
>>>>>>> 0b92a5ae45f92433688ee1099e38280072b8df7e
        {
            cout << "Error: Seat " << seatCode
                 << " is already booked or reserved.\n";

            return;
        }

    // --------------------------------------------------------
    // Step 4: Create a new Booking object
    // --------------------------------------------------------

    Booking newBooking;

    // --------------------------------------------------------
    // Step 5: Generate booking ID
    // --------------------------------------------------------

    newBooking.bookingID = generateBookingID();

    // --------------------------------------------------------
    // Step 6: Store the automatically selected schedule ID
    // --------------------------------------------------------

    newBooking.scheduleID = scheduleID;

    // --------------------------------------------------------
    // Step 7: Get passenger information
    // --------------------------------------------------------

    cin.ignore();

    cout << "Enter passenger name: ";
    getline(cin, newBooking.passengerName);

    cout << "Enter passenger contact: ";
    getline(cin, newBooking.passengerContact);

    cout << "Enter CNIC number: ";
    getline(cin, newBooking.cnicNumber);

    // --------------------------------------------------------
    // Step 8: Store the seat position
    // --------------------------------------------------------

    newBooking.position = position;

    // --------------------------------------------------------
    // Step 9: Ask the user to select a bus tier
    // --------------------------------------------------------

    int tierChoice;

    cout << "\n========== SELECT SEAT TIER ==========\n";
    cout << "1. Economy   - Rs. 2000\n";
    cout << "2. Standard  - Rs. 2500\n";
    cout << "3. Executive - Rs. 3250\n";

    cout << "Enter your choice: ";
    cin >> tierChoice;

    // Validate the tier choice
    if (tierChoice == 1)
    {
        newBooking.tier = SeatTier::Economy;
    }
    else if (tierChoice == 2)
    {
        newBooking.tier = SeatTier::Standard;
    }
    else if (tierChoice == 3)
    {
        newBooking.tier = SeatTier::Executive;
    }
    else
    {
        cout << "Error: Invalid tier choice.\n";

        return;
    }

    // --------------------------------------------------------
    // Step 10: Calculate fare
    // --------------------------------------------------------

    double fare = calculateFare(newBooking.tier);

    double discount = calculateDiscount(fare);

    newBooking.amountPaid = fare - discount;

    // --------------------------------------------------------
    // Step 11: Store booking time
    // --------------------------------------------------------

    newBooking.bookingTime = getCurrentDateTime();

    // --------------------------------------------------------
    // Step 12: Mark booking as active
    // --------------------------------------------------------

    newBooking.active = true;

    // --------------------------------------------------------
    // Step 13: Add booking to bookings array
    // --------------------------------------------------------

    if (bookingCount >= MAX_BOOKINGS)
    {
        cout << "Error: Booking storage is full.\n";

        return;
    }

    bookings[bookingCount] = newBooking;

    bookingCount++;

    // --------------------------------------------------------
    // Step 14: Mark the seat as booked
    // --------------------------------------------------------

    busSeats[position.row][position.col].state =
        SeatState::Booked;

    busSeats[position.row][position.col].tier =
        newBooking.tier;

    busSeats[position.row][position.col].bookingID =
        newBooking.bookingID;

    // --------------------------------------------------------
    // Step 15: Save all bookings to CSV
    // --------------------------------------------------------

    saveBookings(
        "data/bookings.csv",
        bookings,
        bookingCount);

    // --------------------------------------------------------
    // Step 16: Display booking confirmation
    // --------------------------------------------------------

    cout << "\n========== BOOKING SUCCESSFUL ==========\n";

    cout << "Booking ID: " << newBooking.bookingID << endl;
    cout << "Schedule ID: " << newBooking.scheduleID << endl;
    cout << "Seat: " << seatCode << endl;
    cout << "Passenger: " << newBooking.passengerName << endl;
    cout << "Tier: " << seatTierToString(newBooking.tier) << endl;
    cout << "Fare: Rs. " << fare << endl;
    cout << "Discount: Rs. " << discount << endl;
    cout << "Amount Paid: Rs. "
         << newBooking.amountPaid << endl;
    cout << "Booking Time: "
         << newBooking.bookingTime << endl;

    cout << "\nBooking saved successfully.\n";
}

// ------------------------------------------------------------
// Cancel booking
// ------------------------------------------------------------
void cancelBooking()
{
    string bookingID;

    cout << "\nEnter Booking ID to cancel: ";
    cin >> bookingID;

    // Search for the booking in the bookings array
    int foundIndex = -1;

    for (int i = 0; i < bookingCount; i++)
    {
        if (bookings[i].bookingID == bookingID)
        {
            foundIndex = i;
            break;
        }
    }

    // Booking was not found
    if (foundIndex == -1)
    {
        cout << "Booking not found.\n";
        return;
    }

    // Check whether the booking is already cancelled
    if (!bookings[foundIndex].active)
    {
        cout << "This booking is already cancelled.\n";
        return;
    }

    // Get the seat position of the booking
    int row = bookings[foundIndex].position.row;
    int column = bookings[foundIndex].position.col;

    // Change the seat back to Available
    busSeats[row][column].state = SeatState::Available;

    for (int i = foundIndex; i < bookingCount - 1; i++)
    {
        bookings[i] = bookings[i + 1];
    }

    bookingCount--;

    saveBookings("data/bookings.csv", bookings, bookingCount);

    cout << "\nBooking " << bookingID << " cancelled successfully.\n";
    cout << "Seat " << busSeats[row][column].seatCode
         << " is now available.\n";
}
<<<<<<< HEAD

// ------------------------------------------------------------
// Search booking
// ------------------------------------------------------------
== == == =
\
>>>>>>> 0b92a5ae45f92433688ee1099e38280072b8df7e
             void searchBooking()
{
    string searchValue;

    cout << "\nEnter Booking ID, CNIC, passenger name, or contact number: ";

    getline(cin, searchValue);

    bool found = false;

    // Search through all active bookings
    for (int i = 0; i < bookingCount; i++)
    {
        if (bookings[i].active &&
            (bookings[i].bookingID == searchValue ||
             bookings[i].cnicNumber == searchValue ||
             bookings[i].passengerName == searchValue ||
             bookings[i].passengerContact == searchValue))
        {
            cout << "\n========== BOOKING FOUND ==========\n";

            cout << "Booking ID       : " << bookings[i].bookingID << endl;
            cout << "Schedule ID      : " << bookings[i].scheduleID << endl;
            cout << "Passenger Name   : " << bookings[i].passengerName << endl;
            cout << "Contact Number   : " << bookings[i].passengerContact << endl;
            cout << "CNIC             : " << bookings[i].cnicNumber << endl;

            // Convert array position back to a seat code
            char rowLetter = 'A' + bookings[i].position.row;

            cout << "Seat             : "
                 << rowLetter
                 << bookings[i].position.col + 1
                 << endl;

            cout << "Seat Tier        : "
                 << seatTierToString(bookings[i].tier)
                 << endl;

            cout << "Booking Time     : "
                 << bookings[i].bookingTime
                 << endl;

            cout << "Amount Paid      : "
                 << bookings[i].amountPaid
                 << endl;

            cout << "Status           : Active" << endl;

            cout << "===================================\n";

            found = true;
        }
    }

    if (!found)
    {
        cout << "No booking found with that information.\n";
    }
}

<<<<<<< HEAD
// ------------------------------------------------------------
// Recursively count active bookings
// ------------------------------------------------------------
== == == =

>>>>>>> 0b92a5ae45f92433688ee1099e38280072b8df7e
             int countActiveBookings(int index)
{

    if (index >= bookingCount)
    {
        return 0;
    }

    int currentBooking = 0;

    if (bookings[index].active)
    {
        currentBooking = 1;
    }

    return currentBooking + countActiveBookings(index + 1);
}

<<<<<<< HEAD
// ------------------------------------------------------------
// Get total number of active bookings
// ------------------------------------------------------------
== == == =

>>>>>>> 0b92a5ae45f92433688ee1099e38280072b8df7e
             int getTotalActiveBookings()
{
    return countActiveBookings(0);
}
