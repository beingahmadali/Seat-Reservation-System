/*
 * File: file_io.cpp
 * Project: Multi-Domain Seat Reservation System
 * Author: Muhammad Ahmad Ali (2601616)
 * Description: Implements schedule and booking file I/O, logging, and dynamic seat-grid memory.
 */

#include "file_io.h"
#include "booking.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

extern Seat busSeats[BUS_ROWS][BUS_COLUMNS];

using namespace std;

namespace
{
string trim(const string &value)
{
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos)
        return "";

    const size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

vector<string> split(const string &line, char delimiter)
{
    vector<string> fields;
    string field;
    stringstream stream(line);
    while (getline(stream, field, delimiter))
        fields.push_back(trim(field));
    if (!line.empty() && line.back() == delimiter)
        fields.push_back("");
    return fields;
}

bool isDomain(const string &value)
{
    return value == "BUS" || value == "TRAIN" || value == "AIRLINE";
}

DomainType parseDomain(const string &value)
{
    if (value == "BUS")
        return DomainType::BUS;
    if (value == "TRAIN")
        return DomainType::TRAIN;
    if (value == "AIRLINE")
        return DomainType::AIRLINE;
    throw invalid_argument("Invalid domain type: " + value);
}

SeatTier parseBusTier(const string &tier)
{
    if (tier == "Standard")
        return SeatTier::Standard;
    if (tier == "Executive")
        return SeatTier::Executive;
    if (tier == "Economy")
        return SeatTier::Economy;
    throw invalid_argument("Invalid bus seat tier: " + tier);
}

void initializeScheduleSeats(Schedule &schedule)
{
    for (int row = 0; row < MAX_SCHEDULES; ++row)
    {
        for (int column = 0; column < MAX_BOOKINGS; ++column)
            schedule.seatStates[row][column] = SeatState::Available;
    }
}

void setRoute(Schedule &schedule, const string &route)
{
    const size_t separator = route.find('-');
    if (separator == string::npos || separator == 0 ||
        separator + 1 >= route.size())
        throw invalid_argument("Invalid route: " + route);

    schedule.departureLocation = route.substr(0, separator);
    schedule.arrivalLocation = route.substr(separator + 1);
}

void setFullCsvSchedule(const vector<string> &fields, Schedule &schedule)
{
    if (fields.size() < 7)
        throw invalid_argument("Expected 7 comma-separated schedule fields");

    schedule.scheduleID = fields[0];
    schedule.domain = parseDomain(fields[1]);
    schedule.departureLocation = fields[2];
    schedule.arrivalLocation = fields[3];
    schedule.departureTime = fields[4];
    schedule.arrivalTime = fields[5];
    schedule.totalSeats = stoi(fields[6]);
}

void setCompactSchedule(const vector<string> &fields, Schedule &schedule)
{
    if (fields.size() < 6 || !isDomain(fields[0]))
        throw invalid_argument("Invalid compact schedule row");

    schedule.domain = parseDomain(fields[0]);
    schedule.scheduleID = fields[1];
    setRoute(schedule, fields[2]);

    const int rows = stoi(fields[3]);
    const int columns = stoi(fields[4]);
    if (rows <= 0 || columns <= 0 ||
        rows > MAX_SCHEDULES || columns > MAX_BOOKINGS)
        throw invalid_argument("Invalid schedule seat dimensions");

    schedule.totalSeats = rows * columns;
    schedule.departureTime.clear();
    schedule.arrivalTime.clear();
}

void markBookingSeat(const Booking &booking,
                     Schedule schedules[],
                     int scheduleCount)
{
    if (!booking.active ||
        booking.position.row < 0 || booking.position.row >= MAX_SCHEDULES ||
        booking.position.col < 0 || booking.position.col >= MAX_BOOKINGS)
        return;

    const int scheduleIndex =
        findScheduleIndex(schedules, scheduleCount, booking.scheduleID);
    if (scheduleIndex != -1)
    {
        schedules[scheduleIndex]
            .seatStates[booking.position.row][booking.position.col] =
            SeatState::Booked;
    }
}

Booking parseTableBooking(const vector<string> &rawFields)
{
    vector<string> fields = rawFields;
    if (!fields.empty() && fields.front().empty())
        fields.erase(fields.begin());
    if (!fields.empty() && fields.back().empty())
        fields.pop_back();
    for (string &field : fields)
        field = trim(field);

    if (fields.size() != 10)
        throw invalid_argument("Expected 10 columns in booking table");
    if (fields[0] == "Booking ID")
        throw invalid_argument("Header row");

    Booking booking{};
    booking.bookingID = fields[0];
    booking.scheduleID = fields[1];
    booking.passengerName = fields[2];
    booking.passengerContact = fields[3];
    booking.cnicNumber = fields[4];

    const string &seatCode = fields[5];
    if (seatCode.size() != 2 || seatCode[0] < 'A' || seatCode[0] > 'Z' ||
        seatCode[1] < '1' || seatCode[1] > '9')
        throw invalid_argument("Invalid seat code: " + seatCode);
    booking.position.row = seatCode[0] - 'A';
    booking.position.col = seatCode[1] - '1';

    booking.tier = parseBusTier(fields[6]);
    booking.bookingTime = fields[7];
    booking.amountPaid = stod(fields[8]);
    booking.active = fields[9] == "Active";
    return booking;
}

Booking parseBookingCsv(const vector<string> &fields)
{
    Booking booking{};

    if (fields.size() == 11)
    {
        booking.bookingID = fields[0];
        booking.scheduleID = fields[1];
        booking.passengerName = fields[2];
        booking.passengerContact = fields[3];
        booking.cnicNumber = fields[4];
        booking.position.row = stoi(fields[5]);
        booking.position.col = stoi(fields[6]);
        booking.tier = parseBusTier(fields[7]);
        booking.bookingTime = fields[8];
        booking.amountPaid = stod(fields[9]);
        booking.active = fields[10] == "1";
        return booking;
    }

    if (fields.size() == 9)
    {
        if (fields[1] != "BUS")
            throw invalid_argument("Non-bus booking row");

        booking.bookingID = fields[0];
        booking.scheduleID = fields[2];
        booking.position.row = stoi(fields[3]);
        booking.position.col = stoi(fields[4]);
        booking.tier = parseBusTier(fields[5]);
        booking.passengerName = fields[6];
        booking.cnicNumber = fields[7];
        booking.amountPaid = stod(fields[8]);
        booking.active = true;
        return booking;
    }

    throw invalid_argument("Unsupported booking CSV format");
}
} // namespace

