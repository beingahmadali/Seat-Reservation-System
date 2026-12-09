/*
 * File: file_io.h
 * Project: Multi-Domain Seat Reservation System
 * Author: Muhammad Ahmad Ali (2601616)
 * Description: File loading, saving, logging, dynamic grid memory, and exception-safe I/O.
 */

#ifndef FILE_IO_H
#define FILE_IO_H

#include "types.h"

#include <string>

Seat **allocateSeatGrid(int rows, int cols);
int freeSeatGrid(Seat **&grid, int rows);

void loadSchedules(const std::string &filePath,
                   Schedule schedules[],
                   int &scheduleCount);

void loadBookings(const std::string &filePath,
                  Booking bookings[],
                  int &bookingCount,
                  Schedule schedules[],
                  int scheduleCount);

void logEvent(const std::string &logPath,
              const std::string &tag,
              const std::string &message);

#endif
