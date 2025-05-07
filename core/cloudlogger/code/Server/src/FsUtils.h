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
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include <boost/filesystem.hpp>

namespace fs = boost::filesystem;

class StringList : public std::vector<std::string> {
public:
    // Constructor with initializer list
    StringList(std::initializer_list<std::string> list)
        : std::vector<std::string>(list)
    {
    }

    // check if container contains val
    bool contains(const std::string& val) const
    {
        if (!this->empty()) {
            return std::any_of(this->begin(), this->end(), [val](const std::string& elem) {
                return val == elem;
            });
        }
        return true;
    }
};

class TimeDescending;
class TimeAscending;

class FsUtils {

public:
    // recursively copy src to dest
    // creates dest if not already exists
    // overwrite files if already exists
    static bool copy_recursive(const std::string& src, const std::string& dest);

    // used to rename a directory within same filesystem.
    // Not to be used between different fs, like from tmp to flash
    static bool rename(const std::string& src, const std::string& dest);

    // used to get the last directory name from a given file path.
    // Returns "1695554574808_287347725370_dCTAP" from "/tmp/log/1695554574808_287347725370_dCTAP/log_1695554410.txt.gz"
    static std::string getDirectoryName(const std::string& filePath);

    // check if directory exists and is not empty
    static bool is_directory_stale(const std::string& path);

    // recursively delete a folder
    // usecases:
    // 1. delete from persistance (delete folder)
    // 2. Old zip file, path = zip file path
    static bool remove_all(const std::string& path);

    // removes the oldest file in the given path
    static bool remove_oldest_file(const std::string& path, const StringList& exts = StringList {});

    // get the size of given path or file
    // args:
    //     path - if path is file, return the file size
    //            if path is directory, return cumulative size of files in directory (recursive)
    //     exts - file extension filter for size calculation
    //            if empty, all files will be considered
    static uint64_t file_size(const std::string& path, const StringList& exts = StringList {});

    // compress file as .gz using zlib
    static int compressFile(const std::string& fileName, const std::string& srcFilePath, const std::string& destFilePath);

    // directory filtering
    template <typename T>
    static fs::path get_directory(const fs::path& root, T* t = nullptr);
};
