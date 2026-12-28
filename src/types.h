// Prevent this header from being included more than once in one source file.
#ifndef TYPES_H
#define TYPES_H

// Use strings for names, IDs, routes, and times.
#include <string>

// Let this file use standard library names without the std:: prefix.
using namespace std;

// Set the maximum number of schedules stored by the program.
const int MAX_SCHEDULES = 50;
// Set the maximum number of bookings stored by the program.
const int MAX_BOOKINGS = 500;

// Set the number of rows in the bus seat grid.
const int BUS_ROWS = 12;
// Set the number of columns in the bus seat grid.
const int BUS_COLUMNS = 4;

// Calculate the total number of seats in the bus grid.
const int BUS_TOTAL_SEATS = BUS_ROWS * BUS_COLUMNS;

// List the transport types supported by the system.
enum class DomainType
{
    // Identify a bus schedule.
    BUS,
    // Identify a train schedule.
    TRAIN,
    // Identify an airline schedule.
    AIRLINE
};

// List the possible states of a seat.
enum class SeatState
{
    // This seat is free to book.
    Available,
    // This seat has an active booking.
    Booked,
    // This seat is held as reserved.
    Reserved
};

// List the service tiers that bookings can use.
enum class SeatTier
{
    Standard,    // Basic service tier.
    Executive,   // Higher service tier for buses and trains.
    Economy,     // Economy service tier.
    ACBusiness,  // Air-conditioned business service tier.
    Berth,       // Berth service tier for trains.
    Sleeper,     // Sleeper service tier for trains.
    EconomyPlus, // Higher economy service tier for airlines.
    Business,    // Business service tier for airlines.
    FirstClass   // Premium service tier for airlines.
};

// Store the row and column of a seat in a grid.
struct SeatPos
{
    int row; // Store the seat's zero-based row number.
    int col; // Store the seat's zero-based column number.
};

// Store the details for one seat.
struct Seat
{
    string seatCode;  // Store the seat label, such as A1 or B2.
    SeatState state;  // Store whether this seat is free, booked, or reserved.
    SeatTier tier;    // Store the service tier assigned to this seat.
    string bookingID; // Store the linked booking ID, if there is one.
};

// Store one transport schedule and its seat states.
struct Schedule
{
    string scheduleID;        // Store the unique ID for this schedule.
    DomainType domain;        // Store whether it is a bus, train, or airline schedule.
    string departureLocation; // Store the city where the trip starts.
    string arrivalLocation;   // Store the city where the trip ends.
    string departureTime;     // Store the scheduled departure date and time.
    string arrivalTime;       // Store the scheduled arrival date and time.
    int totalSeats;           // Store the number of seats on this schedule.
    // Store seat states in a fixed-size two-dimensional array.
    SeatState seatStates[MAX_SCHEDULES][MAX_BOOKINGS];
};

// Store the details for one passenger booking.
struct Booking
{
    string bookingID;        // Store the unique ID for this booking.
    string scheduleID;       // Store the ID of the schedule being booked.
    string passengerName;    // Store the passenger's name.
    string passengerContact; // Store the passenger's contact number.
    string cnicNumber;       // Store the passenger's CNIC number.
    SeatPos position;        // Store the row and column of the selected seat.
    SeatTier tier;           // Store the selected service tier.
    string bookingTime;      // Store when this booking was created.
    double amountPaid;       // Store the fare paid for the booking.
    bool active;             // Mark whether the booking is active or cancelled.
};

// End the header guard started at the top of this file.
#endif