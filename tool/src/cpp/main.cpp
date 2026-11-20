#include <filesystem>
#include <iostream>

#include <array>

#include "Archive.h"
#include "os.h"


#define COLS 6uLL 

using namespace safa;

struct Command
{
    std::vector<std::string> names;
    void(*function)(const std::vector<std::string>&);
};

struct FileStruct {
    std::string name;
    std::ifstream stream;
    Compression compression;
};

void print_row(const std::string _row[COLS], const bool _isRightAlign[COLS], const size_t _width[COLS]) {
    for (size_t c = 0; c < COLS; c++) 
        std::cout << (_isRightAlign[c] ? std::right : std::left) << std::setw(static_cast<int>(_width[c])) << _row[c] << "  ";
    std::cout << '\n';
}

void print_command(const std::string _names, const std::string _description, const std::string _usage) {
    std::cout << _names << " :" << "\n";
    std::cout << "  "<<_description << '\n';
    std::cout << "  Usage : " << _usage << '\n' << '\n';
}

bool fill_with_path(const std::string& _fileName, const std::string& _next, std::vector<FileStruct>& _out) {
    Compression compression = NONE;
    
    bool r = _next.rfind("--compressType", 0) == 0;
    if (r) {
        std::string strCompression = _next.substr(_next.find('=') + 1);
        
        if (strCompression == "deflate")
            compression = DEFLATE;
        else if (strCompression == "none")
            compression = NONE;
        else {
            std::cerr << "Unknown compression type : " + strCompression + "." << '\n';
            throw;
        }
    }
        
    if (directory_exist(_fileName)) {
        std::vector<std::string> files = get_files_in_directory(_fileName);
        for (std::string& file : files) {
            std::ifstream s(file, std::ios::binary | std::ios::in);
            if (!s.is_open()){
                std::cerr << "File could not be opened : " + file << '\n';
                throw;
            }
            _out.push_back({file,std::move(s), compression});
        }
    }
    else {
        std::ifstream s(_fileName, std::ios::binary | std::ios::in);
        if (!s.is_open()) {
            std::cerr << "File could not be opened : " + _fileName << '\n';
            throw;
        }
        _out.push_back({_fileName,std::move(s), compression});
    }
    return r;
}

void helpCommand(const std::vector<std::string>& _arguments)
{
    std::string compressNames = "--compress,-c.";
    std::string compressDescription = "Make an archive with multiple files and/or directories.";
    std::string compressStructure = "\"Path to the .exe\" command_name  [repertory and name of archive]  [directory / file 1] {--compressType=\"type_of_compression\"}"
                                    " ... [directory / file n] {--compressType=\"type_of_compression\"}";
    
    std::string extractNames = "--extract,-e.";
    std::string extractDescription = "Extract all files contained in the archive in a directory named after the archive.";
    std::string extractStructure = "\"Path to the .exe\" command_name  [repertory and name of archive]";
    
    std::string listNames = "--list, -l.";
    std::string listDescription = "List all the files contained in the archive and their properties.";
    std::string listStructure = "\"Path to the .exe\" command_name  [repertory and name of archive]";
    
    std::string appendNames = "--append, -a.";
    std::string appendDescription = "Add a file or directory to an existing archive. ";
    std::string appendStructure = "\"Path to the .exe\" command_name  [repertory and name of archive]  [directory / file] {--compressType=\"type_of_compression\"}" ;
    
    std::string helpNames = "--help, -h.";
    std::string helpDescription = "Print a description of all commands or only one if specified. ";
    std::string helpStructure = "\"Path to the .exe\" command_name {command_name_requested}" ;
    
    if (_arguments.empty()) {
        print_command(helpNames, helpDescription, helpStructure);
        print_command(compressNames, compressDescription, compressStructure);
        print_command(extractNames, extractDescription, extractStructure);
        print_command(listNames, listDescription, listStructure);
        print_command(appendNames, appendDescription, appendStructure);
        return;
    }
    
    std::string compressDetailedDescription = compressDescription +
    "For each argument a compression method can be linked and used when creating the archive. "
    "When taking a directory as input the files inside will all be compressed using the method linked or none if not defined.";
    
    std::string extractDetailedDescription = extractDescription + " The archive should be a .safa.";
    
    std::string listDetailedDescription = listDescription + " The archive should be a .safa.";
    
    std::string appendDetailedDescription = appendDescription +
    "When taking a directory as input the files inside will all be compressed using the method linked or none if not defined."
    " The archive should be a .safa.";
    
    const std::string& str = _arguments[0];
    if (str == "--compress" || str == "-c") {
        print_command(compressNames, compressDetailedDescription, compressStructure);
    }
    else if (str == "--extract" || str == "-e") {
        print_command(extractNames, extractDescription, extractStructure);
    }
    else if (str == "--list" || str == "-l") {
        print_command(listNames, listDescription, listStructure);
    }
    else if (str == "--append" || str == "-a") {
        print_command(appendNames, appendDetailedDescription, appendStructure);
    }
    else {
        print_command(helpNames, helpDescription, helpStructure);
        print_command(compressNames, compressDescription, compressStructure);
        print_command(extractNames, extractDescription, extractStructure);
        print_command(listNames, listDescription, listStructure);
        print_command(appendNames, appendDescription, appendStructure);
    }
}

