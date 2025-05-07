/******************************************************************************
 * Copyright (c) Synamedia Limited 2023
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *****************************************************************************/
#include <ctime>
#include <stdio.h>
#include <unistd.h>

#include "FsUtils.h"

#include "logger.h"
#include "zlib.h"

/*
 **************************************************************************
 * List of Definitions
 **************************************************************************
 */
/**
 * @brief CL_ZLIB_CHUNK_SIZE, defines Chunk Size to be used for ZLIB.
 */
#define CL_ZLIB_CHUNK_SIZE (16 * 1024)

/**
 * @brief CL_FILE_READ_MODE_FLAG, defines Mode value for File Read.
 */
#define CL_FILE_READ_MODE_FLAG "rb"

/**
 * @brief CL_FILE_WRITE_MODE_FLAG, defines Mode value for File Write.
 */
#define CL_FILE_WRITE_MODE_FLAG "wb"

#define windowBits 15

#define GZIP_ENCODING 16

/*
 **************************************************************************
 * List of Definitions
 **************************************************************************
 */
/**
 * @brief eCL_ZLIB_Compress_Lvl, defines list of ZLIB Compression Levels supported.
 *        ZLIB supports compression levels from -1 to 9.
 *        0 - No Compression, whereas 9 - Max Compression.
 *       -1 - Default ZLIB Compression Level, compromise of compression, speed(equal to level 6).
 */
typedef enum _CL_ZLIB_Compress_Lvl {
    CL_ZLIB_COMPRESSION_LEVEL_DEFAULT = -1,
    CL_ZLIB_COMPRESSION_LEVEL_NONE    = 0,
    CL_ZLIB_COMPRESSION_LEVEL_LOW     = 1,
    CL_ZLIB_COMPRESSION_LEVEL_MED     = 6,
    CL_ZLIB_COMPRESSION_LEVEL_MAX     = 9
} eCL_ZLIB_Compress_Lvl;

/**
 * @brief eCL_API_Status, defines list of Method API Status supported by Cloud Logger Component.
 */
typedef enum _CL_API_Status {
    CL_API_STATUS_FAILED     = -1,
    CL_API_STATUS_SUCCESS    = 0,
    CL_API_STATUS_INCOMPLETE = 1
} eCL_API_Status;

namespace fs = boost::filesystem;

// This class is required only to wrap exceptions
class FsImpl {

public:
    static void copy_recursive(const fs::path& src, const fs::path& dest)
    {
        if (!fs::exists(dest)) {
            fs::create_directories(dest);
        }

        if (fs::is_directory(src)) {
            for (fs::directory_iterator file(src); file != fs::directory_iterator(); ++file) {
                fs::path current(file->path());
                if (fs::is_directory(current)) {
                    copy_recursive(current, dest / current.filename());
                } else {
                    fs::copy_file(current, dest / current.filename(), fs::copy_options::overwrite_existing);
                }
            }
        } else {
            fs::copy_file(src, dest / src.filename(), fs::copy_options::overwrite_existing);
        }
    }

    static uint64_t file_size(const fs::path& path, const StringList& exts)
    {
        uint64_t fileSize = 0;
        if (fs::is_directory(path)) {
            for (const auto& entry : fs::recursive_directory_iterator(path)) {
                auto ext = entry.path().extension().string();
                if (fs::is_regular_file(entry) && !fs::is_symlink(entry) && exts.contains(ext)) {
                    fileSize += fs::file_size(entry);
                }
            }
        } else {
            fileSize = fs::file_size(path);
        }
        return fileSize;
    }

    static std::string get_oldest_file(const fs::path& path, const StringList& exts)
    {
        std::string oldestFile;

        if (fs::is_directory(path)) {
            /*Iterate over the files in the given directoy, the last file listed
              is the oldest file in that path.
            */
            for (auto& entry : fs::recursive_directory_iterator(path)) {
                auto ext = entry.path().extension().string();
                if (fs::is_regular_file(entry) && exts.contains(ext)) {
                    oldestFile = entry.path().string();
                }
            }
        }

        return oldestFile;
    }
};

bool FsUtils::copy_recursive(const std::string& src, const std::string& dest)
{
    bool success = false;
    CL_LOG_ENTRY;

    try {
        FsImpl::copy_recursive(src, dest);
        success = true;
    } catch (const fs::filesystem_error& e) {
        CL_LOG_CRITICAL("Fs src: {} dest: {} Error: {}", src, dest, e.what());
    }

    CL_LOG_EXIT;
    return success;
}

