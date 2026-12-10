#include "file_io.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>
#include <array>
#include <vector>
#include <iomanip>

using namespace std;

extern Seat busSeats[BUS_ROWS][BUS_COLUMNS];

namespace {
string trim(const string &value) {
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

vector<string> split(const string &line, char delimiter) {
    vector<string> fields;
    string field;
    stringstream stream(line);
    while (getline(stream, field, delimiter)) fields.push_back(trim(field));
    if (!line.empty() && line.back() == delimiter) fields.push_back("");
    return fields;
}

DomainType parseDomain(const string &value) {
    string domain = trim(value);
    if (domain == "BUS") return DomainType::BUS;
    if (domain == "TRAIN") return DomainType::TRAIN;
    if (domain == "AIRLINE") return DomainType::AIRLINE;
    throw invalid_argument("Invalid domain type: " + value);
}

SeatTier parseTier(const string &value) {
    if (value == "Economy") return SeatTier::Economy;
    if (value == "Standard") return SeatTier::Standard;
    if (value == "Executive") return SeatTier::Executive;
    if (value == "ACBusiness") return SeatTier::ACBusiness;
    if (value == "Berth") return SeatTier::Berth;
    if (value == "Sleeper") return SeatTier::Sleeper;
    if (value == "EconomyPlus") return SeatTier::EconomyPlus;
    if (value == "Business") return SeatTier::Business;
    if (value == "FirstClass") return SeatTier::FirstClass;
    throw invalid_argument("Invalid seat tier: " + value);
}

void initializeScheduleSeats(Schedule &schedule) {
    for (int row = 0; row < MAX_SCHEDULES; ++row)
        for (int col = 0; col < MAX_BOOKINGS; ++col)
            schedule.seatStates[row][col] = SeatState::Available;
}

void setCompactSchedule(const vector<string> &fields, Schedule &schedule) {
    if (fields.size() < 6) throw invalid_argument("Invalid compact schedule row");
    schedule.domain = parseDomain(fields[0]);
    schedule.scheduleID = trim(fields[1]);

    size_t dash = fields[2].find('-');
    if (dash == string::npos || dash == 0 || dash + 1 >= fields[2].size())
        throw invalid_argument("Invalid route: " + fields[2]);

    if (schedule.domain == DomainType::AIRLINE)
    {
        const size_t lastDash = fields[2].rfind('-');
        const size_t previousDash =
            lastDash == string::npos || lastDash == 0
                ? string::npos
                : fields[2].rfind('-', lastDash - 1);
        if (previousDash != string::npos)
        {
            schedule.departureLocation =
                trim(fields[2].substr(previousDash + 1,
                                      lastDash - previousDash - 1));
            schedule.arrivalLocation = trim(fields[2].substr(lastDash + 1));
        }
        else
        {
            schedule.departureLocation = trim(fields[2].substr(0, dash));
            schedule.arrivalLocation = trim(fields[2].substr(dash + 1));
        }
    }
    else
    {
        schedule.departureLocation = trim(fields[2].substr(0, dash));
        schedule.arrivalLocation = trim(fields[2].substr(dash + 1));
    }

    int rows = stoi(fields[3]);
    int cols = stoi(fields[4]);
    const int expectedColumns =
        schedule.domain == DomainType::AIRLINE ? 6 : BUS_COLUMNS;
    if (rows <= 0 || rows > 26 || cols != expectedColumns)
        throw invalid_argument("Invalid schedule seat dimensions");
    schedule.totalSeats = rows * cols;
    schedule.departureTime.clear();
    schedule.arrivalTime.clear();
}

void setCsvSchedule(const vector<string> &fields, Schedule &schedule) {
    if (fields.size() < 7) throw invalid_argument("Expected 7 schedule fields");
    schedule.scheduleID = fields[0];
    schedule.domain = parseDomain(fields[1]);
    schedule.departureLocation = fields[2];
    schedule.arrivalLocation = fields[3];
    schedule.departureTime = fields[4];
    schedule.arrivalTime = fields[5];
    schedule.totalSeats = stoi(fields[6]);
    const int columns =
        schedule.domain == DomainType::AIRLINE ? 6 : BUS_COLUMNS;
    if (schedule.totalSeats <= 0 || schedule.totalSeats > 26 * columns)
        throw invalid_argument("Invalid schedule seat capacity");
}

Booking parseTableBooking(const string &line) {
    vector<string> fields;
    string body = line;
    if (!body.empty() && body.front() == '|') body.erase(body.begin());
    if (!body.empty() && body.back() == '|') body.pop_back();
    fields = split(body, '|');
    if (fields.size() != 10) throw invalid_argument("Expected 10 booking columns");
    if (fields[0] == "Booking ID") throw invalid_argument("Header row");

    Booking booking{};
    booking.bookingID = fields[0];
    booking.scheduleID = fields[1];
    booking.passengerName = fields[2];
    booking.passengerContact = fields[3];
    booking.cnicNumber = fields[4];
    if (fields[5].size() != 2 ||
        fields[5][0] < 'A' || fields[5][0] > 'Z' ||
        fields[5][1] < '1' || fields[5][1] > '6')
        throw invalid_argument("Invalid seat code: " + fields[5]);
    booking.position.row = fields[5][0] - 'A';
    booking.position.col = fields[5][1] - '1';
    booking.tier = parseTier(fields[6]);
    booking.bookingTime = fields[7];
    booking.amountPaid = stod(fields[8]);
    booking.active = fields[9] == "Active";
    return booking;
}

Booking parseCsvBooking(const vector<string> &fields) {
    Booking booking{};
    if (fields.size() == 11) {
        booking.bookingID = fields[0];
        booking.scheduleID = fields[1];
        booking.passengerName = fields[2];
        booking.passengerContact = fields[3];
        booking.cnicNumber = fields[4];
        booking.position.row = stoi(fields[5]);
        booking.position.col = stoi(fields[6]);
        booking.tier = parseTier(fields[7]);
        booking.bookingTime = fields[8];
        booking.amountPaid = stod(fields[9]);
        booking.active = fields[10] == "1";
        return booking;
    }
    throw invalid_argument("Unsupported booking CSV format");
}

void markBookingSeat(const Booking &booking, Schedule schedules[], int scheduleCount) {
    if (!booking.active) return;
    int scheduleIndex = findScheduleIndex(schedules, scheduleCount, booking.scheduleID);
    if (scheduleIndex != -1)
    {
        const Schedule &schedule = schedules[scheduleIndex];
        const int columns = schedule.domain == DomainType::AIRLINE ? 6 : BUS_COLUMNS;
        const int rows = schedule.totalSeats > 0
                             ? (schedule.totalSeats + columns - 1) / columns
                             : 0;

        if (booking.position.row < 0 || booking.position.row >= rows ||
            booking.position.col < 0 || booking.position.col >= columns ||
            booking.position.row >= MAX_SCHEDULES ||
            booking.position.col >= MAX_BOOKINGS)
            throw invalid_argument("Seat position is outside the schedule");

        const int seatIndex = booking.position.row * columns + booking.position.col;
        if (seatIndex >= schedule.totalSeats)
            throw invalid_argument("Seat position is outside the schedule");

        schedules[scheduleIndex].seatStates[booking.position.row][booking.position.col] = SeatState::Booked;
    }

    if (scheduleIndex != -1 &&
        schedules[scheduleIndex].domain == DomainType::BUS &&
        booking.position.row >= 0 && booking.position.row < BUS_ROWS &&
        booking.position.col >= 0 && booking.position.col < BUS_COLUMNS) {
        busSeats[booking.position.row][booking.position.col].state = SeatState::Booked;
        busSeats[booking.position.row][booking.position.col].tier = booking.tier;
        busSeats[booking.position.row][booking.position.col].bookingID = booking.bookingID;
    }
}
}

int findScheduleIndex(const Schedule schedules[], int scheduleCount, const string &scheduleID) {
    for (int i = 0; i < scheduleCount; ++i)
        if (schedules[i].scheduleID == scheduleID) return i;
    return -1;
}

Seat **allocateSeatGrid(int rows, int cols) {
    if (rows <= 0 || cols <= 0) throw invalid_argument("Rows and columns must be positive integers.");
    Seat **grid = new Seat*[rows]();
    try {
        for (int row = 0; row < rows; ++row) {
            grid[row] = new Seat[cols];
            for (int col = 0; col < cols; ++col) {
                grid[row][col].seatCode = string(1, static_cast<char>('A' + row)) + to_string(col + 1);
                grid[row][col].state = SeatState::Available;
                grid[row][col].tier = SeatTier::Standard;
                grid[row][col].bookingID.clear();
            }
        }
    } catch (...) {
        for (int row = 0; row < rows; ++row) delete[] grid[row];
        delete[] grid;
        throw;
    }
    return grid;
}

int freeSeatGrid(Seat **&grid, int rows) {
    if (grid == nullptr) return -1;
    if (rows < 0) throw invalid_argument("Row count cannot be negative.");
    for (int row = 0; row < rows; ++row) delete[] grid[row];
    delete[] grid;
    grid = nullptr;
    return 0;
}

void loadSchedules(const string &filePath, Schedule schedules[], int &scheduleCount) {
    ifstream file(filePath);
    if (!file.is_open()) {
        ofstream create(filePath);
        if (!create) throw runtime_error("Failed to create schedules file: " + filePath);
        create << "BUS001,BUS,Islamabad,Lahore,09:00,13:00,48\n";
        create.close();
        file.open(filePath);
    }

    scheduleCount = 0;
    string line;
    int lineNumber = 0;
    while (getline(file, line) && scheduleCount < MAX_SCHEDULES) {
        ++lineNumber;
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == '-' || line[0] == '>') continue;
        if (line.find_first_not_of("0123456789") == string::npos) continue;

        try {
            Schedule &schedule = schedules[scheduleCount];
            schedule = Schedule{};
            vector<string> fields = split(line, ',');
            if (fields.size() >= 7)
                setCsvSchedule(fields, schedule);
            else {
                fields = split(line, ' ');
                setCompactSchedule(fields, schedule);
            }
            if (schedule.totalSeats <= 0) throw invalid_argument("Schedule must have at least one seat");
            initializeScheduleSeats(schedule);
            ++scheduleCount;
        } catch (const exception &error) {
            throw runtime_error("Invalid schedule at line " + to_string(lineNumber) + ": " + error.what());
        }
    }

