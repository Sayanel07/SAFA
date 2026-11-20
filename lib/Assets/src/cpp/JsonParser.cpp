#include "JsonParser.h"

#include <iostream>
#include <regex>

JsonParser::JsonParser()
{
    m_chunk.resize(m_chunkSize);
}

JsonData JsonParser::extract_json_from_stream(std::istream& _istream)
{
    m_istream = &_istream;
    m_isInString = false;
    m_escapeNextChar = false;
    m_data = JsonData();
    m_tokens.clear();

    consume();

    if (m_gCount == 0)
        throw JsonParseException("Empty JSON input");

    while (true)
    {
        char c = peek();
        process_char(c);
        if (m_gCount != m_chunkSize && m_chunkLocalIndex == m_gCount)
            break;
    }


    compute_data_from_tokens();
    
    return m_data;
}

void JsonParser::process_char(char _c)
{
    switch (_c)
    {
    case JsonTokenType::LEFT_BRACKET:
    case JsonTokenType::LEFT_SQUARE_BRACKET:
    case JsonTokenType::RIGHT_BRACKET:
    case JsonTokenType::RIGHT_SQUARE_BRACKET:
    case JsonTokenType::COMMA_DELIMITOR:
    case JsonTokenType::STRING_DELIMITOR:
    case JsonTokenType::KEY_VALUE_DELIMITOR:
        push_key_token(_c, static_cast<JsonTokenType>(_c));
        break;
    
    default:
        if (_c == ' ' && !m_isInString)
            break;
        else if (_c == '\t' && !m_isInString)
            break;
        else if (_c == '\n' && !m_isInString)
            break;
        else if (_c == '\r' && !m_isInString)
            break;


        if (m_tokens.empty() || m_tokens.back().tokenType != JsonTokenType::VAL)
        {
            m_tokens.push_back({});
            m_tokens.back().tokenType = JsonTokenType::VAL;
        }
        m_tokens.back().value.push_back(_c);

        if (!m_escapeNextChar && _c == '\\')
            m_escapeNextChar = true;
        else
            m_escapeNextChar = false;
            
        break;
    }
    
    consume();
}

void JsonParser::push_key_token(char _c, JsonTokenType _jsonTokenType)
{
    if (m_escapeNextChar && _c == '"' && m_isInString)
    {
        m_tokens.back().value.push_back(_c);
        m_escapeNextChar = false;
        return;
    }
    else if (m_isInString && _c != '"')
    {
        m_tokens.back().value.push_back(_c);
        m_escapeNextChar = false;
        return;
    }
    else if (_c == '"')
    {
        m_isInString = !m_isInString;
    }
    
    m_tokens.push_back({});
    m_tokens.back().tokenType = _jsonTokenType;
    m_tokens.back().value.push_back(_c);

    if (m_isInString && m_tokens.back().tokenType == JsonTokenType::STRING_DELIMITOR)
    {
        m_tokens.push_back({});
        m_tokens.back().tokenType = JsonTokenType::VAL;
    }
}

void JsonParser::consume()
{
    m_chunkLocalIndex++;
    if (m_chunkLocalIndex >= m_gCount)
        read_chunk();
    m_currentChar = m_chunk[m_chunkLocalIndex];    
}

char JsonParser::peek()
{
    return m_currentChar;
}

void JsonParser::read_chunk()
{
    m_istream->read(m_chunk.data(),m_chunkSize);
    m_gCount = m_istream->gcount();
    m_chunkLocalIndex = 0;
}

void JsonParser::compute_data_from_tokens()
{
    if (m_tokens.size() == 0)
        return;

    m_tokenIndex = 0;
    JsonToken& token = peek_token();

   parse_main(token, m_data);

    if (m_tokenIndex != m_tokens.size())
        throw JsonParseException("couldn't parse all tokens");

    m_tokens.clear();
}

void JsonParser::parse_main(const JsonToken &_token, JsonData &_data)
{
     switch (_token.tokenType)
    {
    case JsonTokenType::LEFT_BRACKET:
        parse_object(_token, _data);
        break;
    case JsonTokenType::LEFT_SQUARE_BRACKET:
        parse_array(_token, _data);
        break;
    case JsonTokenType::STRING_DELIMITOR:
    case JsonTokenType::VAL:
        parse_value(_token, _data);
        break;
    default:
        throw JsonParseException("Wrong token expected");
    }
}

