#include "../h/TestExtraction.h"

#include <filesystem>

#include "Archive.h"
#include "os.h"

#define ASSETS_DIRECTORY "../../demo/data/"

void test_extraction() {
    safa::Archive archive;
    // Load our input stream being a file named archive_test.safa
    std::ifstream stream(ASSETS_DIRECTORY"archive_test.safa", std::ios::binary | std::ios::in);
    
    if (!stream.is_open()) throw std::runtime_error(" Could not open file");
    
    // Put the information relative to the archive in the archive class we just created
    archive.load(stream);
    
    // Get the infos loaded just before and put them in a vector
    std::vector<safa::File> fileInfos = archive.get_files_info();
    uint32_t fileInfosSize = fileInfos.size();
    
    // Prepare our ouput streams to be filled with extracted data
    std::vector<std::ofstream> outputStream;
    outputStream.resize(fileInfosSize);
    
    // Create our directory where the extracted file will be
    create_directory(ASSETS_DIRECTORY"archive_test");

    for (uint32_t i = 0; i < fileInfosSize; i++)
    {
        safa::File& info = fileInfos[i];
        // Set up an output stream with the same file name but inside our directory
        outputStream[i] = std::ofstream(std::filesystem::path(ASSETS_DIRECTORY"archive_test") / get_file_name(info.name), std::ios::binary | std::ios::out);
    }
    // Extract every file of the archive and put the data inside our ouput streams
    archive.extract(outputStream);
    // After that our files are extracted and now in the archive_test directory

    archive.close();
    stream.close();
}

