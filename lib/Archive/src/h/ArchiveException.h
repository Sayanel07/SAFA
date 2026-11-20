#pragma once
#include <stdexcept>

namespace  safa {
    
class StreamRangeError : public std::range_error
{
public:
    StreamRangeError(const std::string& _msg, uint64_t _available, uint64_t _needed) 
    : std::range_error(_msg), needed(_needed), available(_available) {}
    
    uint64_t needed;
    uint64_t available;
};

class OutputStreamRangeError : public std::range_error
{
public:
    OutputStreamRangeError(const std::string& _msg, uint64_t _available, uint64_t _needed) : std::range_error(_msg), available(_available), needed(_needed) {}
    
    uint64_t available;
    uint64_t needed;
};

class StreamUnexpectedEnd : public std::runtime_error {
public :
    StreamUnexpectedEnd(const std::string& _msg) : std::runtime_error(_msg) {}
};

class WrongValueError : public std::runtime_error
{
public:
    WrongValueError(const std::string& _msg, int64_t _actual, int64_t _goal) 
    : std::runtime_error(_msg), actual(_actual), goal(_goal) {}
    
    int64_t actual;
    int64_t goal;
};

class WrongMagicNumber : public WrongValueError
{
public:
    WrongMagicNumber(const std::string& _msg, int64_t _actual, int64_t _goal) : WrongValueError(_msg, _actual, _goal) {}
};

class WrongHeaderSize : public WrongValueError
{
public:
    WrongHeaderSize(const std::string& _msg, int64_t _actual, int64_t _goal) : WrongValueError(_msg, _actual, _goal) {}
};

class WrongCRC32 : public WrongValueError
{
public:
    WrongCRC32(const std::string& _msg, int64_t _actual, int64_t _goal) : WrongValueError(_msg, _actual, _goal) {}
};

class InvalidStream : public std::runtime_error
{
public:
    InvalidStream(const std::string& _msg) : std::runtime_error(_msg) {}
};

class FileInfoNotFound : public std::runtime_error
{
public:
    FileInfoNotFound(const std::string& _msg, const std::string& _filePath) : std::runtime_error(_msg), filePath(_filePath) {}
    
    std::string filePath;
};

class UnknownCompression : public std::runtime_error
{
public:
    UnknownCompression(const std::string& _msg, uint8_t _compression) : std::runtime_error(_msg), compression(_compression) {}
    
    uint8_t compression;
};

class ZlibError : public std::runtime_error {
public:
    ZlibError(const std::string& _msg, int _result) : std::runtime_error(_msg),result(_result) {}
    
    int result;
};

class DeflateInitFailed : public ZlibError
{
public:
    DeflateInitFailed(const std::string& _msg, int _result) : ZlibError(_msg,_result) {}
    
};

class DeflateFailed : public ZlibError
{
public:
    DeflateFailed(const std::string& _msg, int _result) : ZlibError(_msg,_result) {}
};

class InflateInitFailed : public ZlibError
{
public:
    InflateInitFailed(const std::string& _msg, int _result) : ZlibError(_msg,_result) {}
};

class InflateFailed : public ZlibError
{
public:
    InflateFailed(const std::string& _msg, int _result) : ZlibError(_msg,_result) {}
};
    
}
