#pragma once
#include <string>
#include <vector>

#include "ArchiveStructs.h"

#define BUF_SIZE 1024uLL
#define MAGIC_NUMBER 0x4235

namespace safa {

std::string to_string(safa::Compression _compression);

std::streampos stream_size(std::istream& _file);

safa::DeflateResult deflate(std::istream& _input, size_t _input_size, std::ostream& _output);

uint32_t inflate(std::istream& _input, size_t _compressed_input_size, std::ostream& _output);

uint32_t stream_copy(std::istream& _input, size_t _input_size, std::ostream& _output);

void stream_move(std::iostream& _input, std::streampos _src, std::streampos _dest, size_t _input_size);
void stream_move(std::istream& _input, std::ostream& _output, std::streampos _src, std::streampos _dest, size_t _input_size);

void stream_copy_to_raw(std::istream& _input, size_t _input_size, char* _output);

uint32_t inflate_to_raw(std::istream& _input, size_t _compressed_input_size,  std::vector<char>& _output);
uint32_t inflate_to_raw(std::istream& _input, char* _output, uint32_t _output_size);

}
