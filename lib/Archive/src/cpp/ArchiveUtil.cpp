#include "ArchiveUtil.h"

#include <fstream>
#include <ostream>
#include <zlib.h>

#include "ArchiveException.h"

using namespace safa;

std::string safa::to_string(Compression _compression) {
    switch (_compression) {
    case NONE:
        return "none";
    case DEFLATE:
        return "deflate";
    default:
        throw UnknownCompression("Unknown compression type.", _compression);
    }
}

std::streampos safa::stream_size(std::istream& _file) {
    std::streampos start = _file.tellg();
    _file.seekg(0, std::ios::end);
    std::streampos fsize = _file.tellg() - start;
    _file.seekg(start);
    return fsize;
}

DeflateResult safa::deflate(std::istream& _input, size_t _input_size, std::ostream& _output) {
    char in[BUF_SIZE];
    char out[BUF_SIZE];
    
    z_stream zs = {};
    int r = deflateInit(&zs, Z_BEST_COMPRESSION);
    if (r != Z_OK) {
        deflateEnd(&zs);
            throw DeflateInitFailed("deflateInit failed", r);
    }
    
    uint32_t crc = crc32(0L, Z_NULL, 0);
    size_t remaining = _input_size;
    size_t written = 0;
    int32_t ret = 0;
    
    while (ret != Z_STREAM_END)
    {
        size_t to_read = std::min(remaining, BUF_SIZE);
        _input.read(in, static_cast<std::streamsize>(to_read));
        uint64_t available = _input.gcount();
        if (available != to_read) {
            deflateEnd(&zs);
            throw StreamRangeError("Unexpected end of input file", available, to_read);
        }
        remaining -= to_read;
        
        crc = crc32(crc, reinterpret_cast<Bytef*>(in), static_cast<uint32_t>(to_read));
        
        zs.next_in = reinterpret_cast<Bytef*>(in);
        zs.avail_in = static_cast<uint32_t>(to_read);
        int flush = (remaining == 0) ? Z_FINISH : Z_NO_FLUSH; // We do that so the footer is written only at end of file
        
        do {
            zs.next_out = reinterpret_cast<Bytef*>(out);
            zs.avail_out = BUF_SIZE;
            ret = deflate(&zs, flush);
           if (ret < 0 && ret != Z_BUF_ERROR) {
                deflateEnd(&zs);
                throw DeflateFailed("deflate failed", ret);
            }

            size_t have = BUF_SIZE - zs.avail_out;
            _output.write(out, static_cast<uint32_t>(have));
            written += have;
        } while (zs.avail_out == 0);
    } 
    
    deflateEnd(&zs);
    
    return {written, crc};
}

uint32_t safa::inflate(std::istream& _input, size_t _compressed_input_size, std::ostream& _output) {

    char in[BUF_SIZE];
    char out[BUF_SIZE];
    
    z_stream zs = {};
    int r = inflateInit(&zs);
    if (r != Z_OK) {
        inflateEnd(&zs);
        throw InflateInitFailed("inflateInit failed", r);
    }
    
    uint32_t crc = crc32(0L, Z_NULL, 0);
    size_t remaining = _compressed_input_size;
    int32_t ret = 0;
    
    while (ret != Z_STREAM_END) // When zlib arrive at the end of the stream (footer) stop
    {
        // Means data is corrupted because we are not at the end but there is no data remaining 
        if (remaining == 0)  {
            inflateEnd(&zs);
            throw StreamUnexpectedEnd("Truncated compressed data");
        }

        size_t to_read = std::min(remaining, BUF_SIZE);
        _input.read(in, static_cast<std::streamsize>(to_read));
        uint64_t available = _input.gcount();
        if (available != to_read) {
            inflateEnd(&zs);
            throw StreamRangeError("Unexpected end of archive", available, to_read);
        }
        remaining -= to_read;

        zs.next_in = reinterpret_cast<Bytef*>(in);
        zs.avail_in = static_cast<uint32_t>(to_read);

        do {
            zs.next_out = reinterpret_cast<Bytef*>(out);
            zs.avail_out = BUF_SIZE;
            ret = inflate(&zs, Z_NO_FLUSH);
            if (ret < 0 && ret != Z_BUF_ERROR) {
                inflateEnd(&zs);
                throw InflateFailed("Corrupted compressed data", ret);
            }

            size_t have = BUF_SIZE - zs.avail_out;
            _output.write(out, static_cast<std::streamsize>(have));
            crc = crc32(crc, reinterpret_cast<Bytef*>(out), static_cast<uint32_t>(have));
        } while (zs.avail_out == 0); // while buffer out not is entirely used in a loop
    }
    
    inflateEnd(&zs);
    
    return crc;
}

