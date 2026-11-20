#include "Archive.h"

#include <fstream>
#include <ostream>

#include "ArchiveException.h"

using namespace safa;

void Archive::load(std::istream& _input) {
    close();
    
    // Load data about the stream to be read
    m_input = &_input;
    
    ArchiveHeader archiveHeader;
    _input.read(reinterpret_cast<char*>(&archiveHeader), sizeof(ArchiveHeader));
    
    size_t read = _input.gcount();
    if(read < sizeof(ArchiveHeader))
        throw StreamRangeError("could not read base header", read, sizeof(ArchiveHeader));
    
    if (archiveHeader.magicNumber != MAGIC_NUMBER)
        throw WrongMagicNumber("magic number doesn't correspond", archiveHeader.magicNumber, MAGIC_NUMBER);
    
    if (archiveHeader.headerSize != sizeof(ArchiveHeader))
        throw WrongHeaderSize("size of header doesn't correspond", archiveHeader.headerSize, sizeof(ArchiveHeader));
    
    // Prepare the container for the file info table
    std::vector<char> filesData;
    filesData.resize(archiveHeader.namesSize + archiveHeader.nbrOfFile * sizeof(FileInfo));
    std::vector<char> fileNames;
    fileNames.resize(archiveHeader.namesSize);
    std::vector<FileInfo> fileInfos;
    fileInfos.resize(archiveHeader.nbrOfFile);
    
    _input.seekg(static_cast<int64_t>(archiveHeader.offsetToTable));
    _input.read(filesData.data(), static_cast<int64_t>(archiveHeader.namesSize + archiveHeader.nbrOfFile * sizeof(FileInfo)));
    
    read = _input.gcount();
    if(read < archiveHeader.namesSize + archiveHeader.nbrOfFile * sizeof(FileInfo))
        throw StreamRangeError("Could not read file info table.", read, archiveHeader.namesSize + archiveHeader.nbrOfFile * sizeof(FileInfo));

    // Separate the raw data in 2 vector : one for names and on for infos
    std::memmove(fileNames.data(), filesData.data(), archiveHeader.namesSize);
    std::memmove(fileInfos.data(), &filesData[archiveHeader.namesSize], archiveHeader.nbrOfFile * sizeof(FileInfo)); 

    size_t nameOffset = 0;
    m_fileInfoTable.resize(archiveHeader.nbrOfFile);
    
    // Make the file structure to be store in the archive class
    for (size_t i = 0; i < fileInfos.size(); i++)
    {
        const FileInfo& fileInfo = fileInfos[i]; 

        std::string name = std::string(fileNames.begin() + static_cast<int64_t>(nameOffset), fileNames.begin() + static_cast<int64_t>(nameOffset) + fileInfo.nameSize);
        nameOffset += fileInfo.nameSize;
        
        m_fileInfoTable[i] = {name, fileInfo};
    }
}

std::istream* Archive::get_input() const {
    return m_input;
}

std::vector<File> Archive::get_files_info() const {
    return m_fileInfoTable;
}

File Archive::get_file_info(const std::string& _filePath) const {
    for (const File& m_fileInfo : m_fileInfoTable)
    {
        if (_filePath == m_fileInfo.name)
            return m_fileInfo;
    }
    throw FileInfoNotFound("Could not find file info.", _filePath);
}

void Archive::extract_file(const std::string& _filePath, std::ostream& _out) {
    if (m_input == nullptr)
        throw InvalidStream("Input stream is not defined");
    
    File fileInfo = get_file_info(_filePath);
    
    // Seek start of the file inside the archive file
    m_input->seekg(static_cast<int64_t>(fileInfo.info.fileOffset));
    
    uint32_t crc;
    switch(fileInfo.info.compression)
    {
    case DEFLATE :
        crc = inflate(*m_input, fileInfo.info.fileSize, _out);
        break;
    case NONE :
        crc = stream_copy(*m_input, fileInfo.info.fileSize, _out);
        break;
    default:
        throw UnknownCompression("Unknow compression method.", fileInfo.info.compression);
    }
    if (crc != fileInfo.info.checksum)
        throw WrongCRC32("CRC32 are different.", crc, fileInfo.info.checksum);
}

void Archive::remove_file(const std::string& _filePath) {
    uint16_t target = static_cast<uint16_t>(m_fileInfoTable.size());
    for (uint16_t i = 0 ; i < m_fileInfoTable.size(); ++i)
    {
        if (_filePath == m_fileInfoTable[i].name) {
            target = i;
            break;
        }
    }
    if (target == m_fileInfoTable.size())
        throw FileInfoNotFound("Could not find file.", _filePath);
    
    // Skip if already removed
    if (m_toBeRemoved.find(target) != m_toBeRemoved.end())
        return;
    
    m_toBeRemoved.emplace(target);
}

void Archive::add_file(const std::string& _filePath, std::istream& _stream, Compression _compression) {
    m_newFiles.push_back({_filePath, &_stream, _compression});
}

