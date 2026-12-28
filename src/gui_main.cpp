#include "file_io.h"

#include <SFML/Graphics.hpp>
#include <SFML/Window/Clipboard.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cctype>
#include <ctime>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

Schedule schedules[MAX_SCHEDULES]{};
Booking bookings[MAX_BOOKINGS]{};
Seat busSeats[BUS_ROWS][BUS_COLUMNS]{};
int scheduleCount = 0;
int bookingCount = 0;

namespace
{
    constexpr unsigned int WindowWidth = 1200;
    constexpr unsigned int WindowHeight = 720;
    constexpr float ScheduleX = 24.f;
    constexpr float ScheduleY = 156.f;
    constexpr float ScheduleWidth = 248.f;
    constexpr float SeatPanelX = 292.f;
    constexpr float SeatPanelY = 136.f;
    constexpr float SeatPanelWidth = 540.f;
    constexpr float SeatPanelHeight = 556.f;
    constexpr float RightPanelX = 850.f;
    constexpr float RightPanelWidth = 326.f;
    constexpr float SearchX = 24.f;
    constexpr float SearchY = 136.f;
    constexpr float SearchWidth = 808.f;
    constexpr float SearchHeight = 556.f;

    const sf::Color Background(15, 23, 42);
    const sf::Color Panel(30, 41, 59);
    const sf::Color PanelLight(51, 65, 85);
    const sf::Color Border(71, 85, 105);
    const sf::Color TextColor(248, 250, 252);
    const sf::Color Muted(203, 213, 225);
    const sf::Color Accent(59, 130, 246);
    const sf::Color AvailableColor(22, 163, 74);
    const sf::Color BookedColor(220, 38, 38);
    const sf::Color SelectedColor(245, 158, 11);

    enum class Page
    {
        Bus,
        Train,
        Airline,
        Search,
        Reports,
        Admin
    };

    enum class AdminDestructiveAction
    {
        None,
        ClearLog,
        ResetBookings
    };

    struct SeatGridLayout
    {
        int rows = 0;
        int columns = 0;
        float gap = 0.f;
        float cellWidth = 0.f;
        float cellHeight = 0.f;
        float startX = 0.f;
        float startY = 0.f;
    };

    struct ReportRow
    {
        std::string schedule;
        std::string occupancy;
        std::string revenue;
    };

    Page activePage = Page::Bus;
    DomainType activeDomain = DomainType::BUS;
    int selectedSchedule = -1;
    SeatPos selectedSeat{-1, -1};
    std::string selectedSeatLabel = "--";
    std::string selectedScheduleTitle;
    int focusedField = -1;
    bool selectAllText = false;
    bool cursorVisible = true;
    std::array<std::string, 10> inputValues{};
    std::unordered_map<std::string, double> scheduleFares;
    std::vector<sf::RectangleShape> seatShapes;
    std::vector<std::string> seatLabels;
    std::vector<std::string> scheduleRouteLabels;
    SeatGridLayout seatGridLayout;
    std::vector<int> searchResults;
    std::vector<std::array<std::string, 2>> searchDisplayRows;
    std::vector<ReportRow> reportRows;
    std::string selectedOccupancyText = "Occupancy  0 / 0";
    std::string selectedRevenueText = "Revenue    Rs. 0";
    std::string reportTotalsText = "0 / 0 seats occupied     |     Rs. 0 revenue";
    std::deque<std::string> recentLogLines;
    std::vector<std::string> adminLogLines;
    std::vector<std::string> adminLogPreviews;
    std::string adminLogCountLabel = "0 lines - scroll to browse";
    int adminLogScroll = 0;
    int selectedAdminSchedule = -1;
    AdminDestructiveAction armedAdminAction = AdminDestructiveAction::None;
    std::chrono::steady_clock::time_point adminConfirmDeadline{};
    sf::Vector2f pointerWorld{-1.f, -1.f};
    bool pointerKnown = false;
    std::string statusMessage = "Choose a schedule and seat to get started.";
    sf::Color statusColor = Muted;

    sf::Vector2f mapMousePosition(const sf::RenderWindow &window,
                                  sf::Vector2i pixelPosition,
                                  const sf::View &activeView)
    {
        return window.mapPixelToCoords(pixelPosition, activeView);
    }

    int columnsFor(const Schedule &schedule)
    {
        return schedule.domain == DomainType::AIRLINE ? 6 : BUS_COLUMNS;
    }

    int rowsFor(const Schedule &schedule)
    {
        const int columns = columnsFor(schedule);
        return (schedule.totalSeats + columns - 1) / columns;
    }

    std::string seatCode(SeatPos position)
    {
        return std::string(1, static_cast<char>('A' + position.row)) +
               std::to_string(position.col + 1);
    }

    bool inside(float x, float y, float left, float top, float width, float height)
    {
        return x >= left && x <= left + width && y >= top && y <= top + height;
    }

    bool hovered(float x, float y, float width, float height)
    {
        return pointerKnown &&
               inside(pointerWorld.x, pointerWorld.y, x, y, width, height);
    }

    DomainType domainForPage(Page page)
    {
        switch (page)
        {
        case Page::Train:
            return DomainType::TRAIN;
        case Page::Airline:
            return DomainType::AIRLINE;
        default:
            return DomainType::BUS;
        }
    }

    void rebuildSeatShapes()
    {
        seatShapes.clear();
        seatLabels.clear();
        seatGridLayout = {};
        if (selectedSchedule < 0 || selectedSchedule >= scheduleCount)
            return;

        const Schedule &schedule = schedules[selectedSchedule];
        seatGridLayout.rows = rowsFor(schedule);
        seatGridLayout.columns = columnsFor(schedule);
        seatGridLayout.gap = 9.f;
        const float availableWidth = SeatPanelWidth - 42.f;
        const float availableHeight = SeatPanelHeight - 150.f;
        seatGridLayout.cellWidth = std::min(
            72.f, (availableWidth - (seatGridLayout.columns - 1) *
                                        seatGridLayout.gap) /
                      seatGridLayout.columns);
        seatGridLayout.cellHeight = std::min(
            43.f, (availableHeight - (seatGridLayout.rows - 1) *
                                         seatGridLayout.gap) /
                      seatGridLayout.rows);
        const float gridWidth =
            seatGridLayout.columns * seatGridLayout.cellWidth +
            (seatGridLayout.columns - 1) * seatGridLayout.gap;
        seatGridLayout.startX = SeatPanelX + (SeatPanelWidth - gridWidth) / 2.f;
        seatGridLayout.startY = SeatPanelY + 88.f;

        seatShapes.reserve(static_cast<std::size_t>(schedule.totalSeats));
        seatLabels.reserve(static_cast<std::size_t>(schedule.totalSeats));
        for (int seatIndex = 0; seatIndex < schedule.totalSeats; ++seatIndex)
        {
            const int row = seatIndex / seatGridLayout.columns;
            const int column = seatIndex % seatGridLayout.columns;
            sf::RectangleShape shape(
                {seatGridLayout.cellWidth, seatGridLayout.cellHeight});
            shape.setPosition({seatGridLayout.startX +
                                   column * (seatGridLayout.cellWidth + seatGridLayout.gap),
                               seatGridLayout.startY +
                                   row * (seatGridLayout.cellHeight + seatGridLayout.gap)});
            shape.setOutlineThickness(1.f);
            seatShapes.push_back(shape);
            seatLabels.push_back(seatCode({row, column}));
        }
    }

    void loadRecentLog()
    {
        recentLogLines.clear();
        std::ifstream file("data/system.log");
        std::string line;
        while (std::getline(file, line))
        {
            if (line.size() > 49)
                line = line.substr(0, 46) + "...";
            recentLogLines.push_back(line);
            if (recentLogLines.size() > 8)
                recentLogLines.pop_front();
        }
    }

