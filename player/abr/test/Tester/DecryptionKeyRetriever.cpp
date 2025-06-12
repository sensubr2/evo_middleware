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

DecryptionKeyRetriever::DecryptionKeyRetriever() : m_downloadingKey(false), m_brokenDownloads(false), m_handle(ABR_INVALID_HTTP_HANDLE) {
}

DecryptionKeyRetriever::~DecryptionKeyRetriever() {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    if(ABR_IS_VALID_HTTP_HANDLE(m_handle)) {
        ::AbrAsyncDestroyHttpContentDownload(m_handle);
        m_handle = ABR_INVALID_HTTP_HANDLE;
    }
}

DecryptionKeyRetriever &DecryptionKeyRetriever::instance() {
    static DecryptionKeyRetriever retriever;
    return retriever;
}

void DecryptionKeyRetriever::retrieve(ABR_SESSION s, const char *uri) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    std::string urlStr;
    if (!(uri == 0 || *uri == '\0')) {
        urlStr = uri;
    }
    retrieveHoldingLock(lock, s, RawKeyRequest, urlStr, KeyId());
}

void DecryptionKeyRetriever::retrieveHoldingLock(abr::porting::mutex::scoped_lock& lock, ABR_SESSION s, RequestType type, const std::string &uri, const KeyId& keyId) {

    if(m_downloadingKey) {
        LOG_MESSAGE("Blocking retrieval of '" + uri + "' until download of '" + m_currentUri + "' completes");
        m_condition.wait(lock, abr::porting::make_until_false(m_downloadingKey));
    }
    
    if (uri.empty()) {
        m_currentUri.clear();
        m_currentKeyId = keyId;
        m_currentRequestType = type;
        // Clear decryption key.
        m_key.clear();
        m_condition.notify_one();
    } else if (m_failedUrlCache.find(uri) != m_failedUrlCache.end()) {
        LOG_MESSAGE("Retrieval of '" + uri + "' already failed once, ignoring retries");
        m_currentUri.clear();
        m_currentKeyId = keyId;
        m_currentRequestType = type;
        // Clear decryption key.
        m_key.clear();
        m_condition.notify_one();
    } else {
        m_downloadingKey = true;
        m_currentUri = uri;
        m_currentKeyId = keyId;
        m_currentRequestType = type;

        if(!ABR_IS_VALID_HTTP_HANDLE(m_handle)) {
            if(!m_brokenDownloads) {
                int supportedUsage = 0;
                m_handle = ::AbrAsyncCreateHttpContentDownload(s, m_keyBufferSize, static_cast<MemoryPoolType>(300), &supportedUsage);
                if(!ABR_IS_VALID_HTTP_HANDLE(m_handle)) {
                    m_brokenDownloads = true;
                }
            }
        }

        if(ABR_IS_VALID_HTTP_HANDLE(m_handle)) {
            DOWNLOAD_REQUEST_DETAIL request = {0};
            request.context = static_cast<abr::ITransferHandler*>(this);
            request.objectUrl = uri.c_str();
            request.contentEncoding = HttpCompressionIdentity;
            m_partialKey.clear();

            if(::AbrAsyncIssueHttpRequest(m_handle, INTERMEDIATE_BUFFER, &request) == ABR_ASYNC_ACTION_PENDING) {
                LOG_LOW("Started downloading decryption key '" + uri + "'");
            } else {
                m_downloadingKey = false;
                LOG_ERROR("Error retrieving decryption key '" + uri + "', can't start request.");
                m_failedUrlCache.insert(uri);
                m_key.clear();
            }
        }
    }
}

size_t DecryptionKeyRetriever::responseReceived(ABR_HTTP_HANDLE handle, const int statusCode, const AbsoluteTimeValue arrivedTime) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    if(statusCode >= 200 && statusCode < 300) {
        return m_keyBufferSize;
    } else {
        LOG_ERROR("Error retrieving decryption key '" + m_currentUri + "' from remote server. Status code: " + abr::porting::lexical_cast<abr::porting::string>(statusCode));
        m_failedUrlCache.insert(m_currentUri);
        return 0;
    }
}

void DecryptionKeyRetriever::dataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status, const AbsoluteTimeValue arrivedTime) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    if(objectData != NULL && objectData->dataByteCount > 0 && objectData->data != NULL) {
        m_partialKey.insert(m_partialKey.end(), objectData->data, objectData->data + objectData->dataByteCount);
    }
}

