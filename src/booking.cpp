#include "booking.h"
#include "file_io.h"
#include "display_stats.h"
#include <algorithm>
#include <array>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
extern Schedule schedules[MAX_SCHEDULES];
extern int scheduleCount;
extern Seat busSeats[BUS_ROWS][BUS_COLUMNS];
Booking bookings[MAX_BOOKINGS];
int bookingCount = 0;



bool isValidSeatCode(string seatCode)
{
    if (seatCode.length() != 2)
        return false;

    char row = seatCode[0];
    char column = seatCode[1];

    return row >= 'A' && row < 'A' + BUS_ROWS &&
           column >= '1' && column < '1' + BUS_COLUMNS;
}

SeatPos getSeatPosition(string seatCode)
{
    SeatPos position;
    position.row = seatCode[0] - 'A';
    position.col = seatCode[1] - '1';
    return position;
}

bool isValidSeatPosition(SeatPos position, int rows, int columns)
{
    return position.row >= 0 && position.row < rows &&
           position.col >= 0 && position.col < columns;
}

string seatTierToString(SeatTier tier)
{
    switch (tier)
    {
    case SeatTier::Economy:
        return "Economy";
    case SeatTier::Standard:
        return "Standard";
    case SeatTier::Executive:
        return "Executive";
    case SeatTier::ACBusiness:
        return "ACBusiness";
    case SeatTier::Berth:
        return "Berth";
    case SeatTier::Sleeper:
        return "Sleeper";
    case SeatTier::EconomyPlus:
        return "EconomyPlus";
    case SeatTier::Business:
        return "Business";
    case SeatTier::FirstClass:
        return "FirstClass";
    default:
        return "Unknown";
    }
}

SeatTier parseSeatTier(string tier)
{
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

    return SeatTier::Standard;
}

double calculateFare(SeatTier tier)
{
    switch (tier)
    {
    case SeatTier::Economy: return 2000;
    case SeatTier::Standard: return 2500;
    case SeatTier::Executive: return 3250;
    case SeatTier::Berth: return 6240;
    case SeatTier::Sleeper: return 7200;
    case SeatTier::EconomyPlus: return 24050;
    case SeatTier::Business: return 37000;
    case SeatTier::ACBusiness: return 6240;
    case SeatTier::FirstClass: return 55500;
    default: return 2500;
    }
}

double calculateDiscount(double)
{
    return 0;
}

string generateBookingID()
{
    int highest = 1000;

    for (int i = 0; i < bookingCount; ++i)
    {
        if (bookings[i].bookingID.rfind("BKG-", 0) == 0)
        {
            try
            {
                int number = stoi(bookings[i].bookingID.substr(4));
                if (number > highest)
                    highest = number;
            }
            catch (...)
            {
            }
        }
    }

    return "BKG-" + to_string(highest + 1);
}

string getCurrentDateTime()
{
    time_t currentTime = time(nullptr);

    // Convert current time to local time
    tm *localTime = localtime(&currentTime);

    char buffer[20];

    // Format the date and time as YYYY-MM-DD HH:MM
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", localTime);

    return string(buffer);
}

static void writeBookingsTable(const string &filePath,
                               const Booking records[],
                               int count)
{
    const array<string, 10> headers = {
        "Booking ID", "Schedule", "Passenger", "Contact", "CNIC",
        "Seat", "Tier", "Booking Time", "Amount Paid", "Status"};
    vector<array<string, 10>> rows;
    array<size_t, 10> widths;

    for (size_t column = 0; column < headers.size(); ++column)
        widths[column] = headers[column].size();
    for (int i = 0; i < count; ++i)
    {
        if (!records[i].active)
            continue;

        string seatCode = "Invalid";
        if (isValidSeatPosition(records[i].position, BUS_ROWS, BUS_COLUMNS))
        {
            seatCode = string(1, static_cast<char>('A' + records[i].position.row)) +
                       to_string(records[i].position.col + 1);
        }

        ostringstream amount;
        amount << fixed << setprecision(2) << records[i].amountPaid;

        array<string, 10> row = {
            records[i].bookingID,
            records[i].scheduleID,
            records[i].passengerName,
            records[i].passengerContact,
            records[i].cnicNumber,
            seatCode,
            seatTierToString(records[i].tier),
            records[i].bookingTime,
            amount.str(),
            "Active"};

        for (size_t column = 0; column < row.size(); ++column)
            widths[column] = max(widths[column], row[column].size());
        rows.push_back(row);
    }

    ofstream table(filePath, ios::trunc);
    if (!table)
        throw runtime_error("Could not open bookings file for writing: " +
                            filePath);

    auto writeBorder = [&]()
    {
        for (size_t width : widths)
            table << '+' << string(width + 2, '-');
        table << "+\n";
    };

    auto writeRow = [&](const array<string, 10> &row)
    {
        for (size_t column = 0; column < row.size(); ++column)
            table << "| " << left << setw(static_cast<int>(widths[column]))
                  << row[column] << ' ';
        table << "|\n";
    };

    writeBorder();
    writeRow(headers);
    writeBorder();
    for (const auto &row : rows)
        writeRow(row);
    writeBorder();

    if (!table)
        throw runtime_error("Could not write bookings table: " + filePath);
}