    if (scheduleCount == 0) {
        Schedule &schedule = schedules[0];
        schedule = Schedule{};
        schedule.scheduleID = "BUS001";
        schedule.domain = DomainType::BUS;
        schedule.departureLocation = "Islamabad";
        schedule.arrivalLocation = "Lahore";
        schedule.departureTime = "09:00";
        schedule.arrivalTime = "13:00";
        schedule.totalSeats = BUS_TOTAL_SEATS;
        initializeScheduleSeats(schedule);
        scheduleCount = 1;
    }
}

void loadBookings(const string &filePath, Booking bookings[], int &bookingCount,
                  Schedule schedules[], int scheduleCount) {
    bookingCount = 0;
    ifstream file(filePath);
    if (!file) return;

    string line;
    int lineNumber = 0;
    while (getline(file, line) && bookingCount < MAX_BOOKINGS) {
        ++lineNumber;
        line = trim(line);
        if (line.empty() || line[0] == '+' || line[0] == '-') continue;
        if (line.find("| Booking ID") != string::npos) continue;
        try {
            Booking booking{};
            if (line.find('|') != string::npos)
                booking = parseTableBooking(line);
            else {
                vector<string> fields = split(line, ',');
                if (!fields.empty() && (fields[0] == "BookingID" || fields[0] == "Booking ID")) continue;
                booking = parseCsvBooking(fields);
            }
            markBookingSeat(booking, schedules, scheduleCount);
            bookings[bookingCount++] = booking;
        } catch (const exception &error) {
            cerr << "Warning: skipping invalid booking at line " << lineNumber
                 << ": " << error.what() << '\n';
        }
    }
}

