#include "JsonException.h"

JsonBinaryException::JsonBinaryException(const std::string& msg): std::runtime_error(msg) {}

JsonParseException::JsonParseException(const std::string& msg) : std::runtime_error(msg) {}

JsonTypeException::JsonTypeException(const std::string& msg) : std::logic_error(msg) {}

JsonBufferException::JsonBufferException(const std::string& msg) : std::out_of_range(msg) {}