void bookSeat(string scheduleID)
{
    
    // Find the schedule for this booking.
int scheduleIndex = findScheduleIndex(
    schedules,
    scheduleCount,
    scheduleID
);

if (scheduleIndex == -1)
{
    cout << "Error: Schedule not found.\n";
    return;
}
    
    string seatCode;
    cout << "\nEnter seat number: ";
    cin >> seatCode;

    int rows = BUS_ROWS;
    int columns = BUS_COLUMNS;
    if (schedules[scheduleIndex].domain == DomainType::AIRLINE)
    {
        rows = (schedules[scheduleIndex].totalSeats + 5) / 6;
        columns = 6;
    }
    else if (schedules[scheduleIndex].domain == DomainType::TRAIN)
    {
        rows = (schedules[scheduleIndex].totalSeats + 3) / 4;
        columns = 4;
    }

    if (seatCode.length() != 2)
    {
        cout << "Error: Invalid seat code.\n";
        return;
    }

    SeatPos position = getSeatPosition(seatCode);
    if (!isValidSeatPosition(position, rows, columns))
    {
        cout << "Error: Invalid seat position.\n";
        return;
    }

    if (schedules[scheduleIndex].seatStates[position.row][position.col] != SeatState::Available)
    {
        cout << "Error: Seat " << seatCode
             << " is already booked or reserved.\n";
        return;
    }

    if (bookingCount >= MAX_BOOKINGS)
    {
        cout << "Error: Booking storage is full.\n";
        return;
    }

    Booking newBooking{};
    newBooking.bookingID = generateBookingID();
    newBooking.scheduleID = scheduleID;
    newBooking.position = position;

    cin.ignore();

    cout << "Enter passenger name: ";
    getline(cin, newBooking.passengerName);

    while (true)
    {
        cout << "Enter passenger contact (11 digits): ";
        if (!getline(cin, newBooking.passengerContact))
        {
            cout << "Error: Could not read passenger contact.\n";
            return;
        }

        if (newBooking.passengerContact.length() == 11 &&
            all_of(newBooking.passengerContact.begin(), newBooking.passengerContact.end(), ::isdigit))
            break;

        cout << "Error: Invalid contact number. Must be 11 digits. Please try again.\n";
    }

    while (true)
    {
        cout << "Enter CNIC number (13 digits): ";
        if (!getline(cin, newBooking.cnicNumber))
        {
            cout << "Error: Could not read CNIC number.\n";
            return;
        }

        if (newBooking.cnicNumber.length() == 13 &&
            all_of(newBooking.cnicNumber.begin(), newBooking.cnicNumber.end(), ::isdigit))
            break;

        cout << "Error: Invalid CNIC number. Must be 13 digits. Please try again.\n";
    }

    // cout << "Enter CNIC number: ";
    // if (newBooking.cnicNumber.length() == 13)
    // {
    //     getline(cin, newBooking.cnicNumber);
    // }

    // else
    // {
    //     cout << "Error: Invalid CNIC number. Must be 13 digits.\n";
    //     return;
    // }

    int tierChoice = 0;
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
    cin >> tierChoice;

    if (tierChoice == 1)
        newBooking.tier = SeatTier::Economy;
    else if (tierChoice == 2)
        newBooking.tier = schedules[scheduleIndex].domain == DomainType::TRAIN ? SeatTier::Berth :
                          schedules[scheduleIndex].domain == DomainType::AIRLINE ? SeatTier::EconomyPlus : SeatTier::Standard;
    else if (tierChoice == 3)
        newBooking.tier = schedules[scheduleIndex].domain == DomainType::TRAIN ? SeatTier::Sleeper :
                          schedules[scheduleIndex].domain == DomainType::AIRLINE ? SeatTier::Business : SeatTier::Executive;
    else if (tierChoice == 4 && schedules[scheduleIndex].domain == DomainType::AIRLINE)
        newBooking.tier = SeatTier::FirstClass;
    else
    {
        cout << "Error: Invalid tier choice.\n";
        return;
    }

    double fare = calculateFare(newBooking.tier);
    if (schedules[scheduleIndex].domain == DomainType::TRAIN && newBooking.tier == SeatTier::Economy)
        fare = 4800;
    if (schedules[scheduleIndex].domain == DomainType::AIRLINE)
    {
        if (newBooking.tier == SeatTier::Economy) fare = 18500;
        if (newBooking.tier == SeatTier::EconomyPlus) fare = 24050;
        if (newBooking.tier == SeatTier::Business) fare = 37000;
        if (newBooking.tier == SeatTier::FirstClass) fare = 55500;
    }
    double discount = calculateDiscount(fare);
    newBooking.amountPaid = fare - discount;
    newBooking.bookingTime = getCurrentDateTime();
    newBooking.active = true;

    bookings[bookingCount++] = newBooking;

// Mark the seat as booked in the bus seat map.
Seat &seat = busSeats[position.row][position.col];

seat.state = SeatState::Booked;
seat.tier = newBooking.tier;
seat.bookingID = newBooking.bookingID;

// Also mark the seat as booked in the selected schedule.
schedules[scheduleIndex].seatStates[position.row][position.col] =
    SeatState::Booked;

try
{
    saveBookings("data/bookings.csv", bookings, bookingCount);
}
catch (const exception &error)
{
    cout << "Error: " << error.what() << '\n';
    return;
}

cout << "\nBooking saved successfully.\n";

// Mudassir's function displays the complete ticket
printTicket(newBooking);
}

