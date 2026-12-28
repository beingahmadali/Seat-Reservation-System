// This file displays seats, tickets, schedules, and reservation reports.
// It also contains helper functions used to format that information.
// Include declarations for the display functions implemented here.
#include "display_stats.h"
// Include booking declarations so the seat grid can check active bookings.
#include "booking.h"
// Provide output formatting tools such as setw and setprecision.
#include <iomanip>
// Provide console output.
#include <iostream>
// Provide the standard string type.
#include <string>

// Let this file use standard library names without the std:: prefix.
using namespace std;
// Use the bus seat grid that is defined in main.cpp.
extern Seat busSeats[BUS_ROWS][BUS_COLUMNS];

// Return the default fare for a transport type.
static double getDomainBaseFare(DomainType domain)
{
    // Choose a base fare based on the transport type.
    switch (domain)
    {
    // Return the base fare for a bus.
    case DomainType::BUS:
        return 2500.0;
    // Return the base fare for a train.
    case DomainType::TRAIN:
        return 4800.0;
    // Return the base fare for an airline.
    case DomainType::AIRLINE:
        return 18500.0;
    // Use the bus fare if the value is not a known transport type.
    default:
        return 2500.0;
    }
}

// Set up every bus seat with its starting values.
void initializeBusSeats()
{
    // Visit every row in the bus seat grid.
    for (int row = 0; row < BUS_ROWS; ++row)
    {
        // Visit every column in the current row.
        for (int column = 0; column < BUS_COLUMNS; ++column)
        {
            // Create a seat code using a letter and a one-based column number.
            busSeats[row][column].seatCode =
                string(1, static_cast<char>('A' + row)) +
                to_string(column + 1);
            // Mark the seat as available when the program starts.
            busSeats[row][column].state = SeatState::Available;
            // Give the seat the default service tier.
            busSeats[row][column].tier = SeatTier::Standard;
            // Clear any booking ID from the seat.
            busSeats[row][column].bookingID = "";
        }
    }
}

// Print the bus seat grid with colors and state labels.
void displayBusSeatMap()
{
    // Set terminal color codes for available seats.
    const string GREEN = "\033[32m";
    // Set terminal color codes for booked seats.
    const string RED = "\033[31m";
    // Set terminal color codes for reserved seats.
    const string YELLOW = "\033[33m";
    // Set the terminal color back to its normal value.
    const string RESET = "\033[0m";

    // Print the title above the seat map.
    cout << "\n========== BUS SEAT MAP ==========\n\n";

    // Visit every row of the bus grid.
    for (int row = 0; row < BUS_ROWS; ++row)
    {
        // Visit every seat in the current row.
        for (int column = 0; column < BUS_COLUMNS; ++column)
        {
            // Refer to the current seat without copying it.
            Seat &seat = busSeats[row][column];

            // Choose the color that matches the seat state.
            if (seat.state == SeatState::Available)
                cout << GREEN;
            else if (seat.state == SeatState::Booked)
                cout << RED;
            else
                cout << YELLOW;

            // Print the seat code.
            cout << seat.seatCode;

            // Print a short label for the seat state.
            if (seat.state == SeatState::Available)
                cout << "[A]";
            else if (seat.state == SeatState::Booked)
                cout << "[B]";
            else
                cout << "[R]";

            // Reset the color and leave space before the next seat.
            cout << RESET << " ";

            // Add an aisle gap between the two pairs of bus seats.
            if (column == 1)
                cout << "    ";
        }
        // Start the next row on a new line.
        cout << '\n';
    }

    // Print the color and state legend below the seat map.
    cout << '\n'
         << GREEN << "[A] Available" << RESET
         << "   " << RED << "[B] Booked" << RESET
         << "   " << YELLOW << "[R] Reserved" << RESET << '\n';
}