bool FsUtils::rename(const std::string& src, const std::string& dest)
{
    bool success = false;
    CL_LOG_ENTRY;
    do {
        if (!fs::exists(src)) {
            CL_LOG_ERROR("nonexistent {}", src);
            break;
        }
        try {
            fs::path srcPath(src);
            fs::path destPath(dest);

            fs::rename(srcPath, destPath);
            success = true;
        } catch (const fs::filesystem_error& e) {
            CL_LOG_CRITICAL("Fs src: {} dest: {} Error: {}", src, dest, e.what());
        }
    } while (false);

    CL_LOG_EXIT;
    return success;
}

std::string FsUtils::getDirectoryName(const std::string& filePath)
{
    fs::path fullfilePath(filePath);
    std::string dirName("");

    CL_LOG_ENTRY;
    try {
        dirName = ((fullfilePath.parent_path()).filename()).string();
    } catch (const fs::filesystem_error& e) {
        CL_LOG_CRITICAL("Failed in getDirectoryName filePath {}, Error: {}", filePath, e.what());
    }

    CL_LOG_EXIT;
    return dirName;
}

bool FsUtils::is_directory_stale(const std::string& path)
{
    try {
        return fs::is_directory(path) && !fs::is_empty(path);
    } catch (const fs::filesystem_error& e) {
        CL_LOG_CRITICAL("Fs check empty dir @ {} Error: {}", path, e.what());
    }
    return false;
}

bool FsUtils::remove_all(const std::string& path)
{
    bool success = false;
    CL_LOG_ENTRY;

    do {
        if (!fs::exists(path)) {
            CL_LOG_ERROR("nonexistent {}", path);
            break;
        }

        try {
            fs::remove_all(path);
            success = true;
            CL_LOG_INFO("Successfully deleted {}", path);
        } catch (const fs::filesystem_error& e) {
            CL_LOG_CRITICAL("Failed to delete {}, Error: {}", path, e.what());
        }
    } while (false);

    CL_LOG_EXIT;
    return success;
}

uint64_t FsUtils::file_size(const std::string& path, const StringList& exts)
{
    uint64_t fileSize = 0;
    CL_LOG_ENTRY;

    do {
        if (!fs::exists(path)) {
            CL_LOG_ERROR("nonexistent {}", path);
            break;
        }

        try {
            fileSize = FsImpl::file_size(path, exts);
        } catch (const fs::filesystem_error& e) {
            CL_LOG_CRITICAL("Failed to file_size {}, Error: {}", path, e.what());
        }
    } while (false);

    CL_LOG_INFO("file size of file{} as {}", path, fileSize);
    CL_LOG_EXIT;
    return fileSize;
}

bool FsUtils::remove_oldest_file(const std::string& path, const StringList& exts)
{
    bool success = false;
    CL_LOG_ENTRY;

    do {
        if (!fs::exists(path)) {
            CL_LOG_ERROR("nonexistent {}", path);
            break;
        }

        try {
            std::string oldestFile = FsImpl::get_oldest_file(path, exts);
            CL_LOG_INFO("Found oldest file to delete as {}", oldestFile);
            /* Passing a single file path to remove_all(), deletes that file alone.*/
            FsUtils::remove_all(oldestFile);
            success = true;

            /* after deleting oldest file check if directory is empty */
            /* if yes, delete directory too */
            auto dirPath = fs::path(oldestFile).parent_path();
            if (fs::is_directory(dirPath) && fs::is_empty(dirPath)) {
                CL_LOG_INFO("{} is empty, deleting it", dirPath.string());
                fs::remove_all(dirPath);
            }
        } catch (const fs::filesystem_error& e) {
            CL_LOG_CRITICAL("Failed to delete {}, Error: {}", path, e.what());
        }
    } while (false);

    CL_LOG_EXIT;
    return success;
}

