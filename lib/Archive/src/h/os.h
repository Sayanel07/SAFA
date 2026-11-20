#pragma once

#include <string>
#include <vector>

std::string get_file_name(const std::string& _path, bool _extension = true);

std::string get_extension(const std::string& _path, const std::string& _unknow = "");

std::string get_absolute_path(const std::string& _path);

std::string get_file_in_directory(const std::string& path, const std::string& file);

std::vector<std::string> get_files_in_directory(const std::string& _directoryPath);

bool file_exist(const std::string& _filePath);

bool directory_exist(const std::string& _directoryPath);

void create_directory(const std::string& _directoryPath);

void copy_directory(const std::string& _directorySrc, const std::string& _directoryDest);