// Calculate the seat-grid dimensions for a transport type.
static void getDomainLayout(DomainType domain, int totalSeats, int &rows, int &cols)
{
    // Airlines use six seats in each row.
    if (domain == DomainType::AIRLINE)
    {
        // Set the airline column count for a 3 + 3 layout.
        cols = 6; // 3 + 3 seating
        // Round up so the last row can contain any remaining seats.
        rows = (totalSeats > 0) ? ((totalSeats + cols - 1) / cols) : 15;
    }
    else
    {
        // Buses and trains use the four-column 2 + 2 layout.
        cols = BUS_COLUMNS; // 4 columns (2 + 2 seating)
        // Round up so the last row can contain any remaining seats.
        rows = (totalSeats > 0) ? ((totalSeats + cols - 1) / cols) : BUS_ROWS;
    }

    // Keep row letters within the supported A-Z range.
    if (rows > 26)
        rows = 26;
}

// Check whether a row and column fit within the supplied grid limits.
bool isWithinBounds(int row, int col, int maxRows, int maxCols)
{
    // Return true only when both coordinates are inside the grid.
    return row >= 0 && row < maxRows && col >= 0 && col < maxCols;
}

// Convert a zero-based row and column into a code such as A1.
string formatSeatCode(int row, int col)
{
    // Reject invalid rows and negative columns.
    if (row < 0 || row >= 26 || col < 0)
        return "INVALID";

    // Convert the zero-based row number into a letter from A to Z.
    char rowLetter = static_cast<char>('A' + row);
    // Combine the row letter and one-based column number.
    return string(1, rowLetter) + to_string(col + 1);
}

// Convert a transport type into a readable name.
string domainToString(DomainType domain)
{
    // Return the label for buses.
    if (domain == DomainType::BUS)
        return "BUS";
    // Return the label for trains.
    else if (domain == DomainType::TRAIN)
        return "TRAIN";
    // Return the label for airlines.
    else if (domain == DomainType::AIRLINE)
        return "AIRLINE";

    // Return a fallback label for an unknown enum value.
    return "Unknown";
}