    void loadAdminLog()
    {
        adminLogLines.clear();
        adminLogPreviews.clear();
        std::ifstream file("data/system.log");
        std::string line;
        while (std::getline(file, line))
        {
            adminLogLines.push_back(line);
            constexpr std::size_t previewWidth = 56;
            if (line.empty())
                adminLogPreviews.emplace_back();
            for (std::size_t start = 0; start < line.size();
                 start += previewWidth)
                adminLogPreviews.push_back(line.substr(start, previewWidth));
        }
        adminLogCountLabel =
            std::to_string(adminLogLines.size()) + " records - scroll to browse";
        constexpr int visibleLines = 14;
        adminLogScroll = std::max(
            0, static_cast<int>(adminLogPreviews.size()) - visibleLines);
    }

    void setStatus(const std::string &message, sf::Color color)
    {
        statusMessage = message;
        statusColor = color;
    }

    void loadScheduleFares()
    {
        std::ifstream file("data/schedules.txt");
        std::string line;
        while (std::getline(file, line))
        {
            std::istringstream row(line);
            std::string domain;
            std::string id;
            std::string route;
            int rows = 0;
            int columns = 0;
            double fare = 0.0;
            if (row >> domain >> id >> route >> rows >> columns >> fare)
                scheduleFares[id] = fare;
        }
    }

    double fareFor(const Schedule &schedule)
    {
        const auto fare = scheduleFares.find(schedule.scheduleID);
        if (fare != scheduleFares.end())
            return fare->second;
        switch (schedule.domain)
        {
        case DomainType::BUS:
            return 2500.0;
        case DomainType::TRAIN:
            return 4800.0;
        case DomainType::AIRLINE:
            return 18500.0;
        }
        return 0.0;
    }

    SeatTier defaultTier(DomainType domain)
    {
        return domain == DomainType::BUS ? SeatTier::Standard : SeatTier::Economy;
    }

    void setSelectedSeat(SeatPos position)
    {
        selectedSeat = position;
        selectedSeatLabel = position.row >= 0 ? seatCode(position) : "--";
    }

    void refreshDisplayCache()
    {
        scheduleRouteLabels.clear();
        reportRows.clear();
        scheduleRouteLabels.reserve(static_cast<std::size_t>(scheduleCount));
        reportRows.reserve(static_cast<std::size_t>(scheduleCount));
        std::vector<int> occupied(static_cast<std::size_t>(scheduleCount), 0);
        std::vector<double> revenue(static_cast<std::size_t>(scheduleCount), 0.0);
        int totalCapacity = 0;
        int totalOccupied = 0;
        double totalRevenue = 0.0;

        for (int i = 0; i < scheduleCount; ++i)
        {
            const Schedule &schedule = schedules[i];
            scheduleRouteLabels.push_back(
                schedule.departureLocation + " -> " + schedule.arrivalLocation);
            totalCapacity += schedule.totalSeats;
        }
        for (int i = 0; i < bookingCount; ++i)
        {
            if (!bookings[i].active)
                continue;
            const int index = findScheduleIndex(
                schedules, scheduleCount, bookings[i].scheduleID);
            if (index >= 0)
            {
                ++occupied[static_cast<std::size_t>(index)];
                revenue[static_cast<std::size_t>(index)] += bookings[i].amountPaid;
                ++totalOccupied;
                totalRevenue += bookings[i].amountPaid;
            }
        }
        for (int i = 0; i < scheduleCount; ++i)
        {
            std::ostringstream amount;
            amount << std::fixed << std::setprecision(0)
                   << revenue[static_cast<std::size_t>(i)];
            reportRows.push_back({schedules[i].scheduleID,
                                  std::to_string(occupied[static_cast<std::size_t>(i)]) + "/" +
                                      std::to_string(schedules[i].totalSeats),
                                  amount.str()});
        }

        std::ostringstream totals;
        totals << totalOccupied << " / " << totalCapacity
               << " seats occupied     |     Rs. "
               << std::fixed << std::setprecision(0) << totalRevenue
               << " revenue";
        reportTotalsText = totals.str();

        if (selectedSchedule >= 0 && selectedSchedule < scheduleCount)
        {
            const Schedule &schedule = schedules[selectedSchedule];
            selectedScheduleTitle = schedule.scheduleID + "  |  " +
                                    schedule.departureLocation + " -> " +
                                    schedule.arrivalLocation;
            selectedOccupancyText =
                "Occupancy  " +
                std::to_string(occupied[static_cast<std::size_t>(selectedSchedule)]) +
                " / " + std::to_string(schedule.totalSeats);
            std::ostringstream selectedRevenue;
            selectedRevenue << "Revenue    Rs. " << std::fixed
                            << std::setprecision(0)
                            << revenue[static_cast<std::size_t>(selectedSchedule)];
            selectedRevenueText = selectedRevenue.str();
        }
        else
        {
            selectedScheduleTitle.clear();
            selectedOccupancyText = "Occupancy  0 / 0";
            selectedRevenueText = "Revenue    Rs. 0";
        }
    }

    void loadData()
    {
        scheduleFares.clear();
        selectedSchedule = -1;
        setSelectedSeat({-1, -1});
        loadSchedules("data/schedules.txt", schedules, scheduleCount);
        loadScheduleFares();
        loadBookings("data/bookings.csv", bookings, bookingCount,
                     schedules, scheduleCount);

        for (int i = 0; i < scheduleCount; ++i)
        {
            if (schedules[i].domain == activeDomain)
            {
                selectedSchedule = i;
                break;
            }
        }
        if (selectedSchedule < 0 && scheduleCount > 0)
        {
            selectedSchedule = 0;
            activeDomain = schedules[0].domain;
            if (activePage == Page::Bus || activePage == Page::Train ||
                activePage == Page::Airline)
                activePage = static_cast<Page>(static_cast<int>(activeDomain));
        }
        refreshDisplayCache();
        rebuildSeatShapes();
        loadRecentLog();
        loadAdminLog();
        searchResults.clear();
        searchDisplayRows.clear();
    }

    void setText(sf::RenderWindow &window, const sf::Font &font,
                 const std::string &value, unsigned int size,
                 float x, float y, sf::Color color = TextColor)
    {
        static sf::Text text(font);
        text.setString(value);
        text.setCharacterSize(size);
        text.setFillColor(color);
        text.setPosition({x, y});
        window.draw(text);
    }

    void drawPanel(sf::RenderWindow &window, float x, float y, float width,
                   float height, sf::Color fill = Panel)
    {
        static sf::RectangleShape shape;
        shape.setSize({width, height});
        shape.setPosition({x, y});
        shape.setFillColor(fill);
        shape.setOutlineColor(Border);
        shape.setOutlineThickness(1.f);
        window.draw(shape);
    }

    void drawButton(sf::RenderWindow &window, const sf::Font &font,
                    const std::string &label, float x, float y,
                    float width, float height, sf::Color fill,
                    sf::Color textColor = TextColor)
    {
        static sf::RectangleShape button;
        button.setSize({width, height});
        button.setPosition({x, y});
        button.setFillColor(hovered(x, y, width, height)
                                ? sf::Color(71, 85, 105)
                                : fill);
        button.setOutlineColor(Border);
        button.setOutlineThickness(1.f);
        window.draw(button);
        setText(window, font, label, 15, x + 14.f, y + 11.f, textColor);
    }

