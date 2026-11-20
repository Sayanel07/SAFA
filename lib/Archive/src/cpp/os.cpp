#include "os.h"

#include <filesystem>

std::string get_file_name(const std::string& _path, bool _extension) {
    std::string name = std::filesystem::path(_path).filename().string();
    if (!_extension) name = name.substr(0, name.find_last_of('.'));
    return name;
}

std::string get_extension(const std::string& _path, const std::string& _unknow) {
    std::string extension = std::filesystem::path(_path).extension().string();
    if (extension.empty()) return _unknow;
    return extension.substr(1);
}

std::string get_absolute_path(const std::string& _path) {
    return std::filesystem::absolute(_path).generic_string();
}

std::string get_file_in_directory(const std::string& path, const std::string& file) {
    std::filesystem::path directoryPath(path);
    for (const auto& entry : std::filesystem::recursive_directory_iterator(directoryPath, std::filesystem::directory_options::skip_permission_denied)) {
        if (std::filesystem::is_regular_file(entry) && entry.path().filename() == file) {
            std::string result = entry.path().string();
            return entry.path().string();
        }
    }
    return "";
}

std::vector<std::string> get_files_in_directory(const std::string& _directoryPath) {
    std::vector<std::string> files;
    std::filesystem::path directoryPath(_directoryPath);

    for (const auto& entry : std::filesystem::recursive_directory_iterator(directoryPath, std::filesystem::directory_options::skip_permission_denied)) {
        if (std::filesystem::is_regular_file(entry))
            files.push_back(entry.path().string());
    }

    return files;
}

bool file_exist(const std::string& _filePath) {
    return std::filesystem::exists(_filePath);
}

bool directory_exist(const std::string& _directoryPath) {
    return std::filesystem::is_directory(_directoryPath);
}

void create_directory(const std::string& _directoryPath) {
    std::filesystem::create_directories(_directoryPath);
}

void copy_directory(const std::string& _directorySrc, const std::string& _directoryDest) {
    std::filesystem::copy(_directorySrc, _directoryDest, std::filesystem::copy_options::recursive);
}