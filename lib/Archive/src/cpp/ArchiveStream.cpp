#include "ArchiveStream.h"

#include "Archive.h"
#include "ArchiveException.h"
#include "ArchiveUtil.h"

using namespace safa;

size_t ArchiveStream::read(char* _out, size_t _size)
{
    // Calculate starting pos inside the archive file
    uint64_t startPos = m_file.info.fileOffset + m_cursorPos;
    
    // Check if the read goes out of the file and contains it inside the file
    int64_t diff = static_cast<int64_t>(m_cursorPos + _size) - static_cast<int64_t>(m_file.info.uncompressedFileSize);
    if (diff > 0)
        _size -= diff;
    if (_size == 0)
        return _size;
    
    // Wrap the stream so at the end of the function the cursor will be at the same pos as at the start
    iStreamWrap s(m_stream);
    
    // Go at the actual pos inside the archive file
    m_stream->seekg(static_cast<int64_t>(startPos));
    
    // Read differently depending on the compression
    switch (m_file.info.compression)
    {
    case DEFLATE :
        inflate_to_raw(*m_stream, _out, static_cast<uint32_t>(_size));
        break;
    case NONE :
        stream_copy_to_raw(*m_stream, _size, _out);
        break;
    default:
        throw UnknownCompression("Unknow compression method.", m_file.info.compression);
    }
    m_cursorPos += _size;
    
    return _size;
}

void ArchiveStream::set_cursor(size_t _pos) {
    // Set cursor between 0 and fileSize
    m_cursorPos = std::min(_pos, m_file.info.fileSize - 1);
}

size_t ArchiveStream::get_cursor() const {
    return m_cursorPos;
}
