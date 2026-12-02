
// int main()
// {
//     // Create the initial 14 x 4 seat map.
//     initializeBusSeats();

//     // Load previous bookings from the CSV file.
//     loadBookings("data/bookings.csv");

//     // Display the seat map after loading.
//     displayBusSeatMap();

//     // Test a new booking.
//     bookSeat("B-101");

//     // Display the map again.
//     displayBusSeatMap();

//     return 0;
// }

// #include <iostream>
// #include "booking.h"

// using namespace std;

// int main()
// {
//     // Create the initial bus seat map
//     initializeBusSeats();

//     // Load existing bookings from the CSV file
//     loadBookings("data/bookings.csv");

//     // Display current seat map
//     displayBusSeatMap();

//     // Test cancellation
//     cancelBooking();

//     // Display seat map after cancellation
//     displayBusSeatMap();

//     return 0;
// }

#include <iostream>
#include "booking.h"

using namespace std;

int main()
{
    // Create the initial bus seat map
    initializeBusSeats();

    // Load existing bookings
    loadBookings("data/bookings.csv");

    // Search for a booking
    // searchBooking();
    // Book a new seat
    bookSeat("B-101");
    // bookSeat("B-102");

    return 0;
}