void compressCommand(const std::vector<std::string>& _arguments)
{
    if (_arguments.size() < 2) {
        helpCommand({"--compress"});
        return;
    }
    
    Archive archive;
    std::ofstream result(_arguments[0] + ".safa", std::ios::binary | std::ios::out);
    
    std::vector<FileStruct> inputStreams;
    
    uint32_t i = 1;
    for (;i + 1 < _arguments.size(); i++) {
        if (fill_with_path(_arguments[i], _arguments[i + 1],inputStreams))
            i++;
    }
    
    if (i < _arguments.size())
        fill_with_path(_arguments[i],"", inputStreams);
    
    for (FileStruct& file : inputStreams)
        archive.add_file(file.name, file.stream, file.compression);
    
    archive.commit(result);
    archive.close();
}

void extractCommand(const std::vector<std::string>& _arguments)
{
    if (_arguments.empty()) {
        helpCommand({"--extract"});
        return;
    }
    
    if (get_extension(_arguments[0]) != "safa") {
        helpCommand({"--extract"});
        return;
    }
    
    Archive archive;
    std::ifstream stream(_arguments[0], std::ios::binary | std::ios::in);
    
    if (!stream.is_open()) {
        std::cerr << "File could not be opened : " + _arguments[0] << '\n';
        return;
    }
    
    std::string archiveName = get_file_name(_arguments[0], false);
    
    archive.load(stream);
    
    std::vector<File> fileInfos = archive.get_files_info();
    uint32_t fileInfosSize = fileInfos.size();
    
    std::vector<std::ofstream> outputStream;
    outputStream.resize(fileInfosSize);
    
    for (uint32_t i = 0; i < fileInfosSize; i++)
    {
        File& info = fileInfos[i];
        
        std::string name = get_file_name(info.name);
        std::string directory_Path = info.name.substr(0, info.name.rfind(name));
        create_directory(std::filesystem::path(archiveName) / directory_Path);
        
        outputStream[i] = std::ofstream(std::filesystem::path(archiveName) / info.name, std::ios::binary | std::ios::out);
    }
    archive.extract(outputStream);
    
    archive.close();
}

void listCommand(const std::vector<std::string>& _arguments)
{
    if (_arguments.empty()) {
        helpCommand({"--list"});
        return;
    }
    
    Archive archive;
    
    if (get_extension(_arguments[0]) != "safa") {
        helpCommand({"--list"});
        return;
    }
    
    std::ifstream stream(_arguments[0], std::ios::binary | std::ios::in);
    
    if (!stream.is_open()) {
        std::cerr << "File could not be opened : " + _arguments[0] << '\n';
        return;
    }
    
    archive.load(stream);
    
    std::vector<File> fileInfos = archive.get_files_info();
    uint32_t size = fileInfos.size();

    std::string headers[COLS] = {"Name", "Size", "Uncompressed", "Offset", "Checksum", "Compression"};
    bool rightAlign[COLS] = {false, true, true, true, true, false};

    std::vector<std::array<std::string, COLS>> rows;
    rows.resize(size);

    for (uint32_t i = 0; i < size; i++) {
        const File& file = fileInfos[i];
        rows[i] = {
            file.name,
            std::to_string(file.info.fileSize),
            std::to_string(file.info.uncompressedFileSize),
            std::to_string(file.info.fileOffset),
            std::to_string(file.info.checksum),
            to_string(static_cast<Compression>(file.info.compression))
        };
    }
    
    size_t widths[COLS];
    for (uint32_t c = 0; c < COLS; c++)
        widths[c] = headers[c].size();
    
    for (const std::array<std::string, COLS>& row : rows)
        for (size_t c = 0; c < COLS; c++)
            widths[c] = std::max(widths[c], row[c].size());

    print_row(headers, rightAlign, widths);
    
    // Because we have a separator of 2 space we need 2 - by column
    size_t total = 2uLL * (COLS - 1);
    for (size_t w : widths) 
        total += w;
    std::cout << std::string(total, '-') << '\n';

    for (const std::array<std::string, COLS>& row : rows)
        print_row(row.data(), rightAlign, widths);
    
    archive.close();
}

void appendCommand(const std::vector<std::string>& _arguments)
{
    if (_arguments.size() < 2) {
        helpCommand({"--append"});
        return;
    }
    
    if (get_extension(_arguments[0]) != "safa") {
        helpCommand({"--append"});
        return;
    }
    
    Archive archive;
    std::fstream stream(_arguments[0], std::ios::binary | std::ios::in | std::ios::out);
    
    if (!stream.is_open()) {
        std::cerr << "File could not be opened : " + _arguments[0] << '\n';
        return;
    }
    
    archive.load(stream);
    
    std::vector<FileStruct> filesStruct;
    
    std::string fileName = _arguments[1];

    std::string next = _arguments.size() < 3 ? "" : _arguments[2];
    fill_with_path(fileName, next, filesStruct);
    
    for (FileStruct& file : filesStruct)
        archive.add_file(file.name, file.stream, file.compression);
    
    stream.clear();
    stream.seekg(0);
    stream.seekp(0);
    
    archive.commit(stream);
    
    archive.close();
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        helpCommand({});
        return 0;
    }
    
    const Command commandList[5] = {{{"--help", "-h"}, helpCommand},
                                    {{"--compress", "-c"}, compressCommand},
                                    {{"--extract", "-e"}, extractCommand},
                                    {{"--list", "-l"}, listCommand},
                                    {{"--append", "-a"}, appendCommand},};
    
    std::string str_command = argv[1];
    
    const Command* actualCommand = nullptr;
    for (const Command& command : commandList) {
        for (const std::string& name : command.names) {
            if (name == str_command)
                actualCommand = &command;
        }
    }
    
    if (actualCommand == nullptr) {
        helpCommand({});
        return 0;
    }
    
    std::vector<std::string> arguments;
    arguments.reserve( argc - 2);
    for (int32_t i = 2; i < argc; i++) {
        arguments.emplace_back(argv[i]);
    }
    
    actualCommand->function(arguments);

    return 0;
}
