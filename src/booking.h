// Prevent this header from being included more than once in one source file.
#ifndef BOOKING_H
#define BOOKING_H

// Include the shared structures and enums used by booking functions.
#include "types.h"
// Provide the standard string type used in function declarations.
#include <string>

// Let this header use standard library names without the std:: prefix.
using namespace std;

// Declare the shared array that stores all bookings.
extern Booking bookings[MAX_BOOKINGS];

// Declare the shared count of bookings currently stored in the array.
extern int bookingCount;

// Set every bus seat to its initial state.
void initializeBusSeats();

// Print the bus seat map.
void displayBusSeatMap();

// Check whether a seat code uses a letter and a supported column number.
bool isValidSeatCode(string seatCode);

// Convert a seat code into zero-based row and column numbers.
SeatPos getSeatPosition(string seatCode);

// Check whether a seat position fits inside the given grid size.
bool isValidSeatPosition(SeatPos position, int rows, int columns);

// Run the steps required to book a seat on the given schedule.
void bookSeat(string scheduleID);

// Cancel an existing booking.
void cancelBooking();

// Search for a booking using passenger or booking information.
void searchBooking();

// Return the fare for the selected service tier.
double calculateFare(SeatTier tier);

// Return the discount for the given fare.
double calculateDiscount(double fare);

// Create the next booking ID.
string generateBookingID();

// Return the current local date and time as text.
string getCurrentDateTime();

// Convert a service tier into readable text.
string seatTierToString(SeatTier tier);

// Convert service-tier text into its enum value.
SeatTier parseSeatTier(string tier);

// Count active bookings from the given array index using recursion.
int countActiveBookings(int index);

// Return the total number of active bookings.
int getTotalActiveBookings();

// End the header guard started at the top of this file.
#endif