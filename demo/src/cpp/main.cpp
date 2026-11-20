#include <Archive.h>
#include <iostream>

#include "../h/TestCompression.h"
#include "../h/TestExtraction.h"

using namespace safa;

int main(int argc, char** argv)
{
    try {
        test_compression();
    }
    catch (...) {
        std::cerr << "Compression test didn't work.";
    }
    try {
        test_extraction();
    }
    catch (...) {
        std::cerr << "Extraction test didn't work.";
    }

    // std::ifstream jsonIfstream(pathOffset + "demo/data/test.json");
    // JsonData json = JsonData::create_json_data_from_stream(jsonIfstream);
    // std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    // json.serialize_binary(ss);
    // JsonData j2;
    // j2.parse_binary(ss);
    return 0;
}