    void drawInput(sf::RenderWindow &window, const sf::Font &font,
                   const std::string &label, const std::string &value,
                   int index, float y)
    {
        setText(window, font, label, 13, RightPanelX + 18.f, y, Muted);
        static sf::RectangleShape field;
        field.setSize({RightPanelWidth - 36.f, 38.f});
        field.setPosition({RightPanelX + 18.f, y + 20.f});
        field.setFillColor(PanelLight);
        field.setOutlineColor(focusedField == index ? Accent : Border);
        field.setOutlineThickness(focusedField == index ? 2.f : 1.f);
        window.draw(field);

        const bool active = focusedField == index;
        const bool placeholder = !active && value.empty();
        static sf::Text inputText(font);
        inputText.setString(placeholder ? "Click to enter" : value);
        inputText.setCharacterSize(14);
        inputText.setFillColor(placeholder ? Muted : TextColor);
        inputText.setPosition({RightPanelX + 29.f, y + 29.f});
        if (active && selectAllText)
        {
            static sf::RectangleShape highlight;
            highlight.setPosition({RightPanelX + 28.f, y + 28.f});
            highlight.setSize({std::min(inputText.getLocalBounds().size.x + 2.f,
                                        RightPanelWidth - 57.f),
                               20.f});
            highlight.setFillColor(sf::Color(59, 130, 246, 110));
            window.draw(highlight);
        }
        window.draw(inputText);
        if (active && cursorVisible)
        {
            const float cursorX = RightPanelX + 29.f +
                                  inputText.getLocalBounds().size.x;
            setText(window, font, "|", 14, cursorX, y + 29.f, TextColor);
        }
    }

    void drawScheduleList(sf::RenderWindow &window, const sf::Font &font)
    {
        setText(window, font, "SCHEDULES", 12, ScheduleX + 5.f, 130.f, Muted);
        int visibleRow = 0;
        for (int i = 0; i < scheduleCount; ++i)
        {
            if (schedules[i].domain != activeDomain)
                continue;

            const float y = ScheduleY + visibleRow * 54.f;
            const bool selected = i == selectedSchedule;
            drawPanel(window, ScheduleX, y, ScheduleWidth, 46.f,
                      selected ? PanelLight : Panel);
            setText(window, font, schedules[i].scheduleID, 15,
                    ScheduleX + 13.f, y + 7.f, selected ? Accent : TextColor);
            setText(window, font, scheduleRouteLabels[static_cast<std::size_t>(i)],
                    12, ScheduleX + 13.f, y + 27.f, Muted);
            ++visibleRow;
        }
        if (visibleRow == 0)
            setText(window, font, "No schedules found", 13,
                    ScheduleX + 8.f, ScheduleY + 10.f, Muted);
    }

    void drawSeatGrid(sf::RenderWindow &window, const sf::Font &font)
    {
        drawPanel(window, SeatPanelX, SeatPanelY,
                  SeatPanelWidth, SeatPanelHeight);
        setText(window, font, "SEAT MAP", 12,
                SeatPanelX + 20.f, SeatPanelY + 16.f, Muted);

        if (selectedSchedule < 0 || selectedSchedule >= scheduleCount)
        {
            setText(window, font, "Select a schedule to view seats.",
                    16, SeatPanelX + 24.f, SeatPanelY + 60.f, Muted);
            return;
        }

        const Schedule &schedule = schedules[selectedSchedule];
        setText(window, font, selectedScheduleTitle, 17,
                SeatPanelX + 20.f, SeatPanelY + 42.f, TextColor);

        static sf::RectangleShape marker({12.f, 12.f});
        for (int seatIndex = 0; seatIndex < schedule.totalSeats; ++seatIndex)
        {
            const int row = seatIndex / seatGridLayout.columns;
            const int column = seatIndex % seatGridLayout.columns;
            const bool selected = selectedSeat.row == row &&
                                  selectedSeat.col == column;
            sf::RectangleShape &seat = seatShapes[static_cast<std::size_t>(seatIndex)];
            const bool isHovered = hovered(
                seat.getPosition().x, seat.getPosition().y,
                seatGridLayout.cellWidth, seatGridLayout.cellHeight);
            const bool booked =
                schedule.seatStates[row][column] == SeatState::Booked;
            const sf::Color fill = booked
                                       ? (isHovered ? sf::Color(185, 28, 28)
                                                    : BookedColor)
                                       : (isHovered ? sf::Color(34, 197, 94)
                                                    : AvailableColor);
            seat.setFillColor(fill);
            seat.setOutlineColor(selected ? SelectedColor : Border);
            seat.setOutlineThickness(selected ? 3.f : 1.f);
            window.draw(seat);
            const sf::Vector2f position = seat.getPosition();
            setText(window, font, seatLabels[static_cast<std::size_t>(seatIndex)],
                    13, position.x + seatGridLayout.cellWidth / 2.f - 10.f,
                    position.y + seatGridLayout.cellHeight / 2.f - 9.f);
        }

        const float legendY = SeatPanelY + SeatPanelHeight - 40.f;
        marker.setPosition({SeatPanelX + 20.f, legendY + 3.f});
        marker.setFillColor(AvailableColor);
        marker.setOutlineThickness(0.f);
        window.draw(marker);
        setText(window, font, "Available", 12, SeatPanelX + 38.f, legendY, Muted);

        marker.setPosition({SeatPanelX + 128.f, legendY + 3.f});
        marker.setFillColor(BookedColor);
        window.draw(marker);
        setText(window, font, "Booked", 12, SeatPanelX + 146.f, legendY, Muted);

        marker.setPosition({SeatPanelX + 219.f, legendY + 3.f});
        marker.setFillColor(Panel);
        marker.setOutlineColor(SelectedColor);
        marker.setOutlineThickness(2.f);
        window.draw(marker);
        setText(window, font, "Selected", 12, SeatPanelX + 237.f, legendY, Muted);
    }

    int bookingForSelectedSeat()
    {
        if (selectedSchedule < 0 || selectedSeat.row < 0 || selectedSeat.col < 0)
            return -1;
        const std::string &scheduleID = schedules[selectedSchedule].scheduleID;
        for (int i = 0; i < bookingCount; ++i)
        {
            if (bookings[i].active && bookings[i].scheduleID == scheduleID &&
                bookings[i].position.row == selectedSeat.row &&
                bookings[i].position.col == selectedSeat.col)
                return i;
        }
        return -1;
    }

    void drawDetailsPanel(sf::RenderWindow &window, const sf::Font &font)
    {
        drawPanel(window, RightPanelX, 136.f, RightPanelWidth, 556.f);
        setText(window, font, "RESERVATION", 12, RightPanelX + 18.f, 152.f, Muted);
        setText(window, font, selectedSeatLabel, 24,
                RightPanelX + 18.f, 176.f, TextColor);

        drawInput(window, font, "PASSENGER NAME", inputValues[0], 0, 207.f);
        drawInput(window, font, "CNIC", inputValues[1], 1, 265.f);
        drawInput(window, font, "CONTACT", inputValues[2], 2, 323.f);

        drawButton(window, font, "Auto-Allocate",
                   RightPanelX + 18.f, 390.f, RightPanelWidth - 36.f, 36.f,
                   PanelLight);
        drawButton(window, font, "Book Seat",
                   RightPanelX + 18.f, 432.f, RightPanelWidth - 36.f, 36.f,
                   Accent);
        drawButton(window, font, "Cancel Reservation",
                   RightPanelX + 18.f, 474.f, RightPanelWidth - 36.f, 36.f,
                   PanelLight);
        drawButton(window, font, "Save",
                   RightPanelX + 18.f, 516.f, RightPanelWidth - 36.f, 36.f,
                   sf::Color(22, 163, 74));

        drawPanel(window, RightPanelX + 18.f, 562.f,
                  RightPanelWidth - 36.f, 108.f, PanelLight);
        setText(window, font, "LIVE SUMMARY", 11,
                RightPanelX + 30.f, 572.f, Muted);

        setText(window, font, selectedOccupancyText, 13,
                RightPanelX + 30.f, 596.f, TextColor);
        setText(window, font, selectedRevenueText, 13,
                RightPanelX + 30.f, 621.f, TextColor);
    }

