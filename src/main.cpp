// Code by Team Lead - Ahmad!

#include <iostream>
#include "booking.h"

using namespace std;

int main()
{
    // Initialize all 56 bus seats.
    initializeBusSeats();

    // Display the initial seat map.
    displayBusSeatMap();

    // Book one seat.
    bookSeat();

    // Display the map again to see the changed seat.
    displayBusSeatMap();

    return 0;
}