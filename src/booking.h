#ifndef BOOKING_H
#define BOOKING_H

#include "types.h"
#include <string>

using namespace std;

// Initializes all 56 bus seats as Available.
void initializeBusSeats();

// Displays the current temporary bus seat map.
void displayBusSeatMap();

// Checks whether the entered bus seat code has a valid format.
bool isValidSeatCode(string seatCode);

// Converts a seat code such as A3 into a row and column.
SeatPos getSeatPosition(string seatCode);

// Checks whether a seat position exists in the given layout.
bool isValidSeatPosition(SeatPos position, int rows, int columns);

// Booking operations
void bookSeat();
void cancelBooking();
void searchBooking();

// Fare and discount calculation
double calculateFare(SeatTier tier);
double calculateDiscount(double fare);

// Recursive counting
int countActiveBookings(int index);

// Returns the total number of active bookings.
int getTotalActiveBookings();

#endif