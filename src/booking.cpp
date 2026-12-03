#include "booking.h"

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

Seat busSeats[BUS_ROWS][BUS_COLUMNS];
Booking bookings[MAX_BOOKINGS];
int bookingCount = 0;

void initializeBusSeats()
{
    for (int row = 0; row < BUS_ROWS; ++row)
    {
        for (int column = 0; column < BUS_COLUMNS; ++column)
        {
            busSeats[row][column].seatCode =
                string(1, static_cast<char>('A' + row)) +
                to_string(column + 1);
            busSeats[row][column].state = SeatState::Available;
            busSeats[row][column].tier = SeatTier::Standard;
            busSeats[row][column].bookingID = "";
        }
    }
}

void displayBusSeatMap()
{
    const string GREEN = "\033[32m";
    const string RED = "\033[31m";
    const string YELLOW = "\033[33m";
    const string RESET = "\033[0m";

    cout << "\n========== BUS SEAT MAP ==========\n\n";

    for (int row = 0; row < BUS_ROWS; ++row)
    {
        for (int column = 0; column < BUS_COLUMNS; ++column)
        {
            Seat &seat = busSeats[row][column];

            if (seat.state == SeatState::Available)
                cout << GREEN;
            else if (seat.state == SeatState::Booked)
                cout << RED;
            else
                cout << YELLOW;

            cout << seat.seatCode;

            if (seat.state == SeatState::Available)
                cout << "[A]";
            else if (seat.state == SeatState::Booked)
                cout << "[B]";
            else
                cout << "[R]";

            cout << RESET << " ";

            if (column == 1)
                cout << "    ";
        }
        cout << '\n';
    }

    cout << '\n'
         << GREEN << "[A] Available" << RESET
         << "   " << RED << "[B] Booked" << RESET
         << "   " << YELLOW << "[R] Reserved" << RESET << '\n';
}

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
    case SeatTier::Economy:
        return 2000;
    case SeatTier::Standard:
        return 2500;
    case SeatTier::Executive:
        return 3250;
    default:
        return 2500;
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
    tm localTime{};

#if defined(_WIN32)
    localtime_s(&localTime, &currentTime);
#else
    localtime_r(&currentTime, &localTime);
#endif

    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &localTime);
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

void saveBookings(const string &filePath,
                  const Booking bookingsToSave[],
                  int count)
{
    writeBookingsTable(filePath, bookingsToSave, count);
}

void loadBookings(const string &filePath)
{
    initializeBusSeats();
    bookingCount = 0;

    ifstream file(filePath);
    if (!file)
    {
        writeBookingsTable(filePath, bookings, bookingCount);
        return;
    }

    string line;
    getline(file, line);
    const bool tableFormat = line.find(',') == string::npos;

    int lineNumber = 1;
    while (getline(file, line))
    {
        ++lineNumber;
        if (line.empty())
            continue;

        try
        {
            Booking loaded{};

            if (tableFormat)
            {
                if (line.find('|') == string::npos)
                    continue;

                vector<string> fields;
                stringstream stream(line);
                string field;
                while (getline(stream, field, '|'))
                    fields.push_back(field);

                if (fields.empty())
                    continue;

                if (fields.front().empty())
                    fields.erase(fields.begin());
                if (!fields.empty() && fields.back().empty())
                    fields.pop_back();
                for (string &value : fields)
                {
                    size_t start = value.find_first_not_of(" \t\r");
                    size_t end = value.find_last_not_of(" \t\r");
                    value = start == string::npos
                                ? ""
                                : value.substr(start, end - start + 1);
                }

                if (fields.size() != 10 || fields[0] == "Booking ID")
                    continue;

                loaded.bookingID = fields[0];
                loaded.scheduleID = fields[1];
                loaded.passengerName = fields[2];
                loaded.passengerContact = fields[3];
                loaded.cnicNumber = fields[4];
                if (!isValidSeatCode(fields[5]))
                    throw invalid_argument("invalid seat code");
                loaded.position = getSeatPosition(fields[5]);
                loaded.tier = parseSeatTier(fields[6]);
                loaded.bookingTime = fields[7];
                loaded.amountPaid = stod(fields[8]);
                loaded.active = fields[9] == "Active";
            }
            else
            {
                string fields[11];
                stringstream stream(line);
                bool valid = true;

                for (int i = 0; i < 11; ++i)
                {
                    if (!getline(stream, fields[i], ','))
                    {
                        valid = false;
                        break;
                    }
                }

                if (!valid)
                {
                    cerr << "Warning: invalid CSV row at line "
                         << lineNumber << '\n';
                    continue;
                }

                loaded.bookingID = fields[0];
                loaded.scheduleID = fields[1];
                loaded.passengerName = fields[2];
                loaded.passengerContact = fields[3];
                loaded.cnicNumber = fields[4];
                loaded.position.row = stoi(fields[5]);
                loaded.position.col = stoi(fields[6]);
                loaded.tier = parseSeatTier(fields[7]);
                loaded.bookingTime = fields[8];
                loaded.amountPaid = stod(fields[9]);
                loaded.active = fields[10] == "1";
            }

            if (bookingCount >= MAX_BOOKINGS)
            {
                cerr << "Warning: maximum booking limit reached.\n";
                break;
            }

            if (loaded.active &&
                isValidSeatPosition(loaded.position, BUS_ROWS, BUS_COLUMNS))
            {
                Seat &seat =
                    busSeats[loaded.position.row][loaded.position.col];
                seat.state = SeatState::Booked;
                seat.tier = loaded.tier;
                seat.bookingID = loaded.bookingID;
            }

            bookings[bookingCount++] = loaded;
        }
        catch (const exception &error)
        {
            cerr << "Warning: invalid booking at line " << lineNumber
                 << ": " << error.what() << '\n';
        }
    }

    file.close();
    writeBookingsTable(filePath, bookings, bookingCount);
}

