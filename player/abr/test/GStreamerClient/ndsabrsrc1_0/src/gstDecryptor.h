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

#ifndef __GST_DECRYPTOR_H__
#define __GST_DECRYPTOR_H__

#include <ABR.h>

class AsyncDecryptData {
    ABR_PREPROCESS_INFO m_info;
    unsigned char * m_destinationBuffer;
    unsigned long m_dataLength;
    
    GBytes* m_key;
    unsigned char m_cw[16];
    unsigned char m_iv[16];

    unsigned char* m_drmMetadata;
    unsigned long m_drmMetadataLen;
    unsigned char** m_drmMetadataEntries;
    unsigned long m_drmMetadataEntriesCount;
public:
    
    ABR_PREPROCESS_INFO& getInfo() { return m_info; }
    unsigned char * getBuffer() const { return m_destinationBuffer; }
    unsigned long getLength() const { return m_dataLength; }
    
    AsyncDecryptData(const ABR_PREPROCESS_INFO& info, unsigned char * const destinationBuffer, unsigned long dataLength);
    ~AsyncDecryptData();

    void addKey(GBytes *bytes);
    bool hasKey() { return g_bytes_get_size(m_key) > 0; }
    gconstpointer getKey(gsize &size) { return g_bytes_get_data(m_key, &size); }
};

void asyncDecryptFunc(void* asyncDecryptData, void* gstNdsAbrSrc);

#endif // __GST_DECRYPTOR_H__
