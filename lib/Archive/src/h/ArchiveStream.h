#pragma once
#include "ArchiveStructs.h"

namespace safa {
    
class ArchiveStream
{
public:
    ArchiveStream(const ArchiveStream& _other) = default;
    
    ArchiveStream& operator=(const ArchiveStream& _other) = default;
    
    size_t read(char* _out, size_t _size);
    void set_cursor(size_t _pos);
    size_t get_cursor() const;
    
    ~ArchiveStream() = default;
private:
    ArchiveStream() = default;
    
    size_t m_cursorPos = 0;
    File m_file = {};
    std::istream* m_stream = nullptr;
    
    friend class Archive;
};
    
}
