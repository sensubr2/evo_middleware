/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#include "DecryptionKeyRetriever.h"

#ifdef WIN32
// Disable warning C4996: 'std::copy': Function call with parameters that may be unsafe
#pragma warning (disable: 4996)
#endif

DecryptionKeyRetriever::DecryptionKeyRetriever() : m_handle(AbrCreateHttpContentDownload(0, m_keyBufferSize)) {
}

DecryptionKeyRetriever &DecryptionKeyRetriever::instance() {
    static DecryptionKeyRetriever retriever;
    return retriever;
}

void DecryptionKeyRetriever::retrieve(const char *uri) {
    char *data = 0;
    unsigned long dataLength = 0;

    if (*uri == 0) {
        // Clear decryption key.
        m_key.resize(0);
    } else {
        int result = AbrDownloadObject(m_handle, uri, &data, &dataLength);

        if (result != ABR_DOWNLOAD_COMPLETE) {
            LOG_ERROR("Error retrieving decryption key '" + uri + "' from remote server.  Download return code was " + abr::porting::lexical_cast<abr::porting::string>(result) + ".");
            m_key.clear();
        } else {
            LOG_MILESTONE("Successfully retrieved decryption key '" + uri + "'.");
            m_key.resize(dataLength);

            std::copy(data, data + dataLength, &m_key[0]);
            AbrFreeObjectData(0, data);
        }
    }
}

const DecryptionKeyRetriever::DecryptionKeyContainer &DecryptionKeyRetriever::getRetrievedKey() const {
    return m_key;
}

