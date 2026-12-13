#pragma once
#include <ctime>
#include <string>

std::string getCurrentDateTime(std::time_t time = std::time(nullptr));
std::string formatShiftId(std::time_t time);