void cancelBooking()
{
    string bookingID;
    cout << "\nEnter Booking ID to cancel: ";
    cin >> bookingID;

    int foundIndex = -1;

    // Find the booking in the bookings array.
    for (int i = 0; i < bookingCount; ++i)
    {
        if (bookings[i].bookingID == bookingID)
        {
            foundIndex = i;
            break;
        }
    }

    if (foundIndex == -1)
    {
        cout << "Booking not found.\n";
        return;
    }

    if (!bookings[foundIndex].active)
    {
        cout << "This booking is already cancelled.\n";
        return;
    }

    SeatPos position = bookings[foundIndex].position;

    if (isValidSeatPosition(position, BUS_ROWS, BUS_COLUMNS))
    {
        // Make the seat available in the bus seat map.
        Seat &seat = busSeats[position.row][position.col];

        seat.state = SeatState::Available;
        seat.tier = SeatTier::Standard;
        seat.bookingID = "";

        // Find the schedule to which this booking belongs.
        int scheduleIndex = findScheduleIndex(
            schedules,
            scheduleCount,
            bookings[foundIndex].scheduleID
        );

        // Also make the seat available in the schedule's seat grid.
        if (scheduleIndex != -1)
        {
            schedules[scheduleIndex].seatStates[position.row][position.col] =
                SeatState::Available;
        }
    }

    // Mark the booking as cancelled.
    bookings[foundIndex].active = false;

    // Save the updated bookings to the CSV file.
    try
    {
        saveBookings("data/bookings.csv", bookings, bookingCount);
    }
    catch (const exception &error)
    {
        cout << "Error: " << error.what() << '\n';
        return;
    }

    cout << "\nBooking " << bookingID
         << " cancelled successfully.\n";
}
void searchBooking()
{
    string searchValue;
    cout << "\nEnter Booking ID, CNIC, passenger name, or contact number: ";
    getline(cin, searchValue);

    bool found = false;
    for (int i = 0; i < bookingCount; ++i)
    {
        if (bookings[i].active &&
            (bookings[i].bookingID == searchValue ||
             bookings[i].cnicNumber == searchValue ||
             bookings[i].passengerName == searchValue ||
             bookings[i].passengerContact == searchValue))
        {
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

            found = true;
        }
    }

    if (!found)
        cout << "No booking found with that information.\n";
}

int countActiveBookings(int index)
{
    if (index >= bookingCount)
        return 0;

    int current = bookings[index].active ? 1 : 0;
    return current + countActiveBookings(index + 1);
}

int getTotalActiveBookings()
{
    return countActiveBookings(0);
}