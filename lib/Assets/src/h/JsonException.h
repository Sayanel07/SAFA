#pragma once
#include <stdexcept>
#include <string>

class JsonBinaryException : public std::runtime_error
{
public:
    JsonBinaryException(const std::string& msg);
};

class JsonParseException : public std::runtime_error
{
public:
    JsonParseException(const std::string& msg);
};

class JsonTypeException : public std::logic_error
{
public:
    JsonTypeException(const std::string& msg);
};

class JsonBufferException : public std::out_of_range
{
public:
    JsonBufferException(const std::string& msg);
};