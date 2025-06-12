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
#include "HttpAsyncContentDownload.h"
#include "ITransferHandler.h"

#include <vector>

template<typename K, typename V>
class LruBaseTypes
{
public:
    typedef std::list<K> list;
    struct LruEntry {
        V value;
        typename list::iterator lruEntry;
    };
    typedef std::map<K, LruEntry> map;
    typedef typename map::const_iterator const_iterator;
    typedef typename map::iterator iterator;
};

template<typename K, typename V, typename F>
class LruMap : public LruBaseTypes<K, V>, private abr::porting::noncopyable
{
public:
    typedef LruBaseTypes<K, V> base;
    // bring base types into this class
    typedef typename base::list list;
    typedef typename base::map map;
    typedef typename base::const_iterator const_iterator;
    typedef typename base::iterator iterator;
private:
    map m_map;
    mutable list m_lru;
    F m_limiter;
public:
    LruMap() {}

    bool hasEntry(const K& key) const {
        return m_map.find(key) != m_map.end();
    }
    V getEntry(const K& key) const {
        const_iterator it = m_map.find(key);
        if (it != m_map.end()) {
            m_lru.splice(m_lru.end(), m_lru, it->second.lruEntry);
            return it->second.value;
        } else {
            return V();
        }
    }
    
    const_iterator begin() const { return m_map.begin(); }
    iterator begin() { return m_map.begin(); }

    const_iterator end() const { return m_map.end(); }
    iterator end() { return m_map.end(); }

    const_iterator find(const K& key) const {
        return m_map.find(key);
    }
    iterator find(const K& key) {
        return m_map.find(key);
    }

    void limitSize() {
        typename list::iterator discardLimit = m_limiter(m_map, m_lru);
        for (typename list::iterator k = m_lru.begin(); k != discardLimit; ++k) {
            m_map.erase(m_map.find(*k));
        }
        m_lru.erase(m_lru.begin(), discardLimit);
    }

    void insert(const K& key, const V& value) {
        iterator it = m_map.find(key);
        if (it != m_map.end()) {
            m_lru.splice(m_lru.end(), m_lru, it->second.lruEntry);
            it->second.value = value;
        } else {
            m_lru.push_back(key);
            typename base::LruEntry entry = { value, --m_lru.end() };
            m_map[key] = entry;
        }
        limitSize();
    }
    void erase(const K& key) {
        iterator it = m_map.find(key);
        if (it != m_map.end()) {
            m_lru.erase(it->second.lruEntry);
            m_map.erase(it);
        }
    }
};

template<typename K, typename V, int SIZE>
struct FixedSizeCache: public LruBaseTypes<K, V>
{
    typedef LruBaseTypes<K, V> base;

    typename base::list::iterator operator()(const typename base::map& m, typename base::list& lru) {
        typename base::list::iterator discardPoint = lru.begin();
        if (lru.size() > SIZE) {
            std::advance(discardPoint, lru.size() - SIZE);
        }
        return discardPoint;
    }
};

/**
 * Provides synchronous decryption and storage of a decryption key content from
 * a web server.
 * This class uses its own ABR http session for key download.
 */
class DecryptionKeyRetriever : private abr::porting::noncopyable, public abr::ITransferHandler {
public:
    /// A typedef for the container for the decryption key.
    typedef std::vector<unsigned char> DecryptionKey;
    typedef std::vector<unsigned char> KeyId;
    typedef std::map<KeyId, DecryptionKey> KeyIdToKeyMap;

    /**
     * Provide a decryption key retriever singleton.
     * @return Reference to the singleton instance.
     */
    static DecryptionKeyRetriever &instance();

    void setStaticKeyIdMap(const KeyIdToKeyMap& keyIdToKey);
    void setKeyStoreHost(const std::string& host, int apiVersion = 2);

    void retrieveFromKeyTagUrl(ABR_SESSION s, const std::string& url);
    void retrieveFromKeyId(ABR_SESSION s, const KeyId& keyId);