// Display all seats for one schedule and show their current states.
void displayScheduleSeatGrid(const Schedule &schedule)
{
    // Set terminal color codes for available seats.
    const string GREEN = "\033[32m";
    // Set terminal color codes for booked seats.
    const string RED = "\033[31m";
    // Set terminal color codes for reserved seats.
    const string WHITE = "\033[37m";
    // Set the terminal color back to its normal value.
    const string RESET = "\033[0m";

    // Join the departure and arrival locations for the heading.
    string routeTitle = schedule.departureLocation + " _ " + schedule.arrivalLocation;
    // Get the default fare for this schedule's transport type.
    double baseFare = getDomainBaseFare(schedule.domain);
    // Print the schedule ID, route, and base fare.
    // Print the schedule ID, route, and base fare using endl.
    cout << endl
         << "================================================================" << endl;
    cout << " Seat Grid for " << schedule.scheduleID
         << " (" << routeTitle << ")" << endl
         << endl;
    cout << " Base Fare   : Rs. " << fixed << setprecision(0) << baseFare << endl;

    // Show bus service tiers on separate lines using endl.
    if (schedule.domain == DomainType::BUS)
    {
        cout << " Standard    : Rs. " << baseFare << endl;
        cout << " Executive   : Rs. " << (baseFare * 1.30) << endl;
    }
    // Show train service tiers on separate lines using endl.
    else if (schedule.domain == DomainType::TRAIN)
    {
        cout << " Economy     : Rs. " << baseFare << endl;
        cout << " AC-Business : Rs. " << (baseFare * 1.30) << endl;
    }
    // Show airline service tiers on separate lines using endl.
    else if (schedule.domain == DomainType::AIRLINE)
    {
        cout << " Economy     : Rs. " << baseFare << endl;
        cout << " EconomyPlus : Rs. " << (baseFare * 1.30) << endl;
        cout << " Business    : Rs. " << (baseFare * 2.00) << endl;
    }
    // Close the heading area.
    cout << "====================================================================" << endl;
    // Prepare variables that will hold the grid dimensions.
    int rows = 0;
    int cols = 0;
    // Calculate the number of rows and columns for this transport type.
    getDomainLayout(schedule.domain, schedule.totalSeats, rows, cols);

    // Print a heading above each seat column.
    cout << "        ";
    // Print the number of every column in the grid.
    for (int col = 0; col < cols; ++col)
    {
        cout << "Col" << setw(2) << left << (col + 1) << "  ";
        if ((schedule.domain == DomainType::AIRLINE && col == 2) ||
            (schedule.domain != DomainType::AIRLINE && col == 1))
        {
            // Add an aisle gap after the middle seat columns.
            cout << "   ";
        }
    }
    // Move from the column headings to the first row.
    cout << "\n";

    // Visit every row in the seat grid.
    for (int row = 0; row < rows; ++row)
    {
        // Convert the row number into its display letter.
        char rowChar = static_cast<char>('A' + row);
        // Print the current row label.
        cout << " Row " << rowChar << "  ";
        // Visit every column in the current row.
        for (int col = 0; col < cols; ++col)
        {
            // Convert the row and column into a zero-based seat index.
            int seatIndex = row * cols + col;
            // Leave a blank cell when this position exceeds the schedule capacity.
            if (seatIndex >= schedule.totalSeats)
            {
                cout << "[  ]  ";
                // Keep the aisle gap aligned on an incomplete row.
                if ((schedule.domain == DomainType::AIRLINE && col == 2) ||
                    (schedule.domain != DomainType::AIRLINE && col == 1))
                    cout << "   ";
                // Skip the remaining seat-state checks for this empty cell.
                continue;
            }

            // Start by treating this seat as neither booked nor reserved.
            bool isBooked = false;
            bool isReserved = false;

            // Read the stored seat state when the array index is in range.
            if (seatIndex < MAX_BOOKINGS)
            {
                // Mark the cell as booked when its stored state says so.
                if (schedule.seatStates[row][col] == SeatState::Booked)

                {
                    // Remember that the seat should be shown as booked.
                    isBooked = true;
                }
                // Mark the cell as reserved when its stored state says so.
                else if (schedule.seatStates[row][col] == SeatState::Reserved)

                {
                    // Remember that the seat should be shown as reserved.
                    isReserved = true;
                }
            }

            // Check active booking records in case they show this seat as booked.
            for (int i = 0; i < bookingCount; ++i)
            {
                // Match the schedule and seat position of an active booking.
                if (bookings[i].active && bookings[i].scheduleID == schedule.scheduleID &&
                    bookings[i].position.row == row && bookings[i].position.col == col)
                {
                    // Show this seat as booked and stop checking other bookings.
                    isBooked = true;
                    break;
                }
            }
            // Display booked seats in red.
            if (isBooked)
            {
                cout << RED << "[XX]" << RESET << "   ";
            }
            // Display reserved seats in white.
            else if (isReserved)
            {
                cout << WHITE << "[RR]" << RESET << "   ";
            }
            else
            {
                // Create and display the code for an available seat in green.
                string code = formatSeatCode(row, col);
                cout << GREEN << "[" << setw(2) << left << code << "]" << RESET << "   ";
            }
            // Add a visible aisle gap after the middle seat columns.
            if ((schedule.domain == DomainType::AIRLINE && col == 2) ||
                (schedule.domain != DomainType::AIRLINE && col == 1))
            {
                cout << "   ";
            }
        }
        // Start the next seat row on a new line.
        cout << "\n";
    }
    // Explain the symbols and colors used in the seat grid.
    cout << "\nLegend: "
         << GREEN << "[A1] Available" << RESET << " | "
         << RED << "[XX] Booked" << RESET << " | "
         << WHITE << "[RR] Reserved" << RESET << '\n';
}

