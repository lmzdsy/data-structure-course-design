#include "ParkingTypes.h"

#include <cctype>
#include <cstdio>

namespace parking {

Vehicle::Vehicle()
    : gate('N'), level('W'), slotId(0), requestMinute(0), entryMinute(0) {
    plate[0] = '\0';
}

ParkingConfig::ParkingConfig()
    : northGroundCapacity(8),
      southGroundCapacity(8),
      undergroundCapacity(12),
      waitingLaneCapacity(8),
      freeMinutes(15),
      groundHourlyFeeFen(600),
      undergroundHourlyFeeFen(400) {}

void copyText(char* destination, int destinationSize, const char* source) {
    if (destination == nullptr || destinationSize <= 0) {
        return;
    }
    if (source == nullptr) {
        destination[0] = '\0';
        return;
    }

    int i = 0;
    while (i < destinationSize - 1 && source[i] != '\0') {
        destination[i] = source[i];
        ++i;
    }
    destination[i] = '\0';
}

bool normalizePlate(const char* source, char* destination, int destinationSize) {
    if (source == nullptr || destination == nullptr || destinationSize <= 1) {
        return false;
    }

    int sourceIndex = 0;
    int destinationIndex = 0;
    while (source[sourceIndex] != '\0' &&
           source[sourceIndex] != '\n' &&
           source[sourceIndex] != '\r') {
        unsigned char ch = static_cast<unsigned char>(source[sourceIndex]);
        if (ch == ' ' || ch == '\t') {
            ++sourceIndex;
            continue;
        }
        if (!std::isalnum(ch)) {
            return false;
        }
        if (destinationIndex >= destinationSize - 1) {
            return false;
        }
        destination[destinationIndex] = static_cast<char>(std::toupper(ch));
        ++destinationIndex;
        ++sourceIndex;
    }
    destination[destinationIndex] = '\0';
    return isValidPlate(destination);
}

bool isValidPlate(const char* plate) {
    if (plate == nullptr) {
        return false;
    }

    const int length = static_cast<int>(std::strlen(plate));
    if (length < 5 || length > 12) {
        return false;
    }

    for (int i = 0; i < length; ++i) {
        unsigned char ch = static_cast<unsigned char>(plate[i]);
        if (!std::isalnum(ch) || std::islower(ch)) {
            return false;
        }
    }
    return true;
}

void formatClock(int minuteOfDay, char* buffer, int bufferSize) {
    if (buffer == nullptr || bufferSize <= 0) {
        return;
    }
    minuteOfDay %= 24 * 60;
    if (minuteOfDay < 0) {
        minuteOfDay += 24 * 60;
    }
    std::snprintf(buffer, bufferSize, "%02d:%02d", minuteOfDay / 60, minuteOfDay % 60);
}

}  // namespace parking