    void drawSearchPage(sf::RenderWindow &window, const sf::Font &font)
    {
        drawPanel(window, SearchX, SearchY, SearchWidth, SearchHeight);
        setText(window, font, "FIND A RESERVATION", 18,
                SearchX + 24.f, SearchY + 22.f, TextColor);
        setText(window, font, "Search by exact Ticket ID or CNIC.",
                13, SearchX + 24.f, SearchY + 52.f, Muted);

        static sf::RectangleShape field;
        field.setSize({480.f, 42.f});
        field.setPosition({SearchX + 24.f, SearchY + 92.f});
        field.setFillColor(PanelLight);
        field.setOutlineColor(focusedField == 3 ? Accent : Border);
        field.setOutlineThickness(focusedField == 3 ? 2.f : 1.f);
        window.draw(field);

        const bool placeholder = focusedField != 3 && inputValues[3].empty();
        static sf::Text searchText(font);
        searchText.setString(placeholder ? "Ticket ID or CNIC" : inputValues[3]);
        searchText.setCharacterSize(14);
        searchText.setFillColor(placeholder ? Muted : TextColor);
        searchText.setPosition({SearchX + 36.f, SearchY + 103.f});
        if (focusedField == 3 && selectAllText)
        {
            static sf::RectangleShape highlight;
            highlight.setPosition({SearchX + 35.f, SearchY + 102.f});
            highlight.setSize({std::min(searchText.getLocalBounds().size.x + 2.f, 465.f),
                               20.f});
            highlight.setFillColor(sf::Color(59, 130, 246, 110));
            window.draw(highlight);
        }
        window.draw(searchText);
        if (focusedField == 3 && cursorVisible)
        {
            const float cursorX = SearchX + 36.f +
                                  searchText.getLocalBounds().size.x;
            setText(window, font, "|", 14, cursorX, SearchY + 103.f, TextColor);
        }

        drawButton(window, font, "Search",
                   SearchX + 518.f, SearchY + 92.f, 112.f, 42.f, Accent);
        drawButton(window, font, "Clear",
                   SearchX + 642.f, SearchY + 92.f, 112.f, 42.f, PanelLight);
        setText(window, font, "MATCHING BOOKINGS", 11,
                SearchX + 24.f, SearchY + 157.f, Muted);

        if (searchResults.empty())
        {
            setText(window, font,
                    inputValues[3].empty()
                        ? "Enter a Ticket ID or CNIC, then select Search."
                        : "No matching reservations.",
                    14, SearchX + 24.f, SearchY + 190.f, Muted);
            return;
        }

        const std::size_t visibleCount = std::min<std::size_t>(9, searchResults.size());
        for (std::size_t row = 0; row < visibleCount; ++row)
        {
            const int bookingIndex = searchResults[row];
            const float y = SearchY + 184.f + static_cast<float>(row) * 42.f;
            const bool selected =
                selectedSchedule >= 0 &&
                schedules[selectedSchedule].scheduleID ==
                    bookings[bookingIndex].scheduleID &&
                selectedSeat.row == bookings[bookingIndex].position.row &&
                selectedSeat.col == bookings[bookingIndex].position.col;
            drawPanel(window, SearchX + 20.f, y,
                      SearchWidth - 40.f, 36.f,
                      selected ? PanelLight : Panel);
            setText(window, font, searchDisplayRows[row][0], 13,
                    SearchX + 32.f, y + 3.f,
                    selected ? Accent : TextColor);
            setText(window, font, searchDisplayRows[row][1],
                    11, SearchX + 32.f, y + 19.f, Muted);
        }
    }

    void drawReportsPage(sf::RenderWindow &window, const sf::Font &font)
    {
        drawPanel(window, SearchX, SearchY, SearchWidth, SearchHeight);
        setText(window, font, "OCCUPANCY & REVENUE", 18,
                SearchX + 24.f, SearchY + 20.f, TextColor);

        setText(window, font, reportTotalsText, 14,
                SearchX + 24.f, SearchY + 51.f, Accent);

        drawPanel(window, SearchX + 18.f, SearchY + 82.f, 382.f, 444.f, Panel);
        drawPanel(window, SearchX + 414.f, SearchY + 82.f, 376.f, 444.f, Panel);
        setText(window, font, "SCHEDULE", 11,
                SearchX + 32.f, SearchY + 96.f, Muted);
        setText(window, font, "OCCUPANCY", 11,
                SearchX + 172.f, SearchY + 96.f, Muted);
        setText(window, font, "REVENUE", 11,
                SearchX + 292.f, SearchY + 96.f, Muted);

        for (std::size_t i = 0; i < reportRows.size() && i < 14; ++i)
        {
            const float y = SearchY + 121.f + static_cast<float>(i) * 27.f;
            setText(window, font, reportRows[i].schedule, 12,
                    SearchX + 32.f, y, TextColor);
            setText(window, font, reportRows[i].occupancy,
                    12, SearchX + 184.f, y, TextColor);
            setText(window, font, reportRows[i].revenue, 12,
                    SearchX + 292.f, y, TextColor);
        }

        setText(window, font, "RECENT SYSTEM LOG", 11,
                SearchX + 430.f, SearchY + 96.f, Muted);
        std::size_t row = 0;
        for (const std::string &line : recentLogLines)
        {
            if (row >= 9)
                break;
            setText(window, font, line, 11,
                    SearchX + 430.f, SearchY + 124.f + static_cast<float>(row) * 31.f,
                    TextColor);
            ++row;
        }
    }

    void drawAdminInput(sf::RenderWindow &window, const sf::Font &font,
                        const std::string &label, int index,
                        float x, float y, float width)
    {
        setText(window, font, label, 11, x, y, Muted);
        static sf::RectangleShape field;
        field.setSize({width, 34.f});
        field.setPosition({x, y + 18.f});
        field.setFillColor(PanelLight);
        field.setOutlineColor(focusedField == index ? Accent : Border);
        field.setOutlineThickness(focusedField == index ? 2.f : 1.f);
        window.draw(field);

        static sf::Text valueText(font);
        valueText.setString(inputValues[static_cast<std::size_t>(index)]);
        valueText.setCharacterSize(13);
        valueText.setFillColor(inputValues[static_cast<std::size_t>(index)].empty()
                                   ? Muted
                                   : TextColor);
        valueText.setPosition({x + 9.f, y + 25.f});
        window.draw(valueText);
        if (focusedField == index && cursorVisible)
        {
            setText(window, font, "|", 13,
                    x + 9.f + valueText.getLocalBounds().size.x,
                    y + 25.f, TextColor);
        }
    }