// Print a ticket containing the main details of a booking.
void printTicket(const Booking &booking)
{
    // Convert the stored seat position into a readable seat code.
    string seatCode = formatSeatCode(booking.position.row, booking.position.col);
    // Print the ticket's top border and title.
    cout << "\n+--------------------------------------------------+\n";
    cout << "|          OFFICIAL RESERVATION TICKET             |\n";
    cout << "+--------------------------------------------------+\n";
    // Print the booking ID.
    cout << "| Booking ID   : " << left << setw(34) << booking.bookingID << "|\n";
    // Print the schedule ID.
    cout << "| Schedule ID  : " << left << setw(34) << booking.scheduleID << "|\n";
    // Print the passenger's name.
    cout << "| Passenger    : " << left << setw(34) << booking.passengerName << "|\n";
    // Print the passenger's CNIC.
    cout << "| CNIC         : " << left << setw(34) << booking.cnicNumber << "|\n";
    // Print the passenger's contact number.
    cout << "| Contact      : " << left << setw(34) << booking.passengerContact << "|\n";
    // Print the readable seat code.
    cout << "| Seat Number  : " << left << setw(34) << seatCode << "|\n";
    // Convert and print the selected service tier.
    cout << "| Travel Class : " << left << setw(34) << seatTierToString(booking.tier) << "|\n";
    // Print when the booking was made.
    cout << "| Booking Time : " << left << setw(34) << booking.bookingTime << "|\n";
    // Print the fare with two digits after the decimal point.
    cout << "| Amount Paid  : Rs. " << left << setw(30) << fixed << setprecision(2) << booking.amountPaid << "|\n";
    // Print the booking's current status.
    cout << "| Status       : " << left << setw(34) << (booking.active ? "CONFIRMED" : "CANCELLED") << "|\n";
    cout << "Booking Found: " << (booking.active ? "Yes" : "No") << "\n";
    // Print the ticket's bottom border.
    cout << "+--------------------------------------------------+\n";
}

// Display schedules in a readable table.
void displaySchedulesList(const Schedule schedules[], int scheduleCount)
{
    // Stop if there are no schedules to display.
    if (scheduleCount <= 0)
    {
        cout << "\nNo schedules available to display.\n";
        // Return because there are no rows to print.
        return;
    }

    // Print the table heading and its column names.
    cout << "\n+------------+-----------+-----------------------+---------------+-------------+---------------+\n";
    cout << "| ScheduleID | Domain    | Route                 | Timing        | Available   | Base Fare     |\n";
    cout << "+------------+-----------+-----------------------+---------------+-------------+---------------+\n";

    // Print each schedule as one table row.
    for (int i = 0; i < scheduleCount; ++i) 
    {
        // Refer to this schedule without copying it.
        const Schedule &sch = schedules[i];
        // Use the configured seat count, or the bus capacity if it is missing.
        int capacity = (sch.totalSeats > 0) ? sch.totalSeats : BUS_TOTAL_SEATS;
        // Start this schedule's active booking count at zero.
        int bookedCount = 0;

        // Count active bookings that belong to this schedule.
        for (int b = 0; b < bookingCount; ++b)
        {
            // Add one when the booking is active and matches this schedule.
            if (bookings[b].active && bookings[b].scheduleID == sch.scheduleID)
                ++bookedCount;
        }

        // Calculate remaining seats and avoid displaying a negative number.
        int availableSeats = (capacity > bookedCount) ? (capacity - bookedCount) : 0;
        // Format the route as departure-arrival.
        string route = sch.departureLocation + "-" + sch.arrivalLocation;
        // Format the times as departure-arrival.
        string timing = sch.departureTime + "-" + sch.arrivalTime;
        // Format availability as available seats over total capacity.
        string availStr = to_string(availableSeats) + "/" + to_string(capacity);
        // Get the default fare for this transport type.
        double baseFare = getDomainBaseFare(sch.domain);

        // Print the schedule fields with spacing to align the table columns.
        cout << "| " << left << setw(10) << sch.scheduleID
             << " | " << left << setw(9) << domainToString(sch.domain)
             << " | " << left << setw(21) << route
             << " | " << left << setw(13) << timing
             << " | " << left << setw(11) << availStr
             << " | Rs. " << right << setw(9) << fixed << setprecision(0) << baseFare
             << " |\n";
    }

    // Print the bottom border of the schedule table.
    cout << "+------------+-----------+-----------------------+---------------+-------------+---------------+\n";
}

