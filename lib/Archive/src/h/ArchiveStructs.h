#pragma once
#include <stdint.h>
#include <fstream>

namespace safa {

#pragma pack(push, 1)
struct ArchiveHeader {
    uint16_t magicNumber = 0;
    uint16_t headerSize = 0;
    uint16_t nbrOfFile = 0;
    uint32_t namesSize = 0;
    uint64_t offsetToTable = 0;
    uint32_t fileInfoSize = 0;
};

struct FileInfo {
    uint64_t fileOffset = 0;
    uint64_t fileSize = 0;
    uint64_t uncompressedFileSize = 0;
    uint32_t checksum = 0;
    uint16_t nameSize = 0;
    uint8_t compression = 0;
};
#pragma pack(pop)

enum Compression : uint8_t
{
    NONE = 0,
    DEFLATE = 1
};

struct DeflateResult {
    uint64_t written_size = 0;
    uint32_t crc = 0;
};

struct File
{
    std::string name = "";
    FileInfo info = {};
};

struct iStreamWrap
{
    iStreamWrap(std::istream* _input) {
        input = _input;
        start = input->tellg();
    }
        
    ~iStreamWrap() {
        input->seekg(start);
    }
        
    std::streampos start = 0;
    std::istream* input = nullptr;
};
        
struct oStreamWrap
{
    oStreamWrap(std::ostream* _output) {
        output = _output;
        start = output->tellp();
    }
        
    ~oStreamWrap() {
        output->seekp(start);
    }
        
    std::streampos start = 0;
    std::ostream* output = nullptr;
};
    
}
