#pragma once
#include "JsonStruct.h"

class JsonParser
{
public:
    JsonParser();
    JsonData extract_json_from_stream(std::istream& _istream);

private:
    void process_char(char _c);
    void push_key_token(char _c, JsonTokenType _jsonTokenType);

    void consume();
    char peek();
    
    void read_chunk();

    void compute_data_from_tokens();
    void parse_main(const JsonToken& _token, JsonData& _data);
    void parse_object(const JsonToken& _token, JsonData& _data);
    void parse_array(const JsonToken& _token, JsonData& _data);
    void parse_value(const JsonToken& _token, JsonData& _data);
    double parse_number(const std::string& s);

    void consume_token(JsonTokenType _jsonTokenType);
    JsonToken& peek_token();

private:
    std::istream* m_istream = nullptr;

    std::vector<char> m_chunk;
    int m_chunkSize = 64;
    int m_chunkLocalIndex = 0;
    int m_gCount = 0;

    char m_currentChar = -1;
    bool m_isInString = false;
    bool m_escapeNextChar = false;

    std::vector<JsonToken> m_tokens;
    int m_tokenIndex = 0;

public:
    JsonData m_data;
};