void bookSeat(string scheduleID)
{
    string seatCode;
    cout << "\nEnter seat number: ";
    cin >> seatCode;

    if (!isValidSeatCode(seatCode))
    {
        cout << "Error: Invalid seat code. Use A1 through N4.\n";
        return;
    }

    SeatPos position = getSeatPosition(seatCode);
    if (!isValidSeatPosition(position, BUS_ROWS, BUS_COLUMNS))
    {
        cout << "Error: Invalid seat position.\n";
        return;
    }

    if (busSeats[position.row][position.col].state != SeatState::Available)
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

        if (newBooking.passengerContact.length() == 11)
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

        if (newBooking.cnicNumber.length() == 13)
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
    cout << "1. Economy   - Rs. 2000\n";
    cout << "2. Standard  - Rs. 2500\n";
    cout << "3. Executive - Rs. 3250\n";
    cout << "Enter your choice: ";
    cin >> tierChoice;

    if (tierChoice == 1)
        newBooking.tier = SeatTier::Economy;
    else if (tierChoice == 2)
        newBooking.tier = SeatTier::Standard;
    else if (tierChoice == 3)
        newBooking.tier = SeatTier::Executive;
    else
    {
        cout << "Error: Invalid tier choice.\n";
        return;
    }

    double fare = calculateFare(newBooking.tier);
    double discount = calculateDiscount(fare);
    newBooking.amountPaid = fare - discount;
    newBooking.bookingTime = getCurrentDateTime();
    newBooking.active = true;

    bookings[bookingCount++] = newBooking;

    Seat &seat = busSeats[position.row][position.col];
    seat.state = SeatState::Booked;
    seat.tier = newBooking.tier;
    seat.bookingID = newBooking.bookingID;

    try
    {
        saveBookings("data/bookings.csv", bookings, bookingCount);
    }
    catch (const exception &error)
    {
        cout << "Error: " << error.what() << '\n';
        return;
    }

    cout << "\n========== BOOKING SUCCESSFUL ==========\n";
    cout << "Booking ID: " << newBooking.bookingID << '\n';
    cout << "Schedule ID: " << newBooking.scheduleID << '\n';
    cout << "Seat: " << seatCode << '\n';
    cout << "Passenger: " << newBooking.passengerName << '\n';
    cout << "Tier: " << seatTierToString(newBooking.tier) << '\n';
    cout << "Fare: Rs. " << fare << '\n';
    cout << "Discount: Rs. " << discount << '\n';
    cout << "Amount Paid: Rs. " << newBooking.amountPaid << '\n';
    cout << "Booking Time: " << newBooking.bookingTime << '\n';
    cout << "\nBooking saved successfully.\n";
}

void cancelBooking()
{
    string bookingID;
    cout << "\nEnter Booking ID to cancel: ";
    cin >> bookingID;

    int foundIndex = -1;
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
        Seat &seat = busSeats[position.row][position.col];
        seat.state = SeatState::Available;
        seat.tier = SeatTier::Standard;
        seat.bookingID = "";
    }

    bookings[foundIndex].active = false;

    try
    {
        saveBookings("data/bookings.csv", bookings, bookingCount);
    }
    catch (const exception &error)
    {
        cout << "Error: " << error.what() << '\n';
        return;
    }

    cout << "\nBooking " << bookingID << " cancelled successfully.\n";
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
