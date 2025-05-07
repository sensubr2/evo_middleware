/******************************************************************************
 * Copyright (c) Synamedia Limited 2024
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

#include <boost/filesystem/path.hpp>
#include <fstream>
#include <memory>

#include <boost/filesystem.hpp>

#include <aws/core/utils/json/JsonSerializer.h>

#include "logger.h"

template <typename T>
class FsReader {
public:
    // derived class to provide to provide fromString static method
    // static std::unique_ptr<T> fromString(const std::string&) = 0;

    static std::string readFile(const boost::filesystem::path& filePath)
    {
        CL_LOG_ENTRY;

        if (!boost::filesystem::exists(filePath) || !boost::filesystem::is_regular_file(filePath)) {
            CL_LOG_WARN("Invalid file @ {}", filePath.string());
            return std::string {};
        }

        std::ifstream file(filePath.string());
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        CL_LOG_EXIT;
        return content;
    }

    static std::unique_ptr<T> fromFile(const boost::filesystem::path& filePath)
    {
        // TODO: relook into this
        return T::fromString(readFile(filePath));
    }
};

template <typename T>
class FsWriter {
public:
    // derived class to provide a stringer
    virtual std::string toString() const = 0;

    void writeFile(const boost::filesystem::path& filepath, const std::string& str)
    {
        CL_LOG_ENTRY;
        std::ofstream file(filepath.string());

        if (!file.is_open()) {
            CL_LOG_ERROR("Unable to open file to write {}", filepath.string());
            return;
        }
        CL_LOG_INFO("write file @ {}\n{}", filepath.string(), str);

        file << str;
        CL_LOG_EXIT;
    }

    // write serialized class to file
    void writeFile(const boost::filesystem::path& filepath)
    {
        writeFile(filepath, toString());
    }
};

template <typename T>
class JsonReader {
public:
    // derived class to provide json deserializer & json based constructor
    // static bool validateJson(const Aws::Utils::Json::JsonView& json)
    // public constructor T(const Aws::Utils::Json::JsonView& json)
    static std::unique_ptr<T> fromJson(const Aws::Utils::Json::JsonView& json)
    {
        CL_LOG_ENTRY;

        if (!T::validateJson(json)) {
            return nullptr;
        }

        CL_LOG_EXIT;
        return make_unique<T>(json);
    }
};

template <typename T>
class JsonFsReader : public JsonReader<T> {
public:
    static std::unique_ptr<T> fromJson(const boost::filesystem::path& path)
    {
        Aws::Utils::Json::JsonValue json(FsReader<T>::readFile(path));
        CL_LOG_ENTRY;

        // json parse failed
        if (!json.WasParseSuccessful()) {
            CL_LOG_CRITICAL("json parse failed, Err: {}", json.GetErrorMessage());
            return nullptr;
        }
        CL_LOG_EXIT;
        return JsonReader<T>::fromJson(json.View());
    }
};

template <typename T>
class JsonFsWriter : public FsWriter<T> {
public:
    // derived class to provide json serializer
    virtual std::string toJson() const = 0;

    void writeJson(const boost::filesystem::path& path)
    {
        return FsWriter<T>::writeFile(path, toJson());
    }
};

template <typename T>
class JsonFsSerializer : public JsonFsReader<T>, public JsonFsWriter<T> { };
