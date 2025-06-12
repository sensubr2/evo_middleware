/*
 * Copyright (c) 2015: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "gstndsabrsrc.h"
#include "gstDecryptor.h"

// cryptopp
#include "filters.h"
#include "modes.h"
#include "aes.h"

AsyncDecryptData::AsyncDecryptData(const ABR_PREPROCESS_INFO& info, unsigned char * const destinationBuffer, unsigned long dataLength)
    : m_info(info)
    , m_destinationBuffer(destinationBuffer)
    , m_dataLength(dataLength)
    , m_key(g_bytes_new(NULL, 0))
    , m_drmMetadata(NULL)
    , m_drmMetadataLen(0)
    , m_drmMetadataEntries(NULL)
    , m_drmMetadataEntriesCount(0)
{
#ifdef ABR_INTERNAL_DRM_HANDLING
    // copy IV for async function call
    if(info.initialisationVector != NULL) {
        if(info.initialisationVectorLength <= 16) {
            memcpy(m_iv, info.initialisationVector, info.initialisationVectorLength);
        } else {
            memcpy(m_iv, info.initialisationVector, 16);
            m_info.initialisationVectorLength = 16;
        }
        m_info.initialisationVector = m_iv;
    }
#else
#error "Not implemented"
    // Get next IV reference
    IVBytes& nextIV = IVContainer::getCurrentIV(preProcessInfo->streamId);
    // Copy IV to local variable. 
    if(m_preprocessInfo.initialisationVectorOverride != NULL) {
        if(static_cast<size_t>(m_preprocessInfo.initialisationVectorOverrideLength) <= sizeof(m_inIV)) {
            memcpy(m_inIV, m_preprocessInfo.initialisationVectorOverride, m_preprocessInfo.initialisationVectorOverrideLength);
        } else {
            memcpy(m_inIV, m_preprocessInfo.initialisationVectorOverride, sizeof(m_inIV));
            m_preprocessInfo.initialisationVectorOverrideLength = sizeof(m_inIV);
            LOG_LOW("Can't use IV, bigger than 16 bytes!");
        }
    } else {
        // Use previously stored 16 bytes for the IV
        memcpy(m_inIV, &nextIV[0], nextIV.size());
        m_preprocessInfo.initialisationVectorOverrideLength = sizeof(m_inIV);
    }
    m_preprocessInfo.initialisationVectorOverride = m_inIV;
    // Save last 16 bytes as the next IV
    if(dataLength >= nextIV.size()) {
        memcpy(&nextIV[0], dataBuffer + dataLength - nextIV.size(), nextIV.size());
    }
    // Initialise m_keyStringLength and m_keyString to zero.
    m_keyStringLength = 0;
    m_keyString = NULL;
    // As this is asynchrnous decryption, copy the key strings.
    // Manipulate the same form of the original data for returning it.
    if(m_preprocessInfo.drmMetadataEntries != NULL && m_preprocessInfo.drmMetadataEntriesCount > 0) {
        m_keyString = new char*[m_preprocessInfo.drmMetadataEntriesCount];
        for(int i = 0 ; i < m_preprocessInfo.drmMetadataEntriesCount ; ++i) {
            m_keyString[i] = new char[strlen(m_preprocessInfo.drmMetadataEntries[i])+1];
            strcpy(m_keyString[i], m_preprocessInfo.drmMetadataEntries[i]);
        }
        m_preprocessInfo.drmMetadataEntries = m_keyString;
    }
#endif
}
AsyncDecryptData::~AsyncDecryptData() {
    g_bytes_unref(m_key);
}

void AsyncDecryptData::addKey(GBytes *bytes) {
    if(bytes != NULL) {
        GBytes* oldKey = m_key;
        m_key = bytes;
        g_bytes_ref(m_key);
        g_bytes_unref(oldKey);
    }
}

void asyncDecryptFunc(gpointer data, gpointer user_data) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)user_data;
    AsyncDecryptData* decryptData = (AsyncDecryptData*)data;
    ABR_PREPROCESS_RESULT preprocessingResult = ABR_PREPROCESS_RESULT_FAILED;
    unsigned long decryptedBufferLength = 0;
    
#ifdef ABR_INTERNAL_DRM_HANDLING
    // ivRef and ivLen will be always valid
    const unsigned char*& ivRef = decryptData->getInfo().initialisationVector;
    int& ivLen = decryptData->getInfo().initialisationVectorLength;
#else
    if(decryptData->getInfo().initialisationVectorOverrideLength == 0 ) {
        decryptData->getInfo().initialisationVectorOverride = m_inIV;
        decryptData->getInfo().initialisationVectorOverrideLength = sizeof(m_inIV);
    }
    // ivRef and ivLen will be only valid for the first fragment.
    const unsigned char*& ivRef = decryptData->getInfo().initialisationVectorOverride;
    int& ivLen = decryptData->getInfo().initialisationVectorOverrideLength;
#endif

    // We can only decrypt if we have an iv...
    if (ivLen > 0 && decryptData->hasKey()) {

        gsize keySize;
        gconstpointer keyData = decryptData->getKey(keySize);
        // Check for crypto++ throwing errors
        try {
            if(false) { // HLS
                // Only the last decryptable chunk will be padded
                CryptoPP::BlockPaddingSchemeDef::BlockPaddingScheme padding = CryptoPP::BlockPaddingSchemeDef::NO_PADDING;
                if (decryptData->getInfo().sectionInfoFlag & ABR_LAST_ENCRYPTED_SECTION) {
                    padding = CryptoPP::BlockPaddingSchemeDef::PKCS_PADDING;
                }

                // Do the decrypt
                CryptoPP::CBC_Mode<CryptoPP::AES>::Decryption decryptor;
                decryptor.SetKeyWithIV(reinterpret_cast<const byte*>(keyData), keySize, ivRef, ivLen);
                CryptoPP::ArraySink sink(decryptData->getBuffer(), decryptData->getLength());
                CryptoPP::ArraySource(decryptData->getBuffer(), decryptData->getLength(), true, new CryptoPP::StreamTransformationFilter(decryptor, new CryptoPP::Redirector(sink), padding));
                CryptoPP::lword decryptLength = sink.TotalPutLength();

                // Check for packet alignment
                if(padding != CryptoPP::BlockPaddingSchemeDef::NO_PADDING) {
                    // expect size to change
                    if(decryptLength >= decryptData->getLength()) {
                        GST_ERROR_OBJECT(src, "DECRYPT DIDN'T REMOVE PADDING");
                    }
                } else {
                    if(decryptLength != decryptData->getLength()) {
                        GST_ERROR_OBJECT(src, "DECRYPT RESULTED IN SMALLER BUFFER");
                    }
                }

                decryptedBufferLength = static_cast<unsigned long>(decryptLength);
                preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;
            } else { // CENC / PIFF
                CryptoPP::CTR_Mode<CryptoPP::AES>::Decryption decryptor;
                decryptor.SetKeyWithIV(reinterpret_cast<const byte*>(keyData), keySize, ivRef, ivLen);
                CryptoPP::ArraySink sink(decryptData->getBuffer(), decryptData->getLength());
                CryptoPP::ArraySource(decryptData->getBuffer(), decryptData->getLength(), true, new CryptoPP::StreamTransformationFilter(decryptor, new CryptoPP::Redirector(sink)));
                CryptoPP::lword decryptLength = sink.TotalPutLength();
                if(decryptLength != decryptData->getLength()) {
                    GST_ERROR_OBJECT(src, "DECRYPT RESULTED IN SMALLER BUFFER");
                }
                decryptedBufferLength = static_cast<unsigned long>(decryptLength);
                preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;
            }
        } catch (const CryptoPP::Exception &e) {
            preprocessingResult = ABR_PREPROCESS_RESULT_FAILED;
            GST_ERROR_OBJECT(src, "preProcessAsync failed! crypto++ threw an error: %s", e.what());
        } catch(...) {
            preprocessingResult = ABR_PREPROCESS_RESULT_FAILED;
            GST_ERROR_OBJECT(src, "preProcessAsync failed! crypto++ threw an error - check the decrypt key");
        }
    } else {
        // clear content, claim processing done
        preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;
        decryptedBufferLength = decryptData->getLength();
    }

    ::AbrNotifyPreProcessingComplete(src->_session, preprocessingResult, &(decryptData->getInfo()), decryptedBufferLength);
    delete decryptData;
}