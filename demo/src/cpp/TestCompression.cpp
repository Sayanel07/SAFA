#include "../h/TestCompression.h"

#include "Archive.h"

#define ASSETS_DIRECTORY "../../demo/data/"

void test_compression() {
    safa::Archive archive;
    // Prepare our ouput stream for a file named archive_test.safa
    std::ofstream result(ASSETS_DIRECTORY"archive_test.safa", std::ios::binary | std::ios::out);    

    // Set up our files to be added to the archive 
    std::ifstream testFile(ASSETS_DIRECTORY"test_file.txt", std::ios::binary| std::ios::in);
    if(!testFile.is_open()) throw std::runtime_error(" Could not open file");
    std::ifstream testImg(ASSETS_DIRECTORY"test_img.bmp", std::ios::binary| std::ios::in);
    if(!testImg.is_open()) throw std::runtime_error(" Could not open file");
    
    // Add them to the archive with the same name and compression if we want
    archive.add_file(ASSETS_DIRECTORY"test_file.txt", testFile, safa::NONE);
    archive.add_file(ASSETS_DIRECTORY"test_img.bmp", testImg, safa::DEFLATE);
    
    // Commit those changes in our ouput stream creating at the same time the archive file
    archive.commit(result);
    archive.close();

    result.close();
}