void DecryptionKeyRetriever::transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    m_downloadingKey = false;
    if(reason == ABR_ASYNC_RESULT_COMPLETE) {
        switch (m_currentRequestType) {
        case RawKeyRequest:
        {
            LOG_MILESTONE("Successfully retrieved decryption key '" + m_currentUri + "'.");
            m_key = m_partialKey;
            if (!m_currentUri.empty()) {
                m_dynamicallyQueriedUrlKeys.insert(m_currentUri, m_key);
            }
        }
        break;
        case Ks2Request:
        {
            std::string jsonResponse(m_partialKey.begin(), m_partialKey.end());
            if (!m_currentKeyId.empty()) {
                m_key = getKeyFromKs2Json(m_currentKeyId, jsonResponse);
                if (!m_key.empty()) {
                    LOG_MILESTONE("Successfully retrieved decryption key '" + abr::porting::formatUUID(&m_currentKeyId[0], m_currentKeyId.size()) + "'.");
                    m_dynamicallyQueriedKeyIdKeys.insert(m_currentKeyId, m_key);
                } else {
                    LOG_ERROR("Error retrieving decryption key '" + abr::porting::formatUUID(&m_currentKeyId[0], m_currentKeyId.size()) + "' - Failed to get key from response.");
                    m_failedUrlCache.insert(m_currentUri);
                }
            }
        }
        break;
        default:
        {
            LOG_ERROR("Error retrieving decryption key '" + m_currentUri + "' from remote server.  Unknown request type?");
            m_failedUrlCache.insert(m_currentUri);
            m_key.clear();
        }
        break;
        }
    } else {
        LOG_ERROR("Error retrieving decryption key '" + m_currentUri + "' from remote server. Async result: " + abr::porting::lexical_cast<abr::porting::string>(reason));
    }
    m_condition.notify_all();

    m_partialKey.clear();
    // we know the session is only used to construct a new downloader if one is not already stored, but we just finished downloading one so we know it is not needed
    startNextQueuedDownloads(lock, NULL);
}

const DecryptionKeyRetriever::DecryptionKey& DecryptionKeyRetriever::getRetrievedKey() const {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    if(m_downloadingKey) {
        m_condition.wait(lock, abr::porting::make_until_false(m_downloadingKey));
    }
    return m_key;
}

void DecryptionKeyRetriever::setStaticKeyIdMap(const KeyIdToKeyMap& keyIdToKey) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    m_staticKeys = keyIdToKey;
}

void DecryptionKeyRetriever::setKeyStoreHost(const std::string& host, int apiVersion) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    m_keystoreHost = host;
    m_keystoreApi = apiVersion;
}

void DecryptionKeyRetriever::retrieveFromKeyTagUrl(ABR_SESSION s, const std::string& url) {
    const KeyId keyId = getKeyIdFromKeyTagUrl(url);
    if (!keyId.empty()) {
        retrieveFromKeyId(s, keyId);
    } else {
        abr::porting::mutex::scoped_lock lock(m_mutex);
        if (!m_dynamicallyQueriedUrlKeys.hasEntry(url)) {
            m_queuedForKeyDownload.push_back(url);

            if (!m_downloadingKey) {
                // wakeup downloader
                startNextQueuedDownloads(lock, s);
            }
        }
    }
}

void DecryptionKeyRetriever::retrieveFromKeyId(ABR_SESSION s, const KeyId& keyId) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    KeyIdToKeyMap::const_iterator staticKey = m_staticKeys.find(keyId);
    if (staticKey != m_staticKeys.end()) {
        // ignore download request, static config takes precedence
    } else {
        if (!m_dynamicallyQueriedKeyIdKeys.hasEntry(keyId)) {
            m_queuedForKeyIdLookup.push_back(keyId);

            if (!m_downloadingKey) {
                // wakeup downloader
                startNextQueuedDownloads(lock, s);
            }
        }
    }
}

DecryptionKeyRetriever::DecryptionKey DecryptionKeyRetriever::getRetrievedKey(const KeyId& keyId) const {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    KeyIdToKeyMap::const_iterator staticKey = m_staticKeys.find(keyId);
    if (staticKey != m_staticKeys.end()) {
        // found in static config
        return staticKey->second;
    } else {
        if(m_queuedForKeyIdLookup.empty()) {
            // check in dynamic list
            if (m_dynamicallyQueriedKeyIdKeys.hasEntry(keyId)) {
                return m_dynamicallyQueriedKeyIdKeys.getEntry(keyId);
            }
        } else {
            while (!m_queuedForKeyIdLookup.empty()) {
                if (m_downloadingKey) {
                    m_condition.wait(lock, abr::porting::make_until_false(m_downloadingKey));
                }
                // check in dynamic list
                if (m_dynamicallyQueriedKeyIdKeys.hasEntry(keyId)) {
                    return m_dynamicallyQueriedKeyIdKeys.getEntry(keyId);
                }
            }
        }
    }
    return m_emptyKey;
}

