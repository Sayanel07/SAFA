#include "JsonStruct.h"
#include "JsonParser.h"
#include <cstring>
#include <sstream>

double JsonData::get_value_as_double()
{
    if (jsonDataType != JsonDataType::NUMBER)
        throw JsonTypeException(std::string("expected NUMBER got ") + json_data_type_name(jsonDataType));
    double val;
    memcpy(&val, value.data(), sizeof(double));
    return val;
}

bool JsonData::get_value_as_bool()
{
    if (jsonDataType != JsonDataType::BOOL)
        throw JsonTypeException(std::string("expected BOOL got ") + json_data_type_name(jsonDataType)); 
    return static_cast<bool>(value[0]);
}

std::string JsonData::get_value_as_string()
{
    if (jsonDataType != JsonDataType::STRING)
        throw JsonTypeException(std::string("expected STRING got ") + json_data_type_name(jsonDataType));
    std::string val = std::string(value.begin(), value.end());
    return val;
}

void JsonData::parse_binary(std::istream& _stream)
{
    uint64_t magicNumber = 0;
    _stream.read(reinterpret_cast<char*>(&magicNumber), sizeof(magicNumber));
    if (!_stream)
        throw JsonBinaryException("Truncated stream reading magic number");
    if (magicNumber != 0x9F3A7C1E5B2D8046)
        throw JsonBinaryException("Invalid binary magic number");

    uint8_t typeRaw = 0;
    _stream.read(reinterpret_cast<char*>(&typeRaw), 1);
    if (!_stream)
        throw JsonBinaryException("Truncated stream reading data type");
    jsonDataType = static_cast<JsonDataType>(typeRaw);

    switch (jsonDataType)
    {
    case JsonDataType::ARRAY:
    {
        uint32_t childrenNumber = 0;
        _stream.read(reinterpret_cast<char*>(&childrenNumber), sizeof(childrenNumber));
        if (!_stream)
            throw JsonBinaryException("Truncated stream reading ARRAY size");


        if (childrenNumber > 0) {
            std::vector<uint64_t> serializedSizes(childrenNumber);
            _stream.read(reinterpret_cast<char*>(serializedSizes.data()), sizeof(uint64_t) * childrenNumber);
            if (!_stream)
                throw JsonBinaryException("Truncated stream reading ARRAY child sizes");
        }

        childrenArray.clear();
        childrenArray.resize(childrenNumber);
        for (JsonData& child : childrenArray) {
            child.parse_binary(_stream);
        }
        break;
    }

    case JsonDataType::OBJECT:
    {
        uint32_t childrenNumber = 0;
        _stream.read(reinterpret_cast<char*>(&childrenNumber), sizeof(childrenNumber));
        if (!_stream)
            throw JsonBinaryException("Truncated stream reading OBJECT size");

        std::vector<uint32_t> keySizes(childrenNumber);
        std::vector<uint64_t> serializedSizes(childrenNumber);
        if (childrenNumber > 0) {
            _stream.read(reinterpret_cast<char*>(keySizes.data()), sizeof(uint32_t) * childrenNumber);
            if (!_stream)
                throw JsonBinaryException("Truncated stream reading OBJECT key sizes");
            _stream.read(reinterpret_cast<char*>(serializedSizes.data()), sizeof(uint64_t) * childrenNumber);
            if (!_stream)
                throw JsonBinaryException("Truncated stream reading OBJECT value sizes");
        }

        std::vector<std::string> keys(childrenNumber);
        for (size_t i = 0; i < childrenNumber; ++i) {
            keys[i].resize(keySizes[i]);
            if (keySizes[i] > 0) {
                _stream.read(keys[i].data(), keySizes[i]);
                if (!_stream)
                    throw JsonBinaryException("Truncated stream reading OBJECT key");
            }
        }

        childrenObject.clear();
        childrenObject.reserve(childrenNumber);
        for (size_t i = 0; i < childrenNumber; ++i) {
            JsonData child;
            child.parse_binary(_stream);
            childrenObject.emplace(std::move(keys[i]), std::move(child));
        }
        break;
    }

    case JsonDataType::BOOL:
        value.resize(sizeof(uint8_t));
        _stream.read(value.data(), sizeof(uint8_t));
        if (!_stream)
            throw JsonBinaryException("Truncated stream reading BOOL value");
        break;
    case JsonDataType::NULL_VAL:
        break;

    case JsonDataType::NUMBER:
        value.resize(sizeof(double));
        _stream.read(value.data(), sizeof(double));
        if (!_stream)
            throw JsonBinaryException("Truncated stream reading NUMBER value");
        break;
    case JsonDataType::STRING:
    {
        uint32_t stringSize = 0;
        _stream.read(reinterpret_cast<char*>(&stringSize), sizeof(stringSize));
        if (!_stream)
            throw JsonBinaryException("Truncated stream reading STRING size");

        value.resize(stringSize);
        if (stringSize > 0) {
            _stream.read(value.data(), stringSize);
            if (!_stream)
                throw JsonBinaryException("Truncated stream reading STRING value");
        }
        break;
    }

    default:
        throw JsonBinaryException("Unknown binary data type: " + std::to_string(typeRaw));
    }
}