int FsUtils::compressFile(const std::string& fileName, const std::string& srcFilePath, const std::string& destFilePath)
{
    int retStatus         = CL_API_STATUS_SUCCESS; // Return Status of File Move
    int apiStatus         = 0; // Linux System API Status
    int zlibStatus        = Z_OK; // Return Status of ZLIB API's
    std::string srcFile   = srcFilePath + "/" + fileName; // Generate Source File
    std::string destFile  = destFilePath + "/" + fileName + ".gz"; // Generate Destination File
    FILE* srcFilePtr      = NULL; // Source File Pointer
    FILE* destFilePtr     = NULL; // Destination File Pointer
    size_t bytesRead      = 0; // Bytes Read from Source File
    size_t bytesWritten   = 0; // Bytes written to Destination File
    size_t nItems         = 1; // No Of Items to Read/Write
    int flushFlag         = Z_FINISH; // Zlib Flush Flag
    unsigned int haveData = 0;
    z_stream zlibStream;
    unsigned char* inBuffer  = NULL;
    unsigned char* outBuffer = NULL;
    size_t zipBytesWritten   = 0;

    CL_LOG_ENTRY;

    do {
        /* Validate the Source File Name */
        if (true == fileName.empty()) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_ERROR("Invalid Source File Name");
            break;
        }

        /* Validate Source Directory Path */
        if (true == srcFilePath.empty()) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_ERROR("Invalid Source File Path");
            break;
        }

        /* Validate Destination Directory Path */
        if (true == destFilePath.empty()) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_ERROR("Invalid Destination File Path");
            break;
        }

        inBuffer = (unsigned char*)malloc(CL_ZLIB_CHUNK_SIZE);
        if (inBuffer == NULL) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_ERROR("IN Buffer memory allocation failed for size {} bytes", CL_ZLIB_CHUNK_SIZE);
            break;
        }
        outBuffer = (unsigned char*)malloc(CL_ZLIB_CHUNK_SIZE);
        if (outBuffer == NULL) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_ERROR("OUT Buffer memory allocation failed for size {} bytes", CL_ZLIB_CHUNK_SIZE);
            break;
        }

        /* Open Source File in Read Mode */
        srcFilePtr = fopen(srcFile.c_str(), CL_FILE_READ_MODE_FLAG);
        if (NULL == srcFilePtr) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_ERROR("Failed to open Source File {} in {} Mode, ErrorNo:{}[{}]",
                srcFile.c_str(), CL_FILE_READ_MODE_FLAG, errno, strerror(errno));
            break;
        }
        CL_LOG_INFO("Successfully opened Source File {} in {} Mode.", srcFile.c_str(),
            CL_FILE_READ_MODE_FLAG);

        /* Open Destination File in Write Mode */
        destFilePtr = fopen(destFile.c_str(), CL_FILE_WRITE_MODE_FLAG);
        if (NULL == destFilePtr) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_INFO("Failed to open Destination File {} in {} Mode, ErrorNo:{}[{}]",
                destFile.c_str(), CL_FILE_WRITE_MODE_FLAG, errno, strerror(errno));
            break;
        }
        CL_LOG_INFO("Successfully opened Destination File {} in {} Mode.", destFile.c_str(),
            CL_FILE_WRITE_MODE_FLAG);

        /* Initialise deflate state */
        zlibStream.zalloc = Z_NULL;
        zlibStream.zfree  = Z_NULL;
        zlibStream.opaque = Z_NULL;

        /* Set the Compression mode to Default (50% Performance and 50% Compression) */
        zlibStatus = deflateInit2(&zlibStream, CL_ZLIB_COMPRESSION_LEVEL_DEFAULT, Z_DEFLATED, (windowBits | GZIP_ENCODING), 8, Z_DEFAULT_STRATEGY);
        if (Z_OK != zlibStatus) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_INFO("Failed to Initialise Deflate");
            break;
        }

        /* Compress until end of file */
        do {
            memset(inBuffer, '\0', CL_ZLIB_CHUNK_SIZE);
            bytesRead = fread(inBuffer, nItems, CL_ZLIB_CHUNK_SIZE, srcFilePtr);
            if (ferror(srcFilePtr)) {
                retStatus = CL_API_STATUS_FAILED;
                CL_LOG_ERROR("Failed to Read from Source File:{}, ErrorNo:{}",
                    srcFile.c_str(), ferror(srcFilePtr));
                break;
            }
            CL_LOG_DEBUG("Successfully Read {} Bytes ", bytesRead);

            flushFlag           = feof(srcFilePtr) ? Z_FINISH : Z_NO_FLUSH;
            zlibStream.avail_in = bytesRead;
            zlibStream.next_in  = inBuffer;
            /* Run deflate() on input until output buffer not full, finish
                compression if all of source has been read in */
            do {
                memset(outBuffer, '\0', CL_ZLIB_CHUNK_SIZE);
                zlibStream.avail_out = CL_ZLIB_CHUNK_SIZE;
                zlibStream.next_out  = outBuffer;
                zlibStatus           = deflate(&zlibStream, flushFlag);
                if (Z_STREAM_ERROR == zlibStatus) {
                    retStatus = CL_API_STATUS_FAILED;
                    CL_LOG_ERROR("Failed to Deflate Data from Source File:{}, Status:{}",
                        srcFile.c_str(), zlibStatus);
                    break;
                }

                haveData = CL_ZLIB_CHUNK_SIZE - zlibStream.avail_out;
                CL_LOG_DEBUG("After deflate zlibStatus {} with avail_out {} haveData {}",
                    zlibStatus, zlibStream.avail_out, haveData);

                bytesWritten = 0;
                if (haveData > 0) {
                    /* Write Compressed Data to Destination File */
                    bytesWritten = fwrite(outBuffer, nItems, haveData, destFilePtr);
                    CL_LOG_DEBUG("Successfully Written Deflated {} Bytes", bytesWritten);
                    zipBytesWritten += bytesWritten;
                }

                if (bytesWritten != haveData) {
                    retStatus = CL_API_STATUS_FAILED;
                    CL_LOG_ERROR("Failed to Write Deflated Data to Dest File:{}, ErrorNo:{}",
                        destFile.c_str(), ferror(destFilePtr));
                    break;
                }

            } while (zlibStream.avail_out == 0);
            /* Done when last data in file processed */
        } while (flushFlag != Z_FINISH);
        CL_LOG_INFO("After end of compression, Total input {} Total output {}", zlibStream.total_in, zlibStream.total_out);

        /* clean up zlib stream */
        (void)deflateEnd(&zlibStream);
    } while (false);

    CL_LOG_INFO("After end of compression, zlibStatus {} expected Z_STREAM_END: {} zipBytesWritten {}",
        zlibStatus, Z_STREAM_END, zipBytesWritten);

    /* Close Source File opened in Read Mode */
    if (NULL != srcFilePtr) {
        apiStatus = fclose(srcFilePtr);
        if (0 != apiStatus) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_ERROR("Failed to close Source File {}, ErrorNo:{}[{}]",
                srcFile.c_str(), errno, strerror(errno));
        } else {
            CL_LOG_DEBUG("Successfully closed Source File {}.", srcFile.c_str());
        }
    }

    /* Close Destination File opened for Write Mode */
    if (NULL != destFilePtr) {
        apiStatus = fclose(destFilePtr);
        if (0 != apiStatus) {
            retStatus = CL_API_STATUS_FAILED;
            CL_LOG_ERROR("Failed to close Destination File {}, ErrorNo:{}[{}]",
                destFile.c_str(), errno, strerror(errno));
        } else {
            CL_LOG_DEBUG("Successfully closed Destination File {}.", destFile.c_str());
        }
    }

    if (inBuffer != NULL) {
        CL_LOG_DEBUG("IN Buffer memory freed");
        free(inBuffer);
    }

    if (outBuffer != NULL) {
        CL_LOG_DEBUG("OUT Buffer memory freed");
        free(outBuffer);
    }
    CL_LOG_INFO("After zip output file size is {} bytes calculated zipBytesWritten {}", FsUtils::file_size(destFile), zipBytesWritten);

    CL_LOG_EXIT;
    return retStatus;
}