uint32_t safa::stream_copy(std::istream& _input, size_t _input_size, std::ostream& _output) {
    char trans[BUF_SIZE];
    
    uint32_t crc = crc32(0L, Z_NULL, 0);
    while (_input_size > 0) {
        size_t to_read = std::min(_input_size, BUF_SIZE);
        _input.read(trans, static_cast<int64_t>(to_read));
        
        uint64_t available = _input.gcount();
        if (available != to_read)
            throw StreamRangeError("Unexpected end of archive", available, to_read);
        
        crc = crc32(crc, reinterpret_cast<Bytef*>(trans), static_cast<uint32_t>(to_read));
        _output.write(trans, static_cast<int64_t>(to_read));
        _input_size -= to_read;
    }
    return crc;
}

void safa::stream_copy_to_raw(std::istream& _input, size_t _input_size, char* _output) {
    char* basePointer = _output;
    
    while (_input_size > 0) {
        size_t to_read = std::min(_input_size, BUF_SIZE);
        _input.read(basePointer, static_cast<int64_t>(to_read));
        
        uint64_t available = _input.gcount();
        if (available != to_read)
            throw StreamRangeError("Unexpected end of archive", available, to_read);
        
        _input_size -= to_read;
        basePointer += to_read;
    }
}

void safa::stream_move(std::iostream& _input, std::streampos _src, std::streampos _dest, size_t _input_size) {
    char trans[BUF_SIZE];
    
    while (_input_size > 0) {
        uint64_t to_read = std::min(_input_size, BUF_SIZE);
        _input.seekg(_src);
        _input.read(trans, static_cast<int64_t>(to_read));
        
        uint64_t available = _input.gcount();
        if (available != to_read)
            throw StreamRangeError("Unexpected end of archive", available, to_read);
        
        _input.seekp(_dest);
        _input.write(trans, static_cast<int64_t>(to_read));
        _input_size -= static_cast<int64_t>(to_read);
        _src += static_cast<int64_t>(to_read);
        _dest += static_cast<int64_t>(to_read);
    }
}

void safa::stream_move(std::istream& _input, std::ostream& _output, std::streampos _src, std::streampos _dest, size_t _input_size) {
    char trans[BUF_SIZE];
    
    while (_input_size > 0) {
        uint64_t to_read = std::min(_input_size, BUF_SIZE);
        _input.seekg(_src);
        _input.read(trans, static_cast<int64_t>(to_read));
        
        uint64_t available = _input.gcount();
        if (available != to_read)
            throw StreamRangeError("Unexpected end of archive", available, to_read);
        
        _output.seekp(_dest);
        _output.write(trans, static_cast<int64_t>(to_read));
        _input_size -= to_read;
        _src += static_cast<int64_t>(to_read);
        _dest += static_cast<int64_t>(to_read);
    }
}