void JsonParser::parse_object(const JsonToken& _token, JsonData& _data)
{
    if (_token.tokenType != JsonTokenType::LEFT_BRACKET)
        throw JsonParseException("Wrong token expected");

    _data.jsonDataType = JsonDataType::OBJECT;
    consume_token(JsonTokenType::LEFT_BRACKET);


    JsonToken& directEndToken = peek_token();
    if (directEndToken.tokenType == JsonTokenType::RIGHT_BRACKET)
    {
        consume_token(JsonTokenType::RIGHT_BRACKET);
        return;
    }

    while (true)
    {
        consume_token(JsonTokenType::STRING_DELIMITOR);
        JsonToken& keyToken = peek_token();
        consume_token(JsonTokenType::VAL);
        consume_token(JsonTokenType::STRING_DELIMITOR);

        consume_token(JsonTokenType::KEY_VALUE_DELIMITOR);

        JsonData value;
        JsonToken& valueToken = peek_token();
        parse_main(valueToken,value);

        _data.childrenObject.emplace(keyToken.value,value);

        JsonToken& endToken = peek_token();
        if (endToken.tokenType == JsonTokenType::COMMA_DELIMITOR)
        {
            consume_token(JsonTokenType::COMMA_DELIMITOR);
        }
        else if (endToken.tokenType == JsonTokenType::RIGHT_BRACKET)
        {
            consume_token(JsonTokenType::RIGHT_BRACKET);
            break;
        }
        else
        {
            throw JsonParseException("Wrong token expected");
        }
    }
}

void JsonParser::parse_array(const JsonToken& _token, JsonData& _data)
{
    if (_token.tokenType != JsonTokenType::LEFT_SQUARE_BRACKET)
        throw JsonParseException("Wrong token expected");

    _data.jsonDataType = JsonDataType::ARRAY;
    consume_token(JsonTokenType::LEFT_SQUARE_BRACKET);

    JsonToken& token = peek_token();
    if (token.tokenType == JsonTokenType::RIGHT_SQUARE_BRACKET)
    {
        consume_token(JsonTokenType::RIGHT_SQUARE_BRACKET);
        return;
    }

    while (true)
    {
        token = peek_token();
        JsonData data;
        
        parse_main(token,data);

        _data.childrenArray.push_back(data);

        token = peek_token();

        if (token.tokenType == JsonTokenType::COMMA_DELIMITOR)
        {
            consume_token(JsonTokenType::COMMA_DELIMITOR);
        }
        else if (token.tokenType == JsonTokenType::RIGHT_SQUARE_BRACKET)
        {
            consume_token(JsonTokenType::RIGHT_SQUARE_BRACKET);
            break;
        }
        else
        {
            throw JsonParseException("Wrong token expected");
        }
    }
}

void JsonParser::parse_value(const JsonToken& _token, JsonData& _data)
{
    if (_token.tokenType == JsonTokenType::STRING_DELIMITOR)
    {
        _data.jsonDataType = JsonDataType::STRING;
        consume_token(JsonTokenType::STRING_DELIMITOR);
        JsonToken& token = peek_token();
        if (token.tokenType == JsonTokenType::VAL)
        {
            _data.value.resize(token.value.size());
            memcpy(_data.value.data(),token.value.data(),token.value.size());
            consume_token(JsonTokenType::VAL);
        }
        consume_token(JsonTokenType::STRING_DELIMITOR);
    }
    else if (_token.value == "null")
    {
        _data.jsonDataType = JsonDataType::NULL_VAL;
        consume_token(JsonTokenType::VAL);
    }
    else if (_token.value == "true")
    {
        _data.jsonDataType = JsonDataType::BOOL;
        _data.value.push_back(true);
        consume_token(JsonTokenType::VAL);
    }
    else if (_token.value == "false")
    {
        _data.jsonDataType = JsonDataType::BOOL;
        _data.value.push_back(false);
        consume_token(JsonTokenType::VAL);
    }
    else
    {
        _data.jsonDataType = JsonDataType::NUMBER;
        _data.value.resize(8);
        double value = parse_number(_token.value);
        memcpy(_data.value.data(),&value,sizeof(double));
        consume_token(JsonTokenType::VAL);
    }
}

double JsonParser::parse_number(const std::string &s)
{
    static const std::regex re(R"(-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)");

    if (!std::regex_match(s, re))   
        throw JsonParseException("Invalid JSON number literal: '" + s + "'");

    try
    {
        return std::stod(s);        
    }
    catch (const std::out_of_range&)
    {
        throw JsonParseException("JSON number out of range: '" + s + "'");
    }
}

void JsonParser::consume_token(JsonTokenType _jsonTokenType)
{
    if (peek_token().tokenType != _jsonTokenType)
        throw JsonParseException("Wrong token expected");
    m_tokenIndex++;
}

JsonToken &JsonParser::peek_token()
{
    if (m_tokenIndex >= m_tokens.size())
        throw JsonBufferException("Tried to peek out of range token");
    return m_tokens[m_tokenIndex];
}
