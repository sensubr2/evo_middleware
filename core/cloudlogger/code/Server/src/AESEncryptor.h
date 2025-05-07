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

#include <array>
#include <cstddef>
#include <fstream>
#include <ios>
#include <iostream>
#include <sstream>
#include <streambuf>
#include <string>

#include <openssl/aes.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include "logger.h"

// any corresponding macro from openssl ?
#define AES256_KEY_SIZE  32
#define AES256_SALT_SIZE 8
#define BUF_SZ           1024
#define ACCESS_ID_SZ     8

static_assert(BUF_SZ % AES_BLOCK_SIZE == 0, "Buffer size, must be multiple of AES_BLOCK_SIZE");

typedef std::array<char, ACCESS_ID_SZ + 1> AccessID_t;
typedef std::array<unsigned char, AES_BLOCK_SIZE> IV_t;
typedef std::array<unsigned char, AES256_KEY_SIZE> Key_t;
typedef std::array<unsigned char, AES256_SALT_SIZE> Salt_t;

// VVIMP ACCESS_ID should be exactly 8 bytes long
// At any point of time if a new ACCESS_KEY is to be defined, it's mandatory to change ACCESS_ID too
// This field will have to be kept in sync with decryptor too
// #ifndef ACCESS_ID
#define ACCESS_ID "IVP_0001"
// #endif
const AccessID_t AccessID = { ACCESS_ID };

// TODO: static_assert for ACCESS_ID to be exactly 8 bytes long, above solution is not ideal as it allows
// ACCESS_ID to be less than 8bytes

// ACCESS_KEY, aka passphrase is the symetric encryption key
// This key will have to be kept in sync with decryptor too
// #ifndef ACCESS_KEY
#define ACCESS_KEY "Vcp6zbbXCgzSAZX9"
// #endif

class AESEncryptor {
    EVP_CIPHER_CTX* m_ctx;
    bool m_err;

    std::ifstream m_ifs;
    std::ofstream m_ofs;

    Salt_t m_salt;
    Key_t m_key;
    IV_t m_iv;

public:
    AESEncryptor()
        : m_ctx { EVP_CIPHER_CTX_new() }
        , m_err(false)
    // , m_salt { 0x77, 0xE0, 0xC1, 0x83, 0x5E, 0x67, 0xA1, 0xAF }
    {
        if (!m_ctx) {
            handleError("CIPHER Ctx creation failed");
        }
        initAES();
    }

    virtual ~AESEncryptor()
    {
        if (m_ctx) {
            EVP_CIPHER_CTX_free(m_ctx);
            m_ctx = nullptr;
        }
    }

    /* performs AES encryption on src file
     * encrypted file is stored as dst file
     * return true on success
     *        false on failure
     */
    bool encrypt(const std::string& src, const std::string& dst)
    {
        CL_LOG_ENTRY;

        int outl          = 0;
        int32_t total_len = 0;
        m_ifs             = in_stream(src);
        m_ofs             = out_stream(dst);

        unsigned char buf[BUF_SZ + AES_BLOCK_SIZE] = { 0 };

        do {
            if (m_err) {
                break;
            }
            // Write the AccessID header to the output file
            m_ofs.write(AccessID.data(), ACCESS_ID_SZ);
            m_ofs.write(reinterpret_cast<const char*>(m_salt.data()), m_salt.size());
            total_len += AES_BLOCK_SIZE;

            while (!m_ifs.eof()) {
                // read only 1024 bytes
                m_ifs.read(reinterpret_cast<char*>(buf), BUF_SZ);
                int bytesRead = int(m_ifs.gcount());

                // buf is both input and output
                outl = 0;
                encrypt_buffer(buf, &outl, buf, bytesRead);

                if (m_err) {
                    break;
                }

                total_len += outl;
                CL_LOG_INFO("enc len = {}, err = {}", total_len, m_err);
                m_ofs.write(reinterpret_cast<const char*>(buf), outl);
            }
            outl = 0;
            encrypt_buffer(buf, &outl, nullptr, 0, true);
            total_len += outl;
            m_ofs.write(reinterpret_cast<const char*>(buf), outl);

            CL_LOG_INFO("enc len = {}, err = {}", total_len, m_err);
        } while (false);

        return !m_err;
    }

private:
    /* for documentation - https://www.openssl.org/docs/manmaster/man3/EVP_EncryptUpdate.html */
    void encrypt_buffer(unsigned char* out, int* outl, const unsigned char* in, int inl, bool eof = false)
    {
        do {
            // do not proceed if in error state
            if (m_err) {
                break;
            }

            if ((in != nullptr) && (inl > 0)) {
                /* EVP_EncryptUpdate() return 1 for success and 0 for failure.*/
                if (EVP_EncryptUpdate(m_ctx, out, outl, in, inl) == 0) {
                    handleError("EVP_EncryptUpdate failed");
                }
            }

            if (!m_err && eof) {
                /* EVP_EncryptFinal_ex() return 1 for success and 0 for failure.*/
                if (EVP_EncryptFinal_ex(m_ctx, out, outl) == 0) {
                    handleError("EVP_EncryptFinal_ex failed");
                }
            }
        } while (false);
    }

    void initAES()
    {
        CL_LOG_ENTRY;

        unsigned char hash[AES256_KEY_SIZE + AES_BLOCK_SIZE] = { 0 };

        RAND_bytes(m_salt.data(), m_salt.size());

        PKCS5_PBKDF2_HMAC(ACCESS_KEY, strlen(ACCESS_KEY), m_salt.data(), m_salt.size(), 1, EVP_sha256(), m_key.size() + m_iv.size(), hash);

        memcpy(m_key.data(), hash, AES256_KEY_SIZE);
        memcpy(m_iv.data(), ((unsigned char*)hash) + AES256_KEY_SIZE, AES_BLOCK_SIZE);

        EVP_EncryptInit_ex(m_ctx, EVP_aes_256_cbc(), nullptr, m_key.data(), m_iv.data());

        // doc for below formatter
        // https://github.com/gabime/spdlog/blob/cf6f1dd01e660d5865d68bf5fa78f6376b89470a/include/spdlog/fmt/bin_to_hex.h#L9C1-L14C43

        CL_LOG_INFO("salt={:Xns}", spdlog::to_hex(m_salt));
        CL_LOG_INFO("key={:Xns}", spdlog::to_hex(m_key));
        CL_LOG_INFO("iv ={:Xns}", spdlog::to_hex(m_iv));

        CL_LOG_EXIT;
    }

    void handleError(const std::string& msg = "")
    {
        if (!msg.empty()) {
            CL_LOG_ERROR("AES err {}", msg);
        }
        m_err = true;

#ifdef ENABLE_DEBUGS
        ERR_print_errors_fp(stderr);
#endif
    }

    std::ifstream in_stream(const std::string& src)
    {
        auto ifs = std::ifstream(src, std::ios::binary);

        if (!ifs.is_open()) {
            std::stringstream ss;
            ss << "src "
               << src
               << " "
               << std::strerror(errno);
            handleError(ss.str());
        }

        return ifs;
    }

    std::ofstream out_stream(const std::string& dst)
    {
        auto ifs = std::ofstream(dst, std::ios::binary);

        if (!ifs.is_open()) {
            std::stringstream ss;
            ss << "dst "
               << dst
               << " "
               << std::strerror(errno);
            handleError(ss.str());
        }

        return ifs;
    }
};