int findScheduleIndex(const Schedule schedules[],
                      int scheduleCount,
                      const string &scheduleID)
{
    for (int i = 0; i < scheduleCount; ++i)
    {
        if (schedules[i].scheduleID == scheduleID)
            return i;
    }
    return -1;
}

Seat **allocateSeatGrid(int rows, int cols)
{
    if (rows <= 0 || cols <= 0)
        throw invalid_argument("Rows and columns must be positive integers.");

    Seat **grid = new Seat *[rows]();
    try
    {
        for (int row = 0; row < rows; ++row)
        {
            grid[row] = new Seat[cols];
            for (int column = 0; column < cols; ++column)
            {
                grid[row][column].seatCode =
                    string(1, static_cast<char>('A' + row)) +
                    to_string(column + 1);
                grid[row][column].state = SeatState::Available;
                grid[row][column].tier = SeatTier::Standard;
                grid[row][column].bookingID.clear();
            }
        }
    }
    catch (...)
    {
        for (int row = 0; row < rows; ++row)
            delete[] grid[row];
        delete[] grid;
        throw;
    }

    return grid;
}

int freeSeatGrid(Seat **&grid, int rows)
{
    if (grid == nullptr)
        return -1;
    if (rows < 0)
        throw invalid_argument("Row count cannot be negative.");

    for (int row = 0; row < rows; ++row)
    {
        delete[] grid[row];
        grid[row] = nullptr;
    }
    delete[] grid;
    grid = nullptr;
    return 0;
}

void loadSchedules(const string &filePath,
                   Schedule schedules[],
                   int &scheduleCount)
{
    ifstream file(filePath);
    if (!file)
        throw runtime_error("Failed to open schedules file: " + filePath);

    scheduleCount = 0;
    string line;
    int lineNumber = 0;
    while (getline(file, line))
    {
        ++lineNumber;
        line = trim(line);
        if (line.empty() || line[0] == '#')
            continue;
        if (line.find("Dummy Data") != string::npos ||
            line.find("types.h") != string::npos)
            continue;

        if (line.find_first_not_of("0123456789") == string::npos)
            continue;

        if (scheduleCount >= MAX_SCHEDULES)
        {
            cerr << "Warning: maximum schedule limit reached.\n";
            break;
        }

        try
        {
            Schedule &schedule = schedules[scheduleCount];
            if (line.find(',') != string::npos)
            {
                const vector<string> fields = split(line, ',');
                if (!fields.empty() && isDomain(fields[0]))
                    setCompactSchedule(fields, schedule);
                else
                    setFullCsvSchedule(fields, schedule);
            }
            else
            {
                istringstream stream(line);
                vector<string> fields;
                string field;
                while (stream >> field)
                    fields.push_back(field);
                setCompactSchedule(fields, schedule);
            }

            if (schedule.totalSeats <= 0)
                throw invalid_argument("Schedule must have at least one seat");

            initializeScheduleSeats(schedule);
            ++scheduleCount;
        }
        catch (const exception &error)
        {
            throw runtime_error("Invalid schedule at line " +
                                to_string(lineNumber) + ": " + error.what());
        }
    }
}