void JsonData::serialize_binary(std::ostream& _stream)
{
    uint64_t magicNumber = 0x9F3A7C1E5B2D8046;
    _stream.write(reinterpret_cast<const char*>(&magicNumber), sizeof(magicNumber));

    uint8_t typeRaw = static_cast<uint8_t>(jsonDataType);
    _stream.write(reinterpret_cast<const char*>(&typeRaw), 1);

    switch (jsonDataType)
    {
    case JsonDataType::ARRAY:
    {
        uint32_t childrenNumber = static_cast<uint32_t>(childrenArray.size());
        _stream.write(reinterpret_cast<const char*>(&childrenNumber), sizeof(childrenNumber));

        std::vector<std::string> childrenData(childrenNumber);
        for (size_t i = 0; i < childrenNumber; ++i) {
            std::ostringstream oss(std::ios::binary);
            childrenArray[i].serialize_binary(oss);
            childrenData[i] = std::move(oss).str();
        }

        for (std::string& data : childrenData) {
            uint64_t size = data.size();
            _stream.write(reinterpret_cast<const char*>(&size), sizeof(size));
        }

        for (std::string& data : childrenData) {
            _stream.write(data.data(), static_cast<std::streamsize>(data.size()));
        }
        break;
    }

    case JsonDataType::OBJECT:
    {
        uint32_t childrenNumber = static_cast<uint32_t>(childrenObject.size());
        _stream.write(reinterpret_cast<const char*>(&childrenNumber), sizeof(childrenNumber));

        std::vector<std::string> keys(childrenNumber);
        std::vector<std::string> childrenData(childrenNumber);

        size_t idx = 0;
        for (auto& [key, val] : childrenObject) {
            keys[idx] = key;
            std::ostringstream oss(std::ios::binary);
            val.serialize_binary(oss);
            childrenData[idx] = std::move(oss).str();
            idx++;
        }

        for (std::string& key : keys) {
            uint32_t keySize = static_cast<uint32_t>(key.size());
            _stream.write(reinterpret_cast<const char*>(&keySize), sizeof(keySize));
        }

        for (std::string& data : childrenData) {
            uint64_t size = data.size();
            _stream.write(reinterpret_cast<const char*>(&size), sizeof(size));
        }

        for (std::string& key : keys) {
            _stream.write(key.data(), static_cast<std::streamsize>(key.size()));
        }

        for (std::string& data : childrenData) {
            _stream.write(data.data(), static_cast<std::streamsize>(data.size()));
        }
        break;
    }

    case JsonDataType::STRING:
    {
        uint32_t stringSize = static_cast<uint32_t>(value.size());
        _stream.write(reinterpret_cast<const char*>(&stringSize), sizeof(stringSize));
        if (!value.empty())
            _stream.write(value.data(), static_cast<std::streamsize>(value.size()));
        break;
    }

    case JsonDataType::NUMBER:
    case JsonDataType::BOOL:
        if (!value.empty())
            _stream.write(value.data(), static_cast<std::streamsize>(value.size()));
        break;

    case JsonDataType::NULL_VAL:
        break;

    default:
        break;
    }

    if (!_stream)
        throw JsonBinaryException("Failed to write to output stream");
}

JsonData JsonData::create_json_data_from_stream(std::istream& _istream)
{
    JsonParser parser;
    return parser.extract_json_from_stream(_istream);
}

std::string JsonData::json_data_type_name(JsonDataType _dataType)
{
    switch (_dataType) {
        case JsonDataType::STRING:   
            return "STRING";
        case JsonDataType::NUMBER:  
            return "NUMBER";
        case JsonDataType::BOOL:     
            return "BOOL";
        case JsonDataType::ARRAY:    
            return "ARRAY";
        case JsonDataType::OBJECT:   
            return "OBJECT";
        case JsonDataType::NULL_VAL: 
            return "NULL_VAL";
    }
    return "UNKNOWN";
}
