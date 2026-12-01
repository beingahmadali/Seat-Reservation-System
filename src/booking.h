#ifndef BOOKING_H  // ? If BOOKING_H is not defined, then define it to prevent multiple inclusions of this header file
#define BOOKING_H

#include "types.h"  // Import the types.h header file which contains the definitions of Booking, SeatTier, SeatPos, and other related types
#include <string>

using namespace std;


// ------------------------------------------------------------
// Global booking storage
// ------------------------------------------------------------

// Stores all bookings currently loaded from the CSV file
extern Booking bookings[MAX_BOOKINGS];

// Number of bookings currently stored in the array
extern int bookingCount;


// ------------------------------------------------------------
// Bus seat functions
// ------------------------------------------------------------

void initializeBusSeats();

void displayBusSeatMap();

bool isValidSeatCode(string seatCode);

SeatPos getSeatPosition(string seatCode);

bool isValidSeatPosition(SeatPos position, int rows, int columns);


// ------------------------------------------------------------
// Booking functions
// ------------------------------------------------------------

// Handles the complete process of booking a seat
void bookSeat(string scheduleID);


// Cancels an existing booking
void cancelBooking();


// Searches for a booking using its booking ID
void searchBooking();


// Saves all bookings to the CSV file
void saveBookings(const string &filePath, const Booking bookings[], int bookingCount);


// Loads all bookings from the CSV file
void loadBookings(const string &filePath);




// ------------------------------------------------------------
// Fare functions
// ------------------------------------------------------------

double calculateFare(SeatTier tier);

double calculateDiscount(double fare);


// ------------------------------------------------------------
// Booking helper functions
// ------------------------------------------------------------

string generateBookingID();

string getCurrentDateTime();

string seatTierToString(SeatTier tier);

SeatTier parseSeatTier(string tier);


// ------------------------------------------------------------
// Recursive booking functions
// ------------------------------------------------------------

int countActiveBookings(int index);

int getTotalActiveBookings();

#endif