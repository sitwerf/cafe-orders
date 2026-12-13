#pragma once
#include <filesystem>
#include <fstream>

template <class Write>
bool saveText(const std::filesystem::path& target, Write write) {
    std::error_code error;
    auto staging = target;
    for (unsigned i = 0; ; ++i) {
        staging = target.string() + ".saving-" + std::to_string(i);
        if (std::filesystem::create_directory(staging, error)) break;
        if (error && error != std::errc::file_exists) return false;
    }
    const auto pending = staging / "content";
    std::ofstream file(pending);
    if (file) write(file);
    file.close();
    if (file) std::filesystem::rename(pending, target, error);
    const bool saved = file && !error;
    std::filesystem::remove(pending, error);
    std::filesystem::remove(staging, error);
    return saved;
}
