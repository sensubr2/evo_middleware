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
#ifndef DECRYPTIONKEYRETRIEVER_H
#define DECRYPTIONKEYRETRIEVER_H

#include "AbrCommon.h"
#include "HttpContentDownload.h"

#include <vector>

/**
 * Provides synchronous decryption and storage of a decryption key content from
 * a web server.
 * This class uses its own ABR http session for key download.
 * This class is *not* thread-safe.
 */
class DecryptionKeyRetriever : private abr::porting::noncopyable {
public:
    /// A typedef for the container for the decryption key.
    typedef std::vector<unsigned char> DecryptionKeyContainer;

    /**
     * Provide a decryption key retriever singleton.
     * @return Reference to the singleton instance.
     */
    static DecryptionKeyRetriever &instance();

    /**
     * Retrieve a decryption key from a remote URI.
     * @param uri The URI to retrieve.
     */
    void retrieve(const char *uri);

    /**
     * Return the most recently retrieved decryption key.
     * @return A const reference to the most recently retrieved key.
     */
    const DecryptionKeyContainer &getRetrievedKey() const;
private:
    /**
     * Singleton constructor.
     * Creates the HTTP session.
     */
    DecryptionKeyRetriever();

    /// Buffer size for downloading keys into
    /// AES-128 uses 16byte keys so this gives more than ample wriggle room
    static const size_t m_keyBufferSize = 1024;
    
    /// Download HTTP handle.
    ABR_HTTP_HANDLE m_handle;

    /// Container for the most recently retrieved key.
    DecryptionKeyContainer m_key;
};

#endif
