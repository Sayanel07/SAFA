#pragma once
#include <vector>
#include <unordered_map>
#include <string>
#include <fstream>
#include <memory>
#include "JsonException.h"

enum JsonTokenType
{
    VAL,
    LEFT_SQUARE_BRACKET = '[',
    RIGHT_SQUARE_BRACKET = ']',
    LEFT_BRACKET = '{',
    RIGHT_BRACKET = '}',
    STRING_DELIMITOR = '"',
    COMMA_DELIMITOR = ',',
    KEY_VALUE_DELIMITOR = ':'
};

struct JsonToken
{
    std::string value = "";
    JsonTokenType tokenType;
};

enum class JsonDataType : uint8_t
{
    STRING,
    NUMBER,
    BOOL,
    ARRAY,
    OBJECT,
    NULL_VAL
};

struct JsonData
{
    JsonDataType jsonDataType;

    std::unordered_map<std::string, JsonData> childrenObject;
    std::vector<JsonData> childrenArray;
    std::vector<char> value;

    double get_value_as_double();
    bool get_value_as_bool();
    std::string get_value_as_string();

    void parse_binary(std::istream& _stream);
    void serialize_binary(std::ostream& _stream);
    
    static JsonData create_json_data_from_stream(std::istream& _istream);
    static std::string json_data_type_name(JsonDataType _dataType);
};