void Archive::commit(std::ostream& _out) {
    // Prepare easy data to be put at the start of the archive file
    ArchiveHeader archiveHeader;
    archiveHeader.magicNumber = MAGIC_NUMBER;
    archiveHeader.headerSize = sizeof(ArchiveHeader);
    archiveHeader.nbrOfFile = static_cast<uint16_t>(get_nbr_of_total_files());
    archiveHeader.fileInfoSize = sizeof(FileInfo);
    archiveHeader.namesSize = 0;
    archiveHeader.offsetToTable = 0;

    // Conserve start of stream
    std::streampos start = _out.tellp();

    _out.write(reinterpret_cast<char*>(&archiveHeader), sizeof(ArchiveHeader));

    std::vector<FileInfo> archiveTable;
    std::vector<char> fileNames;
    
    std::streampos offset = _out.tellp();
    
    // Add all file already present inside the original archive
    for (uint16_t i = 0; i < m_fileInfoTable.size(); i++) {
        if (m_toBeRemoved.find(i) != m_toBeRemoved.end())
            continue;
        
        File fileInfo = m_fileInfoTable[i];
        
        archiveHeader.namesSize += fileInfo.name.size();
        fileNames.insert(fileNames.end(),fileInfo.name.begin(),fileInfo.name.end());
        
        m_input->seekg(static_cast<int64_t>(fileInfo.info.fileOffset));

        if (_out.rdbuf() == m_input->rdbuf()) {
            stream_move(*m_input, _out, static_cast<int64_t>(fileInfo.info.fileOffset), static_cast<int64_t>(offset), fileInfo.info.fileSize); // single fstream same in and out
        } 
        else {
            m_input->seekg(static_cast<int64_t>(fileInfo.info.fileOffset));
            stream_copy(*m_input, fileInfo.info.fileSize, _out); // normal path
        }
        
        fileInfo.info.fileOffset = offset;
        offset += static_cast<int64_t>(fileInfo.info.fileSize);
        
        archiveTable.push_back(fileInfo.info);
    }
    m_toBeRemoved.clear();
    
    // Take the newly added file and create a fileInfo structure and add the raw data to the output stream
    for (auto& [fileName,stream, compression] : m_newFiles)
    {
        archiveHeader.namesSize += fileName.size();
        fileNames.insert(fileNames.end(),fileName.begin(),fileName.end());

        FileInfo fileInfo;
        fileInfo.nameSize = static_cast<uint16_t>(fileName.size());
        fileInfo.checksum = 0;
        fileInfo.compression = compression;
        fileInfo.fileSize = 0;
        fileInfo.fileOffset = offset;
        
        size_t size = stream_size(*stream);
        
        fileInfo.uncompressedFileSize = size;
        
        // Check which compression should be used
        switch(compression)
        {
        case DEFLATE :
        {
            DeflateResult deflate_result = deflate(*stream, size, _out);
            fileInfo.checksum = deflate_result.crc;
            fileInfo.fileSize = deflate_result.written_size;
            break;
        }
        case NONE :
            fileInfo.checksum = stream_copy(*stream, size, _out);
            fileInfo.fileSize = size;
            break;
        default:
            throw UnknownCompression("Unknow compression method.", compression);
        }
        
        offset += static_cast<int64_t>(fileInfo.fileSize);

        archiveTable.push_back(fileInfo);
    }
    m_newFiles.clear();

    archiveHeader.offsetToTable = static_cast<uint64_t>(_out.tellp());

    // Write file info table starting with the names and then the file infos
    _out.write(fileNames.data(), static_cast<int64_t>(fileNames.size()));
    _out.write(reinterpret_cast<char*>(archiveTable.data()), static_cast<int64_t>(sizeof(FileInfo) * archiveTable.size()));
    
    // Rewrite the offsetToTable at the start of output stream
    _out.seekp(start);
    _out.write(reinterpret_cast<char*>(&archiveHeader), sizeof(ArchiveHeader));
}

void Archive::extract(std::vector<std::ofstream>& _output) {
    if (m_input == nullptr)
        throw InvalidStream("Input stream is not defined");
    
    if (_output.size() != m_fileInfoTable.size())
        throw OutputStreamRangeError("Output stream number is not equal to file available.", _output.size(), m_fileInfoTable.size());
    
    // Go to start of files
    m_input->seekg(sizeof(ArchiveHeader));
    
    // Put a file in each of the output stream feed by the user
    for (uint32_t i = 0; i < m_fileInfoTable.size(); i++)
    {
        const FileInfo& file = m_fileInfoTable[i].info;
        uint32_t crc;
        switch(file.compression)
        {
        case DEFLATE :
            crc = inflate(*m_input, file.fileSize, _output[i]);
            break;
        case NONE :
            crc = stream_copy(*m_input, file.fileSize, _output[i]);
            break;
        default:
            throw UnknownCompression("Unknow compression method.", file.compression);
        }
        
        if (crc != file.checksum)
            throw WrongCRC32("CRC32 are different.", crc, file.checksum);
    }
}

void Archive::close()
{
    // Reset the archive class data
    m_input = nullptr;
    m_fileInfoTable.clear();
    m_newFiles.clear();
    m_toBeRemoved.clear();
}

uint16_t Archive::get_nbr_of_files() const {
    return static_cast<uint16_t>(m_fileInfoTable.size());
}

uint16_t Archive::get_nbr_of_new_files() const {
    return static_cast<uint16_t>(m_newFiles.size());
}

uint16_t Archive::get_nbr_of_removed_files() const {
    return static_cast<uint16_t>(m_toBeRemoved.size());
}

uint32_t Archive::get_nbr_of_total_files() const {
    return static_cast<uint16_t>(m_fileInfoTable.size() - m_toBeRemoved.size() + m_newFiles.size());
}

ArchiveStream Archive::get_stream(const std::string& _filePath) const
{
    if (m_input == nullptr)
        throw InvalidStream("Input stream is not defined");
    
    // Create a stream to be used to read a file inside the archive
    File info = get_file_info(_filePath);
    ArchiveStream stream;
    stream.m_file = info;
    stream.m_stream = m_input;
    return stream;
}
