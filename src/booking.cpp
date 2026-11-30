/*
 * NAME: MOMIN KHAN
 * File: booking.cpp
 * Project: Multi-Domain Seat Reservation System
 * Description: Handles bus seat booking logic.
 */

#include "booking.h"
#include "types.h"
#include <iostream>
#include <string>

using namespace std;

// Temporary 2-D seat array for the bus.
// 14 rows x 4 columns = 56 complete Seat objects.
Seat busSeats[BUS_ROWS][BUS_COLUMNS];


// Display the current 2-D bus seat map.
void displayBusSeatMap()
{
    cout << "\n========== BUS SEAT MAP ==========\n\n";

    for (int row = 0; row < BUS_ROWS; row++)
    {
        for (int column = 0; column < BUS_COLUMNS; column++)
        {
            // Display the seat code first.
            cout << busSeats[row][column].seatCode;

            // Display the current state of the seat.
            if (busSeats[row][column].state == SeatState::Available)
            {
                cout << "[A]";
            }
            else if (busSeats[row][column].state == SeatState::Booked)
            {
                cout << "[B]";
            }
            else if (busSeats[row][column].state == SeatState::Reserved)
            {
                cout << "[R]";
            }

            cout << "\t";

            // Create an aisle between column 2 and column 3.
            if (column == 1)
            {
                cout << " | \t";
            }
        }

        cout << endl;
    }

    cout << "\n[A] Available  [B] Booked  [R] Reserved\n";
    cout << "==================================\n";
}

// Initialize all bus seats.
void initializeBusSeats()
{
    for (int row = 0; row < BUS_ROWS; row++)
    {
        for (int column = 0; column < BUS_COLUMNS; column++)
        {
            // Generate seat code: A1, A2, A3, A4, B1, etc.
            busSeats[row][column].seatCode =
                string(1, 'A' + row) + char('1' + column);

            // Every seat starts as available.
            busSeats[row][column].state = SeatState::Available;

            // Temporary default tier for all bus seats.
            busSeats[row][column].tier = SeatTier::Standard;

            // No booking is associated initially.
            busSeats[row][column].bookingID = "";
        }
    }
}


// Check whether the entered seat code has the correct format.
// Valid examples: A1, A4, B2, N4
bool isValidSeatCode(string seatCode)
{
    // Seat code must contain exactly two characters.
    if (seatCode.length() != 2)
    {
        return false;
    }

    // First character must be a row from A to N.
    if (seatCode[0] < 'A' || seatCode[0] > 'N')
    {
        return false;
    }

    // Second character must be a column from 1 to 4.
    if (seatCode[1] < '1' || seatCode[1] > '4')
    {
        return false;
    }

    return true;
}


// Convert a seat code such as "A3" into a SeatPos.
// Example: A3 -> row 0, column 2
SeatPos getSeatPosition(string seatCode)
{
    SeatPos position;

    // Convert A-N into row numbers 0-13.
    position.row = seatCode[0] - 'A';

    // Convert 1-4 into column numbers 0-3.
    position.column = seatCode[1] - '1';

    return position;
}


bool isValidSeatPosition(SeatPos position, int rows, int columns)
{
    if (position.row >= 0 && position.row < rows &&
        position.column >= 0 && position.column < columns)
    {
        return true;
    }

    return false;
}


// Book a bus seat.
void bookSeat()
{
    string seatCode;

    cout << "Enter seat code (A1-N4): ";
    cin >> seatCode;

    // First check whether the entered code has a valid format.
    if (!isValidSeatCode(seatCode))
    {
        cout << "Invalid seat code." << endl;
        return;
    }

    // Convert the seat code into row and column.
    SeatPos position = getSeatPosition(seatCode);

    // Check whether the position exists in the bus layout.
    if (!isValidSeatPosition(position, BUS_ROWS, BUS_COLUMNS))
    {
        cout << "Invalid seat position." << endl;
        return;
    }

    // Check the state field of the Seat object.
   if (busSeats[position.row][position.column].state != SeatState::Available)
{
    cout << "Seat is not available." << endl;
    return;
}

    // Change only the state of this Seat object.
    busSeats[position.row][position.column].state = SeatState::Booked;

    cout << "Seat " << seatCode
         << " has been booked successfully." << endl;
}