void saveBookings(const string &filePath, const Booking bookings[], int bookingCount) {
    ofstream out(filePath, ios::trunc);
    if (!out) throw runtime_error("Failed to open bookings file for writing: " + filePath);

    const array<string, 10> headers = {
        "Booking ID", "Schedule", "Passenger", "Contact", "CNIC",
        "Seat", "Tier", "Booking Time", "Amount Paid", "Status"};
    array<size_t, 10> widths{};
    vector<array<string, 10>> rows;

    for (size_t column = 0; column < headers.size(); ++column)
        widths[column] = headers[column].size();

    for (int i = 0; i < bookingCount; ++i) {
        string seat = "Invalid";
        if (bookings[i].position.row >= 0 && bookings[i].position.row < 26 &&
            bookings[i].position.col >= 0 && bookings[i].position.col < 6)
            seat = string(1, static_cast<char>('A' + bookings[i].position.row)) + to_string(bookings[i].position.col + 1);

        string tier = "Standard";
        switch (bookings[i].tier) {
            case SeatTier::Economy: tier = "Economy"; break;
            case SeatTier::Standard: tier = "Standard"; break;
            case SeatTier::Executive: tier = "Executive"; break;
            case SeatTier::ACBusiness: tier = "ACBusiness"; break;
            case SeatTier::Berth: tier = "Berth"; break;
            case SeatTier::Sleeper: tier = "Sleeper"; break;
            case SeatTier::EconomyPlus: tier = "EconomyPlus"; break;
            case SeatTier::Business: tier = "Business"; break;
            case SeatTier::FirstClass: tier = "FirstClass"; break;
        }
        ostringstream amount;
        amount << fixed << setprecision(2) << bookings[i].amountPaid;

        array<string, 10> values = {
            bookings[i].bookingID,
            bookings[i].scheduleID,
            bookings[i].passengerName,
            bookings[i].passengerContact,
            bookings[i].cnicNumber,
            seat,
            tier,
            bookings[i].bookingTime,
            amount.str(),
            bookings[i].active ? "Active" : "Cancelled"};

        for (size_t column = 0; column < values.size(); ++column)
            widths[column] = max(widths[column], values[column].size());
        rows.push_back(values);
    }

    auto writeBorder = [&]() {
        for (size_t width : widths)
            out << '+' << string(width + 2, '-');
        out << "+\n";
    };
    auto writeRow = [&](const array<string, 10> &values) {
        for (size_t column = 0; column < values.size(); ++column)
            out << "| " << left << setw(static_cast<int>(widths[column]))
                << values[column] << ' ';
        out << "|\n";
    };

    writeBorder();
    writeRow(headers);
    writeBorder();
    for (const auto &row : rows)
        writeRow(row);
    writeBorder();

    if (!out) throw runtime_error("Could not write bookings table: " + filePath);
}

void logEvent(const string &logPath, const string &tag, const string &message) {
    ofstream logFile(logPath, ios::app);
    if (!logFile) {
        cerr << "[WARN] Cannot append to log file: " << logPath << '\n';
        return;
    }
    logFile << '[' << tag << "] " << message << '\n';
}
