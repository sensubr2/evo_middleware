/*
 * Copyright (c) 2013: Cisco Systems Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Systems Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Limited. Use of this material without an express
 * licence from Cisco Systems Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef CALLBACKPROXY_H
#define CALLBACKPROXY_H

#include "AbrCommon.h"

namespace abr {

class CallbackProxy {
public:
    void addProxy(porting::shared_ptr<CallbackProxy>proxy) {
        m_proxies.push_back(proxy);
    }

    virtual ~CallbackProxy() {}

    typedef porting::list<porting::shared_ptr<CallbackProxy> > CallbackProxyContainer;
    CallbackProxyContainer m_proxies;
};

template <typename callbackType, typename T1>
class CallbackProxy1 : public CallbackProxy {
public:
    virtual void execute(T1 t1) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy1<callbackType, T1> *>(i->get())->execute(t1);
        }
    }

    virtual ~CallbackProxy1() {}
};

template <typename callbackType, typename T1, typename T2>
class CallbackProxy2 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy2<callbackType, T1, T2> *>(i->get())->execute(t1, t2);
        }
    }

    virtual ~CallbackProxy2() {}
};

class AssetDetailChangeProxy : public CallbackProxy {
public:
    virtual enum ABR_DOWNLOAD_STATUS execute(ABR_SESSION session, const ABR_ASSET_INFO * assetInfo, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        enum ABR_DOWNLOAD_STATUS retVal = previousStatus;
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            retVal = static_cast< AssetDetailChangeProxy *>(i->get())->execute(session, assetInfo, previousStatus);
            previousStatus = retVal;
        }
        return retVal;
    }

    virtual ~AssetDetailChangeProxy() {}
};

template <typename callbackType, typename T1, typename T2, typename T3>
class CallbackProxy3 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2, T3 t3) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy3<callbackType, T1, T2, T3> *>(i->get())->execute(t1, t2, t3);
        }
    }

    virtual ~CallbackProxy3() {}
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4>
class CallbackProxy4 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2, T3 t3, T4 t4) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy4<callbackType, T1, T2, T3, T4> *>(i->get())->execute(t1, t2, t3, t4);
        }
    }

    virtual ~CallbackProxy4() {}
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4, typename T5>
class CallbackProxy5 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy5<callbackType, T1, T2, T3, T4, T5> *>(i->get())->execute(t1, t2, t3, t4, t5);
        }
    }

    virtual ~CallbackProxy5() {}
};

template <typename callbackType, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
class CallbackProxy6 : public CallbackProxy {
public:
    virtual void execute(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6) {
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            static_cast< CallbackProxy6<callbackType, T1, T2, T3, T4, T5, T6> *>(i->get())->execute(t1, t2, t3, t4, t5, t6);
        }
    }

    virtual ~CallbackProxy6() {}
};

class DownloadProxy : public CallbackProxy {
public:
#ifdef ABR_BYTE_RANGE_SUPPORTED
    virtual enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, const abr_uint64_t* byteRangeOffset = NULL, const abr_uint64_t* byteRangeLength = NULL, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        enum ABR_DOWNLOAD_STATUS retVal = previousStatus;
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            retVal = static_cast< DownloadProxy *>(i->get())->execute(downloadHandle, objectURI, objectData, byteRangeOffset, byteRangeLength, previousStatus);
            previousStatus = retVal;
        }
        return retVal;
    }
#else
    virtual enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        enum ABR_DOWNLOAD_STATUS retVal = previousStatus;
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            retVal = static_cast< DownloadProxy *>(i->get())->execute(downloadHandle, objectURI, objectData, previousStatus);
            previousStatus = retVal;
        }
        return retVal;
    }
#endif

    virtual ~DownloadProxy() {}
};

class ContinueDownloadProxy : public CallbackProxy {
public:
    virtual enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        enum ABR_DOWNLOAD_STATUS retVal = previousStatus;
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            retVal = static_cast< ContinueDownloadProxy *>(i->get())->execute(downloadHandle, timeoutMs, maximumTransferAmount, objectData, totalObjectSize, previousStatus);
            previousStatus = retVal;
        }
        return retVal;
    }

    virtual ~ContinueDownloadProxy() {}
};

class DownloadObjectProxy : public CallbackProxy {
public:
    virtual int execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char **objectData, unsigned long *objectDataLength, 
                        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        int retVal = previousStatus;
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            retVal = static_cast< DownloadObjectProxy *>(i->get())->execute(downloadHandle, objectURI, objectData, objectDataLength, previousStatus);
            previousStatus = (ABR_DOWNLOAD_STATUS)retVal;
        }
        return retVal;
    }

    virtual int getStartSegmentId() { return 0; };

    virtual ~DownloadObjectProxy() {}
};


#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED

class DownloadResponseHeaderProxy : public CallbackProxy {
public:
    virtual int execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char **responseValue, 
            ABR_HEADER_PARSE_STATUS previousStatus = ABR_HEADER_PARSING_NOT_SUPPORTED) {
        int retVal = previousStatus;
        for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
            retVal = static_cast< DownloadResponseHeaderProxy *>(i->get())->execute(downloadHandle, responseHeader, responseValue, previousStatus);
            previousStatus = (ABR_HEADER_PARSE_STATUS)retVal;
        }
        return retVal;
    }

    virtual ~DownloadResponseHeaderProxy() {}
};
#endif
}

#endif