void loadBookings(const string &filePath,
                  Booking bookings[],
                  int &bookingCount,
                  Schedule schedules[],
                  int scheduleCount)
{
    bookingCount = 0;
    ifstream file(filePath);
    if (!file)
        return;

    string line;
    int lineNumber = 0;
    bool firstContentLine = true;
    while (getline(file, line) && bookingCount < MAX_BOOKINGS)
    {
        ++lineNumber;
        line = trim(line);
        if (line.empty())
            continue;
        if (line.find_first_not_of("+-") == string::npos)
            continue;

        try
        {
            Booking booking{};
            if (line.find('|') != string::npos)
            {
                booking = parseTableBooking(split(line, '|'));
            }
            else
            {
                const vector<string> fields = split(line, ',');
                if (firstContentLine &&
                    (fields[0] == "BookingID" || fields[0] == "Booking ID"))
                {
                    firstContentLine = false;
                    continue;
                }
                firstContentLine = false;
                booking = parseBookingCsv(fields);
            }

            bookings[bookingCount++] = booking;
            markBookingSeat(booking, schedules, scheduleCount);

            const int scheduleIndex =
                findScheduleIndex(schedules, scheduleCount, booking.scheduleID);
            if (booking.active && scheduleIndex != -1 &&
                schedules[scheduleIndex].domain == DomainType::BUS &&
                booking.position.row >= 0 && booking.position.row < BUS_ROWS &&
                booking.position.col >= 0 && booking.position.col < BUS_COLUMNS)
            {
                Seat &seat =
                    busSeats[booking.position.row][booking.position.col];
                seat.state = SeatState::Booked;
                seat.tier = booking.tier;
                seat.bookingID = booking.bookingID;
            }
        }
        catch (const invalid_argument &error)
        {
            if (string(error.what()) != "Header row" &&
                string(error.what()) != "Non-bus booking row")
            {
                cerr << "Warning: skipping invalid booking at line "
                     << lineNumber << ": " << error.what() << '\n';
            }
        }
        catch (const exception &error)
        {
            cerr << "Warning: skipping invalid booking at line "
                 << lineNumber << ": " << error.what() << '\n';
        }
    }

    if (bookingCount == MAX_BOOKINGS && file.peek() != char_traits<char>::eof())
        cerr << "Warning: maximum booking limit reached.\n";
}

void saveBookings(const string &filePath,
                  const Booking bookings[],
                  int bookingCount)
{
    ofstream file(filePath, ios::trunc);
    if (!file)
        throw runtime_error("Failed to open bookings file for writing: " + filePath);

    file << "| Booking ID | Schedule | Passenger | Contact | CNIC | Seat | Tier | "
            "Booking Time | Amount Paid | Status |\n";
    for (int i = 0; i < bookingCount; ++i)
    {
        const Booking &booking = bookings[i];
        string seatCode = "Invalid";
        if (booking.position.row >= 0 && booking.position.row < BUS_ROWS &&
            booking.position.col >= 0 && booking.position.col < BUS_COLUMNS)
        {
            seatCode = string(1, static_cast<char>('A' + booking.position.row)) +
                       to_string(booking.position.col + 1);
        }

        file << "| " << booking.bookingID
             << " | " << booking.scheduleID
             << " | " << booking.passengerName
             << " | " << booking.passengerContact
             << " | " << booking.cnicNumber
             << " | " << seatCode
             << " | " << seatTierToString(booking.tier)
             << " | " << booking.bookingTime
             << " | " << fixed << setprecision(2) << booking.amountPaid
             << " | " << (booking.active ? "Active" : "Cancelled")
             << " |\n";
    }

    if (!file)
        throw runtime_error("Failed while writing bookings file: " + filePath);
}

void logEvent(const string &logPath,
              const string &tag,
              const string &message)
{
    ofstream logFile(logPath, ios::app);
    if (!logFile)
    {
        cerr << "[WARN] Cannot append to log file: " << logPath << '\n';
        return;
    }

    logFile << '[' << tag << "] " << message << '\n';
    if (!logFile)
        cerr << "[WARN] Failed while writing to log file: " << logPath << '\n';
}