// Calculate and print occupancy and revenue grouped by transport type.
void displayOccupancyAndRevenueReport(const Schedule schedules[], int scheduleCount,
                                      const Booking bookingsList[], int totalBookings)
{
    // Map array positions 0, 1, and 2 to bus, train, and airline.
    const string domainNames[3] = {"Bus", "Train", "Airline"};
    // Store total seat capacity for each transport type.
    int domainTotalSeats[3] = {0, 0, 0};
    // Store active booked seats for each transport type.
    int domainBookedSeats[3] = {0, 0, 0};
    // Store revenue from active bookings for each transport type.
    double domainRevenue[3] = {0.0, 0.0, 0.0};

    // Store active booking counts for each schedule.
    int scheduleBookedCount[MAX_SCHEDULES] = {0};
    // Store revenue totals for each schedule.
    double scheduleRevenue[MAX_SCHEDULES] = {0.0};

    // Add each schedule's capacity to its transport type total.
    for (int i = 0; i < scheduleCount && i < MAX_SCHEDULES; ++i)
    {
        // Use index zero for buses by default.
        int dIdx = 0;
        // Use index one for trains.
        if (schedules[i].domain == DomainType::TRAIN)
            dIdx = 1;
        // Use index two for airlines.
        else if (schedules[i].domain == DomainType::AIRLINE)
            dIdx = 2;

        // Use the schedule capacity, or the bus capacity if it is missing.
        int capacity = (schedules[i].totalSeats > 0) ? schedules[i].totalSeats : BUS_TOTAL_SEATS;
        // Add this schedule's seats to the matching transport type.
        domainTotalSeats[dIdx] += capacity;
    }

    // Start the total revenue across all transport types at zero.
    double grandTotalRevenue = 0.0;
    // Start the active booking count at zero.
    int totalActiveBookings = 0;

    // Add active bookings to the report totals.
    for (int b = 0; b < totalBookings; ++b)
    {
        // Ignore cancelled bookings in occupancy and revenue calculations.
        if (!bookingsList[b].active)
            continue;

        // Count this active booking and add its payment to total revenue.
        totalActiveBookings++;
        grandTotalRevenue += bookingsList[b].amountPaid;

        // Find the schedule that belongs to this booking.
        for (int s = 0; s < scheduleCount && s < MAX_SCHEDULES; ++s)
        {
            // Continue unless this schedule ID matches the booking's schedule ID.
            if (schedules[s].scheduleID == bookingsList[b].scheduleID)
            {
                // Add this booking to the schedule's count and revenue.
                scheduleBookedCount[s]++;
                scheduleRevenue[s] += bookingsList[b].amountPaid;

                // Use index zero for buses by default.
                int dIdx = 0;
                // Use index one for trains.
                if (schedules[s].domain == DomainType::TRAIN)
                    dIdx = 1;
                // Use index two for airlines.
                else if (schedules[s].domain == DomainType::AIRLINE)
                    dIdx = 2;

                // Add this booking to the transport type totals.
                domainBookedSeats[dIdx]++;
                domainRevenue[dIdx] += bookingsList[b].amountPaid;
                // Stop searching after the matching schedule is found.
                break;
            }
        }
    }

    // Start with no busiest schedule selected.
    int busiestIndex = -1;
    // Use -1 so that even a schedule with zero bookings can be selected.
    int maxBooked = -1;
    // Find the schedule with the largest active booking count.
    for (int i = 0; i < scheduleCount && i < MAX_SCHEDULES; ++i)
    {
        // Replace the current busiest schedule when this one has more bookings.
        if (scheduleBookedCount[i] > maxBooked)
        {
            maxBooked = scheduleBookedCount[i];
            busiestIndex = i;
        }
    }

    // Print the report title and table column names.
    cout << "\n====================================================================\n";
    cout << "              OCCUPANCY & REVENUE ANALYTICS REPORT                  \n";
    cout << "====================================================================\n";
    cout << left << setw(12) << "Domain"
         << setw(15) << "Total Seats"
         << setw(15) << "Booked Seats"
         << setw(15) << "Occupancy %"
         << "Revenue (PKR)\n";
    cout << "--------------------------------------------------------------------\n";

    // Print one statistics row for each transport type.
    for (int d = 0; d < 3; ++d)
    {
        // Calculate the booked-seat percentage, or zero if there are no seats.
        double occupancyPct = (domainTotalSeats[d] > 0)
                                  ? (static_cast<double>(domainBookedSeats[d]) * 100.0 / domainTotalSeats[d])
                                  : 0.0;

        // Print the totals and revenue for this transport type.
        cout << left << setw(12) << domainNames[d]
             << setw(15) << domainTotalSeats[d]
             << setw(15) << domainBookedSeats[d]
             << setw(14) << fixed << setprecision(1) << occupancyPct << "%"
             << "  Rs. " << fixed << setprecision(2) << domainRevenue[d] << "\n";
    }

    // Print the total number of active bookings and their revenue.
    cout << "--------------------------------------------------------------------\n";
    cout << "Total Active Bookings : " << totalActiveBookings << "\n";
    cout << "Grand Total Revenue   : Rs. " << fixed << setprecision(2) << grandTotalRevenue << "\n";

    // Print busiest-schedule details only when a schedule was found.
    if (busiestIndex != -1)
    {
        // Build a readable route for the busiest schedule.
        string busiestRoute = schedules[busiestIndex].departureLocation + "-" +
                              schedules[busiestIndex].arrivalLocation;
        // Print its ID, route, booking count, and revenue.
        cout << "Busiest Schedule      : " << schedules[busiestIndex].scheduleID
             << " (" << busiestRoute << ") - "
             << scheduleBookedCount[busiestIndex] << " seats booked (Rs. "
             << fixed << setprecision(2) << scheduleRevenue[busiestIndex] << ")\n";
    }
    // Print the bottom border of the report.
    cout << "====================================================================\n";
}

