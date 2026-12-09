/*
- File: file_io.cpp
- Project: Multi-Domain Seat Reservation System (Bus Module)
- Author: Muhammad Ahmad Ali (2601616)
- Description: Implements dynamic 2-D seat grid memory, schedules.txt & bookings.csv I/O,
-              append-mode logging (system.log), and exception handling.
 */

#include "file_io.h" // Import the file_io.h pre-defined functions and structures for file I/O operations.
#include <fstream>
#include "types.h"
#include <sstream>
#include <stdexcept>
#include <iostream>
extern Seat busSeats[BUS_ROWS][BUS_COLUMNS];
using namespace std;

SeatTier parseBusTier(const string &tierStr)
{
    if (tierStr == "Standard")
        return SeatTier::Standard;
    else if (tierStr == "Executive")
        return SeatTier::Executive;
    else if (tierStr == "Economy")
        return SeatTier::Economy;
    else
        throw invalid_argument("Invalid seat tier: " + tierStr);
}

string busTierToString(SeatTier tier)
{
    switch (tier)
    {
    case SeatTier::Standard:
        return "Standard";
    case SeatTier::Executive:
        return "Executive";
    case SeatTier::Economy:
        return "Economy";
    default:
        throw invalid_argument("Invalid seat tier enum value");
    }
}

int findScheduleIndex(const Schedule schedules[], int scheduleCount, const string &scheduleID)
{
    for (int i = 0; i < scheduleCount; ++i)
    {
        if (schedules[i].scheduleID == scheduleID)
        {
            return i;
        }
    }
    return -1;
}

Seat **allocateSeatGrid(int rows, int cols)
{
    if (rows <= 0 || cols <= 0)
    {
        throw invalid_argument("Rows and columns must be positive integers.");
    }

    Seat **grid = new Seat *[rows];
    for (int i = 0; i < rows; ++i)
    {
        grid[i] = new Seat[cols];
        char rowLetter = static_cast<char>('A' + i);
        for (int j = 0; j < cols; ++j)
        {
            grid[i][j].seatCode = string(1, rowLetter) + to_string(j + 1);
            grid[i][j].state = SeatState::Available;
            grid[i][j].tier = SeatTier::Standard;
            grid[i][j].bookingID = "";
        }
    }
    return grid;
}

int freeSeatGrid(Seat **&grid, int rows)
{
    if (grid == nullptr)
    {
        return -1;
    }

    for (int i = 0; i < rows; ++i)
    {
        delete[] grid[i];
        grid[i] = nullptr;
    }
    delete[] grid;
    grid = nullptr;
    return 0;
}

void loadSchedules(const string &filePath, Schedule schedules[], int &scheduleCount)
{
    // Try to open the schedules file.
    ifstream file(filePath);

    // If the file does not exist, create it.
    if (!file.is_open())
    {
        ofstream createFile(filePath);

        if (!createFile.is_open())
        {
            throw runtime_error("Failed to create schedules file: " + filePath);
        }

        // Create the default bus schedule.
        createFile << "BUS001,BUS,Islamabad,Lahore,09:00,13:00,48\n";

        createFile.close();

        // Open the newly created file.
        file.open(filePath);

        if (!file.is_open())
        {
            throw runtime_error("Failed to open schedules file: " + filePath);
        }
    }

    string line;
    scheduleCount = 0;

    while (getline(file, line) && scheduleCount < MAX_SCHEDULES)
    {
        if (line.empty())
        {
            continue;
        }

        istringstream ss(line);
        string token;

        if (!getline(ss, token, ','))
            continue;
        schedules[scheduleCount].scheduleID = token;

        if (!getline(ss, token, ','))
            continue;

        if (token == "BUS")
            schedules[scheduleCount].domain = DomainType::BUS;
        else if (token == "TRAIN")
            schedules[scheduleCount].domain = DomainType::TRAIN;
        else if (token == "AIRLINE")
            schedules[scheduleCount].domain = DomainType::AIRLINE;
        else
            throw invalid_argument("Invalid domain type in schedules file: " + token);

        if (!getline(ss, token, ','))
            continue;
        schedules[scheduleCount].departureLocation = token;

        if (!getline(ss, token, ','))
            continue;
        schedules[scheduleCount].arrivalLocation = token;

        if (!getline(ss, token, ','))
            continue;
        schedules[scheduleCount].departureTime = token;

        if (!getline(ss, token, ','))
            continue;
        schedules[scheduleCount].arrivalTime = token;

        if (!getline(ss, token, ','))
            continue;
        schedules[scheduleCount].totalSeats = stoi(token);

        // Initially mark all seats as available.
        for (int r = 0; r < MAX_SCHEDULES; ++r)
        {
            for (int c = 0; c < MAX_BOOKINGS; ++c)
            {
                schedules[scheduleCount].seatStates[r][c] = SeatState::Available;
            }
        }

        ++scheduleCount;
    }

    // If the file existed but was empty, create a default schedule.
    if (scheduleCount == 0)
    {
        ofstream createFile(filePath, ios::trunc);

        if (!createFile.is_open())
        {
            throw runtime_error("Failed to create default schedule: " + filePath);
        }

        createFile << "BUS001,BUS,Islamabad,Lahore,09:00,13:00,48\n";
        createFile.close();

        // Add the default schedule directly to memory.
        schedules[0].scheduleID = "BUS001";
        schedules[0].domain = DomainType::BUS;
        schedules[0].departureLocation = "Islamabad";
        schedules[0].arrivalLocation = "Lahore";
        schedules[0].departureTime = "09:00";
        schedules[0].arrivalTime = "13:00";
        schedules[0].totalSeats = BUS_TOTAL_SEATS;

        // Mark all seats as available.
        for (int r = 0; r < MAX_SCHEDULES; ++r)
        {
            for (int c = 0; c < MAX_BOOKINGS; ++c)
            {
                schedules[0].seatStates[r][c] = SeatState::Available;
            }
        }

        scheduleCount = 1;
    }
}

