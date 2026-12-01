/*
- File: file_io.cpp
- Project: Multi-Domain Seat Reservation System (Bus Module)
- Author: Muhammad Ahmad Ali (2601616)
- Description: Implements dynamic 2-D seat grid memory, schedules.txt & bookings.csv I/O,
-              append-mode logging (system.log), and exception handling.
 */

#include "file_io.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>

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
    ifstream file(filePath);
    if (!file.is_open())
    {
        throw runtime_error("Failed to open schedules file: " + filePath);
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

        for (int r = 0; r < MAX_SCHEDULES; ++r)
        {
            for (int c = 0; c < MAX_BOOKINGS; ++c)
            {
                schedules[scheduleCount].seatStates[r][c] = SeatState::Available;
            }
        }

        ++scheduleCount;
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

        Booking b;
        b.bookingID = bId;
        b.scheduleID = sId;
        b.passengerName = name;
        b.passengerContact = "";
        b.cnicNumber = cnic;
        b.position.row = stoi(rowStr);
        b.position.col = stoi(colStr);
        b.tier = parseBusTier(tierStr);
        b.bookingTime = "";
        b.amountPaid = stod(fareStr);
        b.active = true;

        int sIdx = findScheduleIndex(schedules, scheduleCount, b.scheduleID);
        if (sIdx != -1)
        {
            int r = b.position.row;
            int c = b.position.col;
            if (r >= 0 && r < MAX_SCHEDULES && c >= 0 && c < MAX_BOOKINGS)
            {
                schedules[sIdx].seatStates[r][c] = SeatState::Booked;
            }
        }

        bookings[bookingCount] = b;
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

<<<<<<< HEAD
    void loadBookings(const string &filePath, Booking bookings[], int &bookingCount, Schedule schedules[], int scheduleCount)
    {
        bookingCount = 0; // Start fresh before loading bookings
        ifstream file(filePath);
        if (!file.is_open())
        {
            return; // First run: bookings.csv may not exist yet
        }

        string line;
        int lineNo = 0;
        while (getline(file, line) && bookingCount < MAX_BOOKINGS)
        {
            ++lineNo;
            if (line.empty())
            {
                continue; // Skip blank lines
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
                continue; // Load only BUS bookings during the Bus stage
            }

            Booking b;
            b.bookingID = bId;
            b.scheduleID = sId;
            b.passengerName = name;
            b.passengerContact = ""; 
            b.cnicNumber = cnic;
            b.position.row = stoi(rowStr);
            b.position.col = stoi(colStr);
            b.tier = parseBusTier(tierStr);
            b.bookingTime = ""; // Agar CSV mein time column ho toh wahan se bharo
            b.amountPaid = stod(fareStr);
            b.active = true;

            int sIdx = findScheduleIndex(schedules, scheduleCount, b.scheduleID);
            if (sIdx != -1)
            {
                int r = b.position.row;
                int c = b.position.col;
                if (r >= 0 && r < MAX_SCHEDULES && c >= 0 && c < MAX_BOOKINGS)
                {
                    schedules[sIdx].seatStates[r][c] = SeatState::Booked;
                }
            }

            bookings[bookingCount] = b;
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
                continue; // Skip cancelled bookings
            }

            // Example: Apne types.h ke exact member names ke mutabik update karo
            out << bookings[i].bookingID << ","
                << "BUS" << ","
                << bookings[i].scheduleID << ","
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
=======
    logFile << "[" << tag << "] " << message << "\n";
>>>>>>> 0b92a5ae45f92433688ee1099e38280072b8df7e
}