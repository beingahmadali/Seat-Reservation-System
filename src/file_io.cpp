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
namespace
{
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
        return -1; // Not found --> Schedule ID does not exist in the loaded schedules
    }

    int allocateSeatGrid(Seat **&grid, int rows, int cols)
    {
        if (rows <= 0 || cols <= 0)
        {
            throw invalid_argument("Rows and columns must be positive integers.");
        }

        grid = new Seat *[rows];
        for (int i = 0; i < rows; ++i)
        {
            grid[i] = new Seat[cols];
            char rowLetter = static_cast<char>('A' + i); // Convert row index to letter (0 -> A, 1 -> B, etc.)
            for (int j = 0; j < cols; ++j)
            {
                grid[i][j].seatCode = string(1, rowLetter) + to_string(j + 1); // Seat code like "A1", "B2", etc.
                grid[i][j].state = SeatState::Available;                       // Initialize all seats as Available
                grid[i][j].tier = SeatTier::Standard;                          // Default tier for bus seats
                grid[i][j].bookingID = "";                                     // No booking ID initially
            }
        }
        return 0; // Success --> means seat grid allocated successfully
    }

    int freeSeatGrid(Seat **&grid, int rows)
    {
        if (grid == nullptr)
        {
            return -1; // Error: grid is null
        }

        for (int i = 0; i < rows; ++i)
        {
            delete[] grid[i]; // Free each row
            grid[i] = nullptr;
        }
        delete[] grid; // Free the array of row pointers
        grid = nullptr;
        return 0; // Success --> means seat grid freed successfully
    }

    void loadSchedules(const string &filePath, Schedule schedules[], int &scheduleCount)
    {
        ifstream file(filePath);
        if (!file.is_open())
        {
            throw runtime_error("Failed to open schedules file: " + filePath);
        }

        string line;
        scheduleCount = 0; // Reset schedule count before loading
        while (getline(file, line) && scheduleCount < MAX_SCHEDULES)
        {
            if (line.empty())
            {
                continue; // Skip blank lines
            }

            istringstream ss(line);
            string token;

            // Read scheduleID
            if (!getline(ss, token, ','))
                continue;
            schedules[scheduleCount].scheduleID = token;

            // Read domain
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

            // Read departureLocation
            if (!getline(ss, token, ','))
                continue;
            schedules[scheduleCount].departureLocation = token;

            // Read arrivalLocation
            if (!getline(ss, token, ','))
                continue;
            schedules[scheduleCount].arrivalLocation = token;

            // Read departureTime
            if (!getline(ss, token, ','))
                continue;
            schedules[scheduleCount].departureTime = token;

            // Read arrivalTime
            if (!getline(ss, token, ','))
                continue;
            schedules[scheduleCount].arrivalTime = token;

            // Read totalSeats
            if (!getline(ss, token, ','))
                continue;
            schedules[scheduleCount].totalSeats = stoi(token);

            // Initialize seat states as Available for this schedule
            for (int r = 0; r < MAX_SCHEDULES; ++r)
            {
                for (int c = 0; c < MAX_BOOKINGS; ++c)
                {
                    schedules[scheduleCount].seatStates[r][c] = SeatState::Available;
                }
            }

            ++scheduleCount; // Move to next schedule slot
        }
    }
}