void loadBookings(const string &filePath, Booking bookings[], int &bookingCount, Schedule schedules[], int scheduleCount)
{
    bookingCount = 0;

    ifstream file(filePath);
    if (!file.is_open())
    {
        return;
    }

    string line;
    int lineNo = 0;

    while (getline(file, line) && bookingCount < MAX_BOOKINGS)
    {
        ++lineNo;

        if (line.empty())
        {
            continue;
        }

        stringstream ss(line);
        string bId, domainStr, sId, rowStr, colStr, tierStr, name, cnic, fareStr;

        if (!getline(ss, bId, ',') ||
            !getline(ss, domainStr, ',') ||
            !getline(ss, sId, ',') ||
            !getline(ss, rowStr, ',') ||
            !getline(ss, colStr, ',') ||
            !getline(ss, tierStr, ',') ||
            !getline(ss, name, ',') ||
            !getline(ss, cnic, ',') ||
            !getline(ss, fareStr))
        {
            throw runtime_error("Invalid CSV format at line " + to_string(lineNo));
        }

        if (domainStr != "BUS")
        {
            continue;
        }

        Booking booking;

        booking.bookingID = bId;
        booking.scheduleID = sId;
        booking.passengerName = name;
        booking.passengerContact = "";
        booking.cnicNumber = cnic;
        booking.position.row = stoi(rowStr);
        booking.position.col = stoi(colStr);
        booking.tier = parseBusTier(tierStr);
        booking.bookingTime = "";
        booking.amountPaid = stod(fareStr);
        booking.active = true;

        // Find the schedule that this booking belongs to.
        int sIdx = findScheduleIndex(
            schedules,
            scheduleCount,
            booking.scheduleID
        );

        if (sIdx != -1)
        {
            int r = booking.position.row;
            int c = booking.position.col;

            // Check that the position is valid for the bus seat map.
            if (r >= 0 && r < BUS_ROWS &&
                c >= 0 && c < BUS_COLUMNS)
            {
                // Mark the seat as booked in the schedule.
                schedules[sIdx].seatStates[r][c] = SeatState::Booked;

                // Also update the bus seat map.
                busSeats[r][c].state = SeatState::Booked;
                busSeats[r][c].tier = booking.tier;
                busSeats[r][c].bookingID = booking.bookingID;
            }
        }

        // Store the loaded booking in the bookings array.
        bookings[bookingCount] = booking;
        ++bookingCount;
    }
}
void saveBookings(const string &filePath, const Booking bookings[], int bookingCount)
{
    ofstream out(filePath, ios::trunc);
    if (!out.is_open())
    {
        throw runtime_error("Failed to open bookings file for writing: " + filePath);
    }

    for (int i = 0; i < bookingCount; ++i)
    {
        if (!bookings[i].active)
        {
            continue;
        }

        out << bookings[i].bookingID << ","
            << "BUS" << ","
            << bookings[i].scheduleID << ","
            << bookings[i].position.row << ","
            << bookings[i].position.col << ","
            << busTierToString(bookings[i].tier) << ","
            << bookings[i].passengerName << ","
            << bookings[i].cnicNumber << ","
            << bookings[i].amountPaid << "\n";
    }
}

void logEvent(const string &logPath, const string &tag, const string &message)
{
    ofstream logFile(logPath, ios::app);
    if (!logFile.is_open())
    {
        cerr << "[WARN] Cannot append to log file: " << logPath << "\n";
        return;
    }

    logFile << "[" << tag << "] " << message << "\n";
}