uint32_t safa::inflate_to_raw(std::istream& _input, size_t _compressed_input_size, std::vector<char>& _output)
{
    char in[BUF_SIZE];
    char out[BUF_SIZE];
    
    z_stream zs = {};
    int r = inflateInit(&zs);
    if (r != Z_OK) {
        inflateEnd(&zs);
        throw InflateInitFailed("inflateInit failed", r);
    }
    
    size_t remaining = _compressed_input_size;
    int32_t ret = 0;
    _output.reserve(_compressed_input_size);
    
    while (ret != Z_STREAM_END) // When zlib arrive at the end of the stream (footer) stop
    {
        // Means data is corrupted because we are not at the end but there is no data remaining 
        if (remaining == 0)  {
            inflateEnd(&zs);
            throw StreamUnexpectedEnd("Truncated compressed data");
        }

        size_t to_read = std::min(remaining, BUF_SIZE);
        _input.read(in, static_cast<std::streamsize>(to_read));
        uint64_t available = _input.gcount();
        if (available != to_read) {
            inflateEnd(&zs);
            throw StreamRangeError("Unexpected end of archive", available, to_read);
        }
        remaining -= to_read;

        zs.next_in = reinterpret_cast<Bytef*>(in);
        zs.avail_in = static_cast<uint32_t>(to_read);

        do {
            zs.next_out = reinterpret_cast<Bytef*>(out);
            zs.avail_out = BUF_SIZE;
            ret = inflate(&zs, Z_NO_FLUSH);
            if (ret < 0 && ret != Z_BUF_ERROR) {
                inflateEnd(&zs);
                throw InflateFailed("Corrupted compressed data", r);
            }

            size_t have = BUF_SIZE - zs.avail_out;
            size_t size = _output.size();
            _output.resize(size + have);
            char* basePointer = _output.data() + size;
            std::memcpy(basePointer, out, have);
        } while (zs.avail_out == 0); // while buffer out not is entirely used in a loop
    }
    
    inflateEnd(&zs);
    _output.shrink_to_fit();
    
    return crc32(0, reinterpret_cast<Bytef*>(_output.data()), static_cast<uint32_t>(_output.size()));
}

uint32_t safa::inflate_to_raw(std::istream& _input, char* _output, uint32_t _output_size) {
    char in[BUF_SIZE];
    char out[BUF_SIZE];
    
    z_stream zs = {};
    int r = inflateInit(&zs);
    if (r != Z_OK) {
        inflateEnd(&zs);
        throw InflateInitFailed("inflateInit failed", r);
    }
    
    size_t remainingIn = stream_size(_input);
    size_t remainingOut = _output_size;
    char* basePointer = _output;
    
    while (remainingOut > 0) // When zlib arrive at the end of the stream (footer) stop
    {
        // Means data is corrupted because we are not at the end but there is no data remaining 
        if (remainingIn == 0)  {
            inflateEnd(&zs);
            throw StreamUnexpectedEnd("Truncated compressed data");
        }

        size_t to_read = std::min(remainingIn, BUF_SIZE);
        _input.read(in, static_cast<std::streamsize>(to_read));
        uint64_t available = _input.gcount();
        if (available != to_read) {
            inflateEnd(&zs);
            throw StreamRangeError("Unexpected end of archive", available, to_read);
        }
        remainingIn -= to_read;

        zs.next_in = reinterpret_cast<Bytef*>(in);
        zs.avail_in = static_cast<uint32_t>(to_read);

        do {
            zs.next_out = reinterpret_cast<Bytef*>(out);
            zs.avail_out = BUF_SIZE;
            int32_t ret = inflate(&zs, Z_NO_FLUSH);
            if (ret < 0 && ret != Z_BUF_ERROR) {
                inflateEnd(&zs);
                throw InflateFailed("Corrupted compressed data", ret);
            }

            size_t have = std::min(remainingOut,BUF_SIZE - zs.avail_out);
            remainingOut -= have;
            std::memcpy(basePointer, out, have);
            basePointer += have;
        } while (zs.avail_out == 0 && remainingOut > 0); // while buffer out not is entirely used in a loop
    }
    
    inflateEnd(&zs);
    
    return crc32(0, reinterpret_cast<Bytef*>(_output), _output_size);
}