    void drawAdminPage(sf::RenderWindow &window, const sf::Font &font)
    {
        const auto now = std::chrono::steady_clock::now();
        const bool clearArmed = armedAdminAction == AdminDestructiveAction::ClearLog &&
                                now < adminConfirmDeadline;
        const bool resetArmed =
            armedAdminAction == AdminDestructiveAction::ResetBookings &&
            now < adminConfirmDeadline;

        drawButton(window, font, "Reload from Disk",
                   24.f, 145.f, 144.f, 40.f, Accent);
        drawButton(window, font,
                   clearArmed ? "Confirm Clear Log" : "Clear Log",
                   176.f, 145.f, 156.f, 40.f,
                   clearArmed ? SelectedColor : PanelLight);
        drawButton(window, font,
                   resetArmed ? "Confirm Reset All" : "Reset All Bookings",
                   340.f, 145.f, 180.f, 40.f,
                   resetArmed ? SelectedColor : BookedColor);
        drawButton(window, font, "New Schedule",
                   528.f, 145.f, 136.f, 40.f, PanelLight);
        drawButton(window, font,
                   selectedAdminSchedule >= 0 ? "Update Schedule" : "Add Schedule",
                   672.f, 145.f, 144.f, 40.f, sf::Color(22, 163, 74));

        drawPanel(window, 24.f, 197.f, 382.f, 465.f);
        drawPanel(window, 418.f, 197.f, 414.f, 465.f);
        setText(window, font, "ADD / EDIT SCHEDULE", 14,
                40.f, 209.f, TextColor);
        drawAdminInput(window, font, "DOMAIN",
                       4, 40.f, 235.f, 170.f);
        drawAdminInput(window, font, "SCHEDULE ID",
                       5, 226.f, 235.f, 164.f);
        drawAdminInput(window, font, "ROUTE",
                       6, 40.f, 294.f, 170.f);
        drawAdminInput(window, font, "ROWS",
                       7, 226.f, 294.f, 76.f);
        drawAdminInput(window, font, "COLUMNS",
                       8, 40.f, 353.f, 76.f);
        drawAdminInput(window, font, "BASE FARE",
                       9, 226.f, 353.f, 164.f);
        setText(window, font, "Select a schedule row below to edit it.",
                11, 40.f, 409.f, Muted);

        for (int i = 0; i < scheduleCount && i < 9; ++i)
        {
            const float y = 432.f + i * 24.f;
            const bool selected = i == selectedAdminSchedule;
            drawPanel(window, 36.f, y, 358.f, 22.f,
                      selected ? PanelLight : Panel);
            setText(window, font, schedules[i].scheduleID, 12,
                    45.f, y + 2.f, selected ? Accent : TextColor);
            setText(window, font, scheduleRouteLabels[static_cast<std::size_t>(i)],
                    11, 158.f, y + 3.f, Muted);
        }

        setText(window, font, "FULL SYSTEM.LOG", 14,
                434.f, 209.f, TextColor);
        setText(window, font, adminLogCountLabel, 11,
                434.f, 230.f, Muted);
        constexpr int visibleLines = 14;
        for (int row = 0; row < visibleLines; ++row)
        {
            const int index = adminLogScroll + row;
            if (index >= static_cast<int>(adminLogPreviews.size()))
                break;
            setText(window, font, adminLogPreviews[static_cast<std::size_t>(index)], 11,
                    434.f, 255.f + row * 27.f, TextColor);
        }
        if (clearArmed || resetArmed)
        {
            setText(window, font,
                    "Click the same action again within 5 seconds to confirm.",
                    11, 434.f, 642.f, SelectedColor);
        }
    }

    void draw(sf::RenderWindow &window, const sf::Font &font)
    {
        window.clear(Background);

        drawPanel(window, 0.f, 0.f, static_cast<float>(WindowWidth), 94.f, Panel);
        setText(window, font, "SEAT RESERVATION", 19, 26.f, 22.f, TextColor);
        setText(window, font, "BOOKING DESK", 11, 28.f, 51.f, Muted);

        const std::array<const char *, 6> labels = {
            "Bus", "Train", "Airline", "Search", "Reports", "Admin"};
        for (std::size_t i = 0; i < labels.size(); ++i)
        {
            const float x = 266.f + static_cast<float>(i) * 151.f;
            const bool active = static_cast<int>(activePage) ==
                                static_cast<int>(i);
            drawButton(window, font, labels[i],
                       x, 26.f, 142.f, 43.f,
                       active ? Accent : PanelLight);
        }

        if (activePage == Page::Search)
            drawSearchPage(window, font);
        else if (activePage == Page::Reports)
            drawReportsPage(window, font);
        else if (activePage == Page::Admin)
            drawAdminPage(window, font);
        else
        {
            drawScheduleList(window, font);
            drawSeatGrid(window, font);
        }
        drawDetailsPanel(window, font);
        setText(window, font, statusMessage, 12,
                ScheduleX, 674.f, statusColor);
        window.display();
    }

    void selectSchedule(int index)
    {
        selectedSchedule = index;
        activeDomain = schedules[index].domain;
        setSelectedSeat({-1, -1});
        inputValues = {};
        focusedField = -1;
        selectAllText = false;
        rebuildSeatShapes();
        refreshDisplayCache();
    }

    void onSeatClick(float x, float y)
    {
        if (selectedSchedule < 0 || selectedSchedule >= scheduleCount)
            return;

        const Schedule &schedule = schedules[selectedSchedule];
        for (int seatIndex = 0; seatIndex < schedule.totalSeats; ++seatIndex)
        {
            const sf::RectangleShape &shape =
                seatShapes[static_cast<std::size_t>(seatIndex)];
            const sf::Vector2f position = shape.getPosition();
            if (!inside(x, y, position.x, position.y,
                        seatGridLayout.cellWidth, seatGridLayout.cellHeight))
                continue;

            setSelectedSeat({seatIndex / seatGridLayout.columns,
                             seatIndex % seatGridLayout.columns});
            const int bookingIndex = bookingForSelectedSeat();
            if (bookingIndex >= 0)
            {
                inputValues[0] = bookings[bookingIndex].passengerName;
                inputValues[1] = bookings[bookingIndex].cnicNumber;
                inputValues[2] = bookings[bookingIndex].passengerContact;
            }
            return;
        }
    }

    void saveAll()
    {
        saveBookings("data/bookings.csv", bookings, bookingCount);
        logEvent("data/system.log", "SAVE", "GUI saved all bookings successfully.");
        loadRecentLog();
        setStatus("Bookings saved to data/bookings.csv.", AvailableColor);
    }

