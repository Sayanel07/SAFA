#pragma once
#include <string>
#include <unordered_set>
#include <vector>

#include "ArchiveStream.h"
#include "ArchiveUtil.h"

namespace safa {

class Archive
{
public:
    void load(std::istream& _input);
    
    std::istream* get_input() const;
    
    std::vector<File> get_files_info() const;
    File get_file_info(const std::string& _filePath) const;
    ArchiveStream get_stream(const std::string& _filePath) const;
    uint16_t get_nbr_of_files() const;
    uint16_t get_nbr_of_new_files() const;
    uint16_t get_nbr_of_removed_files() const;
    uint32_t get_nbr_of_total_files() const;
    
    void add_file(const std::string& _filePath, std::istream& _stream, Compression _compression = NONE);
    void remove_file(const std::string& _filePath);
    
    void commit(std::ostream& _output);
    void extract_file(const std::string& _filePath, std::ostream& _out);
    void extract(std::vector<std::ofstream>& _output);
    
    void close();
private:
    struct NewFile
    {
        std::string name = "";
        std::istream* input = nullptr;
        Compression _compression = NONE;
    };
    
    std::istream* m_input = nullptr;
    std::vector<File> m_fileInfoTable = {};
    std::vector<NewFile> m_newFiles = {};
    std::unordered_set<uint16_t> m_toBeRemoved = {};
};

}
