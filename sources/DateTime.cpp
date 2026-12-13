#include "DateTime.h"
#include <ctime>
#include <iomanip>
#include <sstream>

namespace {
std::string formatTime(std::time_t time, const char* format) {
    std::ostringstream result;
    result << std::put_time(std::localtime(&time), format);
    return result.str();
}
}

std::string getCurrentDateTime(std::time_t time) { return formatTime(time, "%d.%m.%Y %H:%M:%S"); }
std::string formatShiftId(std::time_t time) { return formatTime(time, "%Y%m%d_%H%M%S"); }