// Calculate and print booking totals grouped by service tier.
void displaySummaryReport(const Booking bookingsList[], int totalBookings)
{
    // Count active booking records.
    int activeCount = 0;
    // Count cancelled booking records.
    int cancelledCount = 0;
    // Add the fare from active bookings.
    double totalRevenue = 0.0;

    // Store active booking counts: economy, standard, executive, and other.
    int tierCounts[4] = {0, 0, 0, 0};

    // Check every booking record.
    for (int i = 0; i < totalBookings; ++i)
    {
        // Count active bookings and include their fare in the revenue.
        if (bookingsList[i].active)
        {
            activeCount++;
            totalRevenue += bookingsList[i].amountPaid;

            // Count economy bookings in the first array slot.
            if (bookingsList[i].tier == SeatTier::Economy)
                tierCounts[0]++;
            // Count standard bookings in the second array slot.
            else if (bookingsList[i].tier == SeatTier::Standard)
                tierCounts[1]++;
            // Count executive bookings in the third array slot.
            else if (bookingsList[i].tier == SeatTier::Executive)
                tierCounts[2]++;
            else
                // Count all other service tiers in the final array slot.
                tierCounts[3]++;
        }
        else
        {
            // Count this record as cancelled.
            cancelledCount++;
        }
    }

    // Print the summary title and overall counts.
    cout << "\n================ BOOKING SUMMARY REPORT ================\n";
    cout << "Total Records Processed : " << totalBookings << "\n";
    cout << "Active Bookings         : " << activeCount << "\n";
    cout << "Cancelled Bookings      : " << cancelledCount << "\n";
    cout << "--------------------------------------------------------\n";
    // Print the active booking counts for each tier group.
    cout << "Class Breakdown (Active):\n";
    cout << "  - Economy             : " << tierCounts[0] << "\n";
    cout << "  - Standard            : " << tierCounts[1] << "\n";
    cout << "  - Executive           : " << tierCounts[2] << "\n";
    cout << "  - Other (Train/Air)   : " << tierCounts[3] << "\n";
    cout << "--------------------------------------------------------\n";
    // Print the revenue from active bookings.
    cout << "Total Revenue Collected : Rs. " << fixed << setprecision(2) << totalRevenue << "\n";
    // Print the bottom line of the report.
    cout << "========================================================\n";
}