    DecryptionKey getRetrievedKey(const KeyId& keyId) const;
    DecryptionKey getRetrievedKey(const std::string& url) const;

    /**
     * Retrieve a decryption key from a remote URI.
     * @param s Current Session for downloads
     * @param uri The URI to retrieve.
     */
    void retrieve(ABR_SESSION s, const char *uri);

    /**
     * Return the most recently retrieved decryption key.
     * @return A const reference to the most recently retrieved key.
     */
    const DecryptionKey &getRetrievedKey() const;

    
    virtual size_t responseReceived(ABR_HTTP_HANDLE handle, const int statusCode, const AbsoluteTimeValue arrivedTime);
    virtual void dataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status, const AbsoluteTimeValue arrivedTime);
    virtual void transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime);
private:
    /**
     * Singleton constructor.
     * Creates the HTTP session.
     */
    DecryptionKeyRetriever();
    ~DecryptionKeyRetriever();

    /// Buffer size for downloading keys into
    /// AES-128 uses 16byte keys so this gives more than ample wriggle room
    /// Keystore requests are larger, so we need enough space for a reasonable JSON response
    static const size_t m_keyBufferSize = 10240;
    
    mutable abr::porting::mutex m_mutex;
    mutable abr::porting::condition m_condition;

    bool m_downloadingKey;

    bool m_brokenDownloads;
    bool m_circularBuffer;

    abr::porting::string m_currentUri;
    KeyId m_currentKeyId;

    enum RequestType { RawKeyRequest, Ks2Request };
    RequestType m_currentRequestType;

    DecryptionKey m_partialKey;

    /// Download HTTP handle.
    ABR_HTTP_HANDLE m_handle;

    /// Container for the most recently retrieved key.
    DecryptionKey m_key;

    /*
    If urls in use, no keystore or failed to extract keyid from url
    Then retrieveFromKeyTagUrl adds to m_queuedForKeyDownload list
    Then triggers download if not in progress

    Downloads keep requesting next entry in lists of queued data (round-robin between url and keyid lookups?)

    Retrieve calls will check the queues, and sleep until key is no longer in queue

    Storing the last 20 keys ensures we have more than enough space to handle 2 parallel decrypt sessions, even if more than one segment is decrypted
    */

    typedef FixedSizeCache<KeyId, DecryptionKey, 20> KeyIdToKeyFixedSize20;
    typedef LruMap<KeyId, DecryptionKey, KeyIdToKeyFixedSize20> KeyIdToKeyLruMap;
    typedef FixedSizeCache<std::string, DecryptionKey, 20> UrlToKeyFixedSize20;
    typedef LruMap<std::string, DecryptionKey, UrlToKeyFixedSize20> UrlToKeyLruMap;

    const DecryptionKey m_emptyKey;

    KeyIdToKeyMap m_staticKeys;

    std::string m_keystoreHost;
    int m_keystoreApi;

    KeyIdToKeyLruMap m_dynamicallyQueriedKeyIdKeys;
    UrlToKeyLruMap m_dynamicallyQueriedUrlKeys;

    std::list<KeyId> m_queuedForKeyIdLookup;
    std::list<std::string> m_queuedForKeyDownload;

    std::set<std::string> m_failedUrlCache;

    bool keyIdQueuedForDownload(const KeyId& keyId) const;
    bool urlQueuedForDownload(const std::string& url) const;

    void startNextQueuedDownloads(abr::porting::mutex::scoped_lock& lock, ABR_SESSION s);
    KeyId getKeyIdFromKeyTagUrl(const std::string& url) const;

    void retrieveHoldingLock(abr::porting::mutex::scoped_lock& lock, ABR_SESSION s, RequestType type, const std::string &uri, const KeyId& keyId);

    std::string getUrlForKeyId(const KeyId& keyId) const;
    DecryptionKey getKeyFromKs2Json(const KeyId& keyId, const std::string& jsonResponse) const;

};

#endif