    void bookSelectedSeat()
    {
        if (selectedSchedule < 0 || selectedSeat.row < 0)
        {
            setStatus("Select a seat before booking.", BookedColor);
            return;
        }
        if (schedules[selectedSchedule].seatStates[selectedSeat.row][selectedSeat.col] !=
            SeatState::Available)
        {
            setStatus("That seat is already booked.", BookedColor);
            return;
        }
        if (inputValues[0].empty() || inputValues[1].empty() ||
            inputValues[2].empty())
        {
            setStatus("Enter the passenger name, CNIC, and contact.", BookedColor);
            return;
        }
        if (bookingCount >= MAX_BOOKINGS)
        {
            setStatus("Booking storage is full.", BookedColor);
            return;
        }

        int highestID = 1000;
        for (int i = 0; i < bookingCount; ++i)
        {
            if (bookings[i].bookingID.rfind("BKG-", 0) == 0)
            {
                const std::string suffix = bookings[i].bookingID.substr(4);
                int number = 0;
                const auto parsed = std::from_chars(
                    suffix.data(), suffix.data() + suffix.size(), number);
                if (parsed.ec == std::errc{} &&
                    parsed.ptr == suffix.data() + suffix.size())
                    highestID = std::max(highestID, number);
            }
        }

        Booking booking{};
        booking.bookingID = "BKG-" + std::to_string(highestID + 1);
        booking.scheduleID = schedules[selectedSchedule].scheduleID;
        booking.passengerName = inputValues[0];
        booking.cnicNumber = inputValues[1];
        booking.passengerContact = inputValues[2];
        booking.position = selectedSeat;
        booking.tier = defaultTier(activeDomain);
        const std::time_t now = std::time(nullptr);
        const std::tm *local = std::localtime(&now);
        char timeBuffer[20]{};
        if (local == nullptr ||
            std::strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M", local) == 0)
        {
            setStatus("Could not read the current time; booking was not created.",
                      BookedColor);
            return;
        }
        booking.bookingTime = timeBuffer;
        booking.amountPaid = fareFor(schedules[selectedSchedule]);
        booking.active = true;

        bookings[bookingCount++] = booking;
        schedules[selectedSchedule].seatStates[selectedSeat.row][selectedSeat.col] =
            SeatState::Booked;
        if (activeDomain == DomainType::BUS &&
            selectedSeat.row < BUS_ROWS && selectedSeat.col < BUS_COLUMNS)
        {
            busSeats[selectedSeat.row][selectedSeat.col].state = SeatState::Booked;
            busSeats[selectedSeat.row][selectedSeat.col].bookingID = booking.bookingID;
            busSeats[selectedSeat.row][selectedSeat.col].tier = booking.tier;
        }
        logEvent("data/system.log", "BOOK",
                 booking.bookingID + " booked " + booking.scheduleID +
                     " seat " + seatCode(selectedSeat) + ".");
        loadRecentLog();
        refreshDisplayCache();
        setStatus("Seat booked. Use Save to persist the booking.", AvailableColor);
    }

    void cancelSelectedSeat()
    {
        const int bookingIndex = bookingForSelectedSeat();
        if (bookingIndex < 0)
        {
            setStatus("Select an occupied seat to cancel its reservation.",
                      BookedColor);
            return;
        }

        bookings[bookingIndex].active = false;
        schedules[selectedSchedule].seatStates[selectedSeat.row][selectedSeat.col] =
            SeatState::Available;
        if (activeDomain == DomainType::BUS &&
            selectedSeat.row < BUS_ROWS && selectedSeat.col < BUS_COLUMNS)
        {
            busSeats[selectedSeat.row][selectedSeat.col].state = SeatState::Available;
            busSeats[selectedSeat.row][selectedSeat.col].bookingID.clear();
        }
        logEvent("data/system.log", "CANCEL",
                 bookings[bookingIndex].bookingID + " cancelled.");
        loadRecentLog();
        refreshDisplayCache();
        setStatus("Reservation cancelled. Use Save to persist the change.",
                  AvailableColor);
    }

    void choosePage(Page page)
    {
        armedAdminAction = AdminDestructiveAction::None;
        activePage = page;
        focusedField = -1;
        selectAllText = false;
        if (page == Page::Admin)
        {
            loadRecentLog();
            loadAdminLog();
        }
        if (page == Page::Reports)
            loadRecentLog();
        if (page == Page::Bus || page == Page::Train || page == Page::Airline)
        {
            activeDomain = domainForPage(page);
            selectedSchedule = -1;
            setSelectedSeat({-1, -1});
            for (int i = 0; i < scheduleCount; ++i)
            {
                if (schedules[i].domain == activeDomain)
                {
                    selectedSchedule = i;
                    break;
                }
            }
            rebuildSeatShapes();
            refreshDisplayCache();
        }
    }

    void performSearch()
    {
        searchResults.clear();
        const std::string &query = inputValues[3];
        if (query.empty())
        {
            setStatus("Enter a Ticket ID or CNIC to search.", BookedColor);
            return;
        }
        for (int i = 0; i < bookingCount; ++i)
        {
            if (bookings[i].bookingID == query ||
                bookings[i].cnicNumber == query)
                searchResults.push_back(i);
        }
        searchDisplayRows.clear();
        searchDisplayRows.reserve(searchResults.size());
        for (int index : searchResults)
        {
            const Booking &booking = bookings[index];
            searchDisplayRows.push_back({booking.bookingID + "  |  " + booking.scheduleID +
                                             "  |  Seat " + seatCode(booking.position),
                                         booking.passengerName + "  |  " + booking.cnicNumber +
                                             "  |  " + (booking.active ? "Active" : "Cancelled")});
        }
        setStatus(searchResults.empty()
                      ? "No matching reservation found."
                      : "Found " + std::to_string(searchResults.size()) +
                            " matching reservation(s).",
                  searchResults.empty() ? BookedColor : AvailableColor);
    }

    void autoAllocateSeat()
    {
        if (selectedSchedule < 0 || selectedSchedule >= scheduleCount)
        {
            setStatus("Select a schedule before auto-allocating.", BookedColor);
            return;
        }
        const Schedule &schedule = schedules[selectedSchedule];
        for (int seatIndex = 0; seatIndex < schedule.totalSeats; ++seatIndex)
        {
            const int row = seatIndex / columnsFor(schedule);
            const int column = seatIndex % columnsFor(schedule);
            if (schedule.seatStates[row][column] == SeatState::Available)
            {
                setSelectedSeat({row, column});
                setStatus("Available seat " + seatCode(selectedSeat) +
                              " selected. Enter passenger details to book.",
                          AvailableColor);
                return;
            }
        }
        setStatus("This schedule has no available seats.", BookedColor);
    }

    std::string domainToken(DomainType domain)
    {
        switch (domain)
        {
        case DomainType::BUS:
            return "BUS";
        case DomainType::TRAIN:
            return "TRAIN";
        case DomainType::AIRLINE:
            return "AIRLINE";
        }
        return "BUS";
    }

    void clearAdminScheduleForm()
    {
        selectedAdminSchedule = -1;
        for (std::size_t i = 4; i < inputValues.size(); ++i)
            inputValues[i].clear();
    }

    void populateAdminScheduleForm(int index)
    {
        if (index < 0 || index >= scheduleCount)
            return;
        selectedAdminSchedule = index;
        const Schedule &schedule = schedules[index];
        const int columns = columnsFor(schedule);
        inputValues[4] = domainToken(schedule.domain);
        inputValues[5] = schedule.scheduleID;
        inputValues[6] =
            schedule.departureLocation + "-" + schedule.arrivalLocation;
        inputValues[7] = std::to_string(rowsFor(schedule));
        inputValues[8] = std::to_string(columns);
        std::ostringstream fare;
        fare << std::setprecision(10) << fareFor(schedule);
        inputValues[9] = fare.str();
    }

    void reloadFromDisk()
    {
        armedAdminAction = AdminDestructiveAction::None;
        clearAdminScheduleForm();
        loadData();
        logEvent("data/system.log", "ADMIN",
                 "Reloaded schedules, bookings, and system log from disk.");
        loadRecentLog();
        loadAdminLog();
        setStatus("Schedules, bookings, and system log reloaded from disk.",
                  AvailableColor);
    }

    void clearSystemLog()
    {
        std::ofstream file("data/system.log", std::ios::trunc);
        if (!file)
            throw std::runtime_error("Could not clear data/system.log.");
        file.close();
        if (!file)
            throw std::runtime_error("Could not finish clearing data/system.log.");
        logEvent("data/system.log", "ADMIN", "Cleared system log.");
        loadRecentLog();
        loadAdminLog();
        setStatus("System log cleared; the ADMIN action was recorded.",
                  AvailableColor);
    }

    void resetAllBookings()
    {
        std::array<Booking, MAX_BOOKINGS> emptyBookings{};
        saveBookings("data/bookings.csv", emptyBookings.data(), 0);
        logEvent("data/system.log", "ADMIN", "Reset all booking records.");
        clearAdminScheduleForm();
        loadData();
        setStatus("All booking records were reset.", AvailableColor);
    }

    void saveAdminSchedule()
    {
        const std::string &domainText = inputValues[4];
        const std::string &scheduleID = inputValues[5];
        const std::string &route = inputValues[6];
        if (scheduleID.empty() || route.empty() ||
            std::any_of(scheduleID.begin(), scheduleID.end(),
                        [](unsigned char ch) { return std::isspace(ch) != 0; }) ||
            std::any_of(route.begin(), route.end(),
                        [](unsigned char ch) { return std::isspace(ch) != 0; }))
            throw std::invalid_argument(
                "Schedule ID and route are required and cannot contain spaces.");

        DomainType domain;
        if (domainText == "BUS")
            domain = DomainType::BUS;
        else if (domainText == "TRAIN")
            domain = DomainType::TRAIN;
        else if (domainText == "AIRLINE")
            domain = DomainType::AIRLINE;
        else
            throw std::invalid_argument("Domain must be BUS, TRAIN, or AIRLINE.");

        std::size_t rowsParsed = 0;
        std::size_t columnsParsed = 0;
        const int rows = std::stoi(inputValues[7], &rowsParsed);
        const int columns = std::stoi(inputValues[8], &columnsParsed);
        std::size_t fareParsed = 0;
        const double fare = std::stod(inputValues[9], &fareParsed);
        const int expectedColumns =
            domain == DomainType::AIRLINE ? 6 : BUS_COLUMNS;
        if (rowsParsed != inputValues[7].size() ||
            columnsParsed != inputValues[8].size() ||
            fareParsed != inputValues[9].size() ||
            rows <= 0 || rows > 26 || columns != expectedColumns ||
            !std::isfinite(fare) || fare <= 0.0 ||
            route.find('-') == std::string::npos ||
            route.front() == '-' || route.back() == '-')
            throw std::invalid_argument(
                "Check rows (1-26), columns, route, and positive fare.");

        for (int i = 0; i < scheduleCount; ++i)
        {
            if (i != selectedAdminSchedule &&
                schedules[i].scheduleID == scheduleID)
                throw std::invalid_argument("Schedule ID already exists.");
        }
        if (selectedAdminSchedule < 0 && scheduleCount >= MAX_SCHEDULES)
            throw std::runtime_error("Schedule storage is full.");

        const bool editing = selectedAdminSchedule >= 0;
        const std::string oldID =
            editing ? schedules[selectedAdminSchedule].scheduleID : "";
        if (editing && oldID != scheduleID)
        {
            for (int i = 0; i < bookingCount; ++i)
            {
                if (bookings[i].scheduleID == oldID)
                    throw std::invalid_argument(
                        "Schedule ID cannot change while bookings refer to it.");
            }
        }
        if (editing)
        {
            for (int i = 0; i < bookingCount; ++i)
            {
                const Booking &booking = bookings[i];
                if (booking.scheduleID == oldID &&
                    (booking.position.row >= rows ||
                     booking.position.col >= columns))
                    throw std::invalid_argument(
                        "Schedule dimensions cannot exclude an existing booking seat.");
            }
        }
        std::ifstream source("data/schedules.txt");
        if (!source)
            throw std::runtime_error("Could not read data/schedules.txt.");
        std::vector<std::string> lines;
        std::string line;
        bool replaced = false;
        while (std::getline(source, line))
        {
            std::istringstream row(line);
            std::string existingDomain;
            std::string existingID;
            if (row >> existingDomain >> existingID && editing &&
                existingID == oldID)
            {
                std::ostringstream replacement;
                replacement << domainText << ' ' << scheduleID << ' ' << route
                            << ' ' << rows << ' ' << columns << ' '
                            << inputValues[9];
                lines.push_back(replacement.str());
                replaced = true;
            }
            else
            {
                lines.push_back(line);
            }
        }
        if (editing && !replaced)
            throw std::runtime_error("The schedule to edit is no longer on disk.");
        if (!editing)
        {
            std::ostringstream added;
            added << domainText << ' ' << scheduleID << ' ' << route << ' '
                  << rows << ' ' << columns << ' ' << inputValues[9];
            lines.push_back(added.str());
        }

        std::ofstream output("data/schedules.txt", std::ios::trunc);
        if (!output)
            throw std::runtime_error("Could not write data/schedules.txt.");
        for (const std::string &entry : lines)
            output << entry << '\n';
        output.close();
        if (!output)
            throw std::runtime_error("Could not finish writing data/schedules.txt.");

        logEvent("data/system.log", "ADMIN",
                 std::string(editing ? "Edited schedule " : "Added schedule ") +
                     scheduleID + ".");
        loadData();
        selectedAdminSchedule =
            findScheduleIndex(schedules, scheduleCount, scheduleID);
        if (selectedAdminSchedule >= 0)
            populateAdminScheduleForm(selectedAdminSchedule);
        setStatus(std::string(editing ? "Updated schedule " : "Added schedule ") +
                      scheduleID + ".",
                  AvailableColor);
    }

    void requestAdminConfirmation(AdminDestructiveAction action)
    {
        const auto now = std::chrono::steady_clock::now();
        if (armedAdminAction == action && now < adminConfirmDeadline)
        {
            armedAdminAction = AdminDestructiveAction::None;
            if (action == AdminDestructiveAction::ClearLog)
                clearSystemLog();
            else if (action == AdminDestructiveAction::ResetBookings)
                resetAllBookings();
            return;
        }

        armedAdminAction = action;
        adminConfirmDeadline = now + std::chrono::seconds(5);
        setStatus(action == AdminDestructiveAction::ClearLog
                      ? "Click Clear Log again within 5 seconds to confirm."
                      : "Click Reset All Bookings again within 5 seconds to confirm.",
                  SelectedColor);
    }

    void handleMouseClick(const sf::RenderWindow &window,
                          const sf::View &activeView,
                          sf::Vector2i pixelPosition)
    {
        const sf::Vector2f worldPosition =
            mapMousePosition(window, pixelPosition, activeView);
        const float x = worldPosition.x;
        const float y = worldPosition.y;
        pointerWorld = worldPosition;
        pointerKnown = true;
        focusedField = -1;
        selectAllText = false;

        for (int i = 0; i < 6; ++i)
        {
            const float tabX = 266.f + i * 151.f;
            if (inside(x, y, tabX, 26.f, 142.f, 43.f))
            {
                choosePage(static_cast<Page>(i));
                return;
            }
        }

        if (activePage == Page::Admin)
        {
            if (inside(x, y, 24.f, 145.f, 144.f, 40.f))
            {
                try
                {
                    reloadFromDisk();
                }
                catch (const std::exception &error)
                {
                    setStatus(std::string("Reload failed: ") + error.what(),
                              BookedColor);
                }
                return;
            }
            if (inside(x, y, 176.f, 145.f, 156.f, 40.f))
            {
                try
                {
                    requestAdminConfirmation(AdminDestructiveAction::ClearLog);
                }
                catch (const std::exception &error)
                {
                    setStatus(std::string("Clear log failed: ") + error.what(),
                              BookedColor);
                }
                return;
            }
            if (inside(x, y, 340.f, 145.f, 180.f, 40.f))
            {
                try
                {
                    requestAdminConfirmation(
                        AdminDestructiveAction::ResetBookings);
                }
                catch (const std::exception &error)
                {
                    setStatus(std::string("Reset failed: ") + error.what(),
                              BookedColor);
                }
                return;
            }
            if (inside(x, y, 528.f, 145.f, 136.f, 40.f))
            {
                armedAdminAction = AdminDestructiveAction::None;
                clearAdminScheduleForm();
                return;
            }
            if (inside(x, y, 672.f, 145.f, 144.f, 40.f))
            {
                armedAdminAction = AdminDestructiveAction::None;
                try
                {
                    saveAdminSchedule();
                }
                catch (const std::exception &error)
                {
                    setStatus(std::string("Schedule save failed: ") +
                                  error.what(),
                              BookedColor);
                }
                return;
            }

            const std::array<std::array<float, 4>, 6> adminFields = {{
                {{40.f, 253.f, 170.f, 34.f}},
                {{226.f, 253.f, 164.f, 34.f}},
                {{40.f, 312.f, 170.f, 34.f}},
                {{226.f, 312.f, 76.f, 34.f}},
                {{40.f, 371.f, 76.f, 34.f}},
                {{226.f, 371.f, 164.f, 34.f}}
            }};
            for (std::size_t i = 0; i < adminFields.size(); ++i)
            {
                const auto &field = adminFields[i];
                if (inside(x, y, field[0], field[1], field[2], field[3]))
                {
                    armedAdminAction = AdminDestructiveAction::None;
                    focusedField = static_cast<int>(i) + 4;
                    return;
                }
            }
            for (int i = 0; i < scheduleCount && i < 9; ++i)
            {
                const float rowY = 432.f + i * 24.f;
                if (inside(x, y, 36.f, rowY, 358.f, 22.f))
                {
                    armedAdminAction = AdminDestructiveAction::None;
                    populateAdminScheduleForm(i);
                    return;
                }
            }
        }

        if (activePage == Page::Search)
        {
            if (inside(x, y, SearchX + 24.f, SearchY + 92.f, 480.f, 42.f))
            {
                focusedField = 3;
                return;
            }
            if (inside(x, y, SearchX + 518.f, SearchY + 92.f, 112.f, 42.f))
            {
                performSearch();
                return;
            }
            if (inside(x, y, SearchX + 642.f, SearchY + 92.f, 112.f, 42.f))
            {
                inputValues[3].clear();
                searchResults.clear();
                searchDisplayRows.clear();
                setStatus("Search cleared.", Muted);
                return;
            }
            for (std::size_t row = 0; row < searchResults.size() && row < 9; ++row)
            {
                const float rowY = SearchY + 184.f + static_cast<float>(row) * 42.f;
                if (!inside(x, y, SearchX + 20.f, rowY,
                            SearchWidth - 40.f, 36.f))
                    continue;
                const Booking &booking = bookings[searchResults[row]];
                selectedSchedule = findScheduleIndex(
                    schedules, scheduleCount, booking.scheduleID);
                if (selectedSchedule >= 0)
                {
                    activeDomain = schedules[selectedSchedule].domain;
                    setSelectedSeat(booking.position);
                    inputValues[0] = booking.passengerName;
                    inputValues[1] = booking.cnicNumber;
                    inputValues[2] = booking.passengerContact;
                    rebuildSeatShapes();
                    refreshDisplayCache();
                }
                return;
            }
        }

        if ((activePage == Page::Bus || activePage == Page::Train ||
             activePage == Page::Airline) &&
            x >= ScheduleX && x <= ScheduleX + ScheduleWidth &&
            y >= ScheduleY && y < ScheduleY + MAX_SCHEDULES * 54.f)
        {
            int visibleRow = 0;
            for (int i = 0; i < scheduleCount; ++i)
            {
                if (schedules[i].domain != activeDomain)
                    continue;
                const float rowY = ScheduleY + visibleRow * 54.f;
                if (inside(x, y, ScheduleX, rowY, ScheduleWidth, 46.f))
                {
                    selectSchedule(i);
                    return;
                }
                ++visibleRow;
            }
        }

        const std::array<float, 3> inputY = {227.f, 285.f, 343.f};
        for (int i = 0; i < 3; ++i)
        {
            if (inside(x, y, RightPanelX + 18.f, inputY[i],
                       RightPanelWidth - 36.f, 38.f))
            {
                focusedField = i;
                return;
            }
        }

        if (inside(x, y, RightPanelX + 18.f, 390.f,
                   RightPanelWidth - 36.f, 36.f))
        {
            autoAllocateSeat();
            return;
        }
        if (inside(x, y, RightPanelX + 18.f, 432.f,
                   RightPanelWidth - 36.f, 36.f))
        {
            bookSelectedSeat();
            return;
        }
        if (inside(x, y, RightPanelX + 18.f, 474.f,
                   RightPanelWidth - 36.f, 36.f))
        {
            cancelSelectedSeat();
            return;
        }
        if (inside(x, y, RightPanelX + 18.f, 516.f,
                   RightPanelWidth - 36.f, 36.f))
        {
            try
            {
                saveAll();
            }
            catch (const std::exception &error)
            {
                setStatus(std::string("Save failed: ") + error.what(), BookedColor);
            }
            return;
        }

        if ((activePage == Page::Bus || activePage == Page::Train ||
             activePage == Page::Airline) &&
            inside(x, y, SeatPanelX, SeatPanelY,
                   SeatPanelWidth, SeatPanelHeight))
        {
            onSeatClick(x, y);
            return;
        }

        focusedField = -1;
    }

    void handleTextEntered(char32_t character)
    {
        if (focusedField < 0 || focusedField >= static_cast<int>(inputValues.size()))
            return;
        if (character >= 32 && character <= 126)
        {
            if (selectAllText)
                inputValues[focusedField].clear();
            inputValues[focusedField].push_back(static_cast<char>(character));
            selectAllText = false;
        }
    }

    void handleKeyPressed(const sf::Event::KeyPressed &key)
    {
        if (focusedField >= 0 &&
            focusedField < static_cast<int>(inputValues.size()))
        {
            std::string &value = inputValues[focusedField];
            if (key.control && key.code == sf::Keyboard::Key::A)
            {
                selectAllText = true;
                return;
            }
            if (key.control && key.code == sf::Keyboard::Key::V)
            {
                if (selectAllText)
                    value.clear();
                const std::string pasted = sf::Clipboard::getString().toAnsiString();
                for (unsigned char character : pasted)
                {
                    if (character >= 32 && character <= 126 && value.size() < 128)
                        value.push_back(static_cast<char>(character));
                }
                selectAllText = false;
                return;
            }
            if (key.code == sf::Keyboard::Key::Backspace)
            {
                if (selectAllText)
                    value.clear();
                else if (!value.empty())
                    value.pop_back();
                selectAllText = false;
                return;
            }
            if (key.code == sf::Keyboard::Key::Delete)
            {
                value.clear();
                selectAllText = false;
                return;
            }
        }

        if (key.code == sf::Keyboard::Key::Enter &&
            activePage == Page::Search && focusedField == 3)
        {
            performSearch();
            focusedField = -1;
        }
        else if (key.code == sf::Keyboard::Key::Tab)
        {
            if (activePage == Page::Admin)
                focusedField = focusedField >= 4 && focusedField < 9
                                   ? focusedField + 1
                                   : 4;
            else if (activePage == Page::Search)
                focusedField = focusedField == 3
                                   ? 0
                                   : (focusedField >= 0 && focusedField < 2
                                          ? focusedField + 1
                                          : 3);
            else
                focusedField = focusedField >= 0 && focusedField < 2
                                   ? focusedField + 1
                                   : 0;
            selectAllText = false;
        }
        else if (key.code == sf::Keyboard::Key::Escape)
        {
            focusedField = -1;
            selectAllText = false;
        }
    }
}

int main()
{
    try
    {
        loadData();

        sf::Font font;
        if (!font.openFromFile("C:/Windows/Fonts/arial.ttf") &&
            !font.openFromFile("C:/Windows/Fonts/segoeui.ttf"))
            throw std::runtime_error(
                "Could not load a system font from C:/Windows/Fonts.");

        sf::RenderWindow window(sf::VideoMode({WindowWidth, WindowHeight}),
                                "Seat Reservation GUI");
        window.setFramerateLimit(60);
        const sf::View activeView = window.getDefaultView();
        window.setView(activeView);
        const auto cursorEpoch = std::chrono::steady_clock::now();

        while (window.isOpen())
        {
            const auto elapsed =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - cursorEpoch);
            cursorVisible = (elapsed.count() % 1000) < 500;
            while (const auto event = window.pollEvent())
            {
                if (event->is<sf::Event::Closed>())
                {
                    window.close();
                }
                else if (const auto *mouse =
                             event->getIf<sf::Event::MouseButtonPressed>())
                {
                    if (mouse->button == sf::Mouse::Button::Left)
                        handleMouseClick(window, activeView, mouse->position);
                }
                else if (const auto *mouse =
                             event->getIf<sf::Event::MouseMoved>())
                {
                    pointerWorld =
                        mapMousePosition(window, mouse->position, activeView);
                    pointerKnown = true;
                }
                else if (const auto *wheel =
                             event->getIf<sf::Event::MouseWheelScrolled>())
                {
                    const sf::Vector2f worldPosition =
                        mapMousePosition(window, wheel->position, activeView);
                    pointerWorld = worldPosition;
                    pointerKnown = true;
                    if (activePage == Page::Admin &&
                        inside(worldPosition.x, worldPosition.y,
                               418.f, 197.f, 414.f, 465.f))
                    {
                        adminLogScroll += wheel->delta > 0.f ? -3 : 3;
                        const int maxScroll = std::max(
                            0, static_cast<int>(adminLogPreviews.size()) - 14);
                        adminLogScroll =
                            std::clamp(adminLogScroll, 0, maxScroll);
                    }
                }
                else if (const auto *typed = event->getIf<sf::Event::TextEntered>())
                {
                    handleTextEntered(typed->unicode);
                }
                else if (const auto *key = event->getIf<sf::Event::KeyPressed>())
                {
                    handleKeyPressed(*key);
                }
            }
            draw(window, font);
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << "Seat Reservation GUI error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