// TimeAscending =>  oldest first
class TimeAscending { };
template <>
fs::path FsUtils::get_directory(const fs::path& root, TimeAscending* /*t*/)
{
    std::time_t oldest_time_stamp = 0;
    fs::path oldest_directory;

    CL_LOG_ENTRY;

    try {
        fs::directory_iterator it(root);
        for (const auto& entry : it) {

            if (!fs::is_directory(entry)) {
                continue;
            }

            auto write_time = fs::last_write_time(entry);
            if (write_time < oldest_time_stamp || oldest_directory.empty()) {
                oldest_time_stamp = write_time;
                oldest_directory  = entry.path();
            }
        }
    } catch (const fs::filesystem_error& err) {
        CL_LOG_CRITICAL("Fs err {}", err.what());
        oldest_directory = fs::path {};
    }

    CL_LOG_EXIT;
    return oldest_directory;
}

// TimeDescending =>  latest first
class TimeDescending { };
template <>
fs::path FsUtils::get_directory(const fs::path& root, TimeDescending* /*t*/)
{
    std::time_t latest_time_stamp = 0;
    fs::path latest_directory;

    CL_LOG_ENTRY;

    try {
        fs::directory_iterator it(root);
        for (const auto& entry : it) {

            if (!fs::is_directory(entry)) {
                continue;
            }

            auto write_time = fs::last_write_time(entry);
            if (write_time > latest_time_stamp || latest_directory.empty()) {
                latest_time_stamp = write_time;
                latest_directory  = entry.path();
            }
        }
    } catch (const fs::filesystem_error& err) {
        CL_LOG_CRITICAL("Fs err {}", err.what());
        latest_directory = fs::path {};
    }

    CL_LOG_EXIT;
    return latest_directory;
}