DecryptionKeyRetriever::DecryptionKey DecryptionKeyRetriever::getRetrievedKey(const std::string& url) const {
    const KeyId keyId = getKeyIdFromKeyTagUrl(url);
    if (!keyId.empty()) {
        return getRetrievedKey(keyId);
    } else {
        abr::porting::mutex::scoped_lock lock(m_mutex);
        if (m_queuedForKeyDownload.empty()) {
            // check in dynamic list
            if (m_dynamicallyQueriedUrlKeys.hasEntry(url)) {
                return m_dynamicallyQueriedUrlKeys.getEntry(url);
            }
        } else {
            while (!m_queuedForKeyDownload.empty()) {
                if (m_downloadingKey) {
                    m_condition.wait(lock, abr::porting::make_until_false(m_downloadingKey));
                }
                // check in dynamic list
                if (m_dynamicallyQueriedUrlKeys.hasEntry(url)) {
                    return m_dynamicallyQueriedUrlKeys.getEntry(url);
                }
            }
        }
        return m_emptyKey;
    }
}


void DecryptionKeyRetriever::startNextQueuedDownloads(abr::porting::mutex::scoped_lock& lock, ABR_SESSION s) {
    // already holds the lock!
    if (!m_queuedForKeyDownload.empty()) {
        std::string url = m_queuedForKeyDownload.front();
        m_queuedForKeyDownload.pop_front();
        if (!m_dynamicallyQueriedUrlKeys.hasEntry(url)) {
            retrieveHoldingLock(lock, s, RawKeyRequest, url, KeyId());
        } else {
            // already downloaded it but got into queue multiple times?
        }
    }
    /// @todo Implement keyId
    if (!m_queuedForKeyIdLookup.empty()) {
        KeyId keyId = m_queuedForKeyIdLookup.front();
        m_queuedForKeyIdLookup.pop_front();
        if (!m_dynamicallyQueriedKeyIdKeys.hasEntry(keyId)) {
            std::string url = getUrlForKeyId(keyId);
            if (!url.empty()) {
                retrieveHoldingLock(lock, s, Ks2Request, url, keyId);
            }
        } else {
            // already downloaded it but got into queue multiple times?
        }
    }
}

DecryptionKeyRetriever::KeyId DecryptionKeyRetriever::getKeyIdFromKeyTagUrl(const std::string& url) const {
    KeyId keyId;
    if (!m_keystoreHost.empty()) {

        std::string::size_type extStart = url.rfind('.');
        if (extStart == std::string::npos) {
            extStart = url.size();
        }
        std::string::size_type pathEnd = url.rfind('/');
        if (pathEnd == std::string::npos) {
            pathEnd = 0;
        } else {
            pathEnd += 1;
        }
        abr::porting::vector<unsigned char> vgKeyId;
        if (abr::porting::hexStringToBytes(url.substr(pathEnd, extStart - pathEnd), vgKeyId)) {
            if (vgKeyId.size() > 6) {
                int keyIdLen = vgKeyId[2] - 5;
                if (keyIdLen > 0) {
                    size_t keyIdStart = vgKeyId.size() - (1 + keyIdLen);
                    size_t keyIdEnd = vgKeyId.size() - 1;
                    keyId.assign(vgKeyId.begin() + keyIdStart, vgKeyId.begin() + keyIdEnd);
                }
            }
        }

        if (keyId.empty()) {
            LOG_LOW("Failed to extract KeyId from url '" + url + "'");
        }
    }
    return keyId;
}

std::string DecryptionKeyRetriever::getUrlForKeyId(const KeyId& keyId) const {
    std::string url;
    if (!keyId.empty()) {
        abr::porting::string hexKeyId;
        abr::porting::bytesToHexString(&keyId[0], keyId.size(), hexKeyId);

        if (!m_keystoreHost.empty()) {
            url = "http://" + m_keystoreHost + "/keystore/api/v2/key?keyId=" + hexKeyId.c_str() + "&keyFamily=master";
        }
    }
    return url;
}

DecryptionKeyRetriever::DecryptionKey DecryptionKeyRetriever::getKeyFromKs2Json(const KeyId& keyId, const std::string& jsonResponse) const {
    // use cajun ?
    KeyId responseKeyId;
    std::string::size_type firstKeyId = jsonResponse.find("\"keyID\":");
    if (firstKeyId != std::string::npos) {
        firstKeyId += strlen("\"keyID\":") + 1;
        std::string::size_type firstKeyIdEnd = jsonResponse.find("\"", firstKeyId);
        abr::porting::hexStringToBytes(jsonResponse.substr(firstKeyId, firstKeyIdEnd - firstKeyId), responseKeyId);
    }

    DecryptionKey key;
    if (responseKeyId == keyId) {
        std::string::size_type firstKeyValue = jsonResponse.find("\"keyValue\":");
        if (firstKeyValue != std::string::npos) {
            firstKeyValue += strlen("\"keyValue\":") + 1;
            std::string::size_type firstKeyValueEnd = jsonResponse.find("\"", firstKeyValue);
            abr::porting::hexStringToBytes(jsonResponse.substr(firstKeyValue, firstKeyValueEnd - firstKeyValue), key);
        }
    }
    return key;
}
