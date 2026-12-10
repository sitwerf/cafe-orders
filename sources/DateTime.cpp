#include "DateTime.h"

#include <ctime>
#include <iomanip>
#include <sstream>

std::string getCurrentDateTime()
{
    const std::time_t now = std::time(nullptr);
    const std::tm* localTime = std::localtime(&now);

    std::ostringstream result;
    result << std::put_time(localTime, "%d.%m.%Y %H:%M:%S");

    return result.str();
}

std::string getCurrentDateTimeForFile()
{
    const std::time_t now = std::time(nullptr);
    const std::tm* localTime = std::localtime(&now);

    std::ostringstream result;
    result << std::put_time(localTime, "%Y%m%d_%H%M%S");

    return result.str();
}