/*
 * Copyright (c) 2013: NDS Limited 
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

#include "UrlBuilder.h"

namespace abr {
    // Class for testing UrlBuilder prependBaseUrl and appendQueryString functionality with different strings
    class TestUrlBuilder : public UrlBuilder
    {
        friend class UrlBuilderFactory;
    private:
        mutable porting::string m_base;
        mutable porting::string m_token;
        mutable UrlBuilderStatus m_status;

        mutable bool m_pendingChange;
        porting::string m_pendingBase;
        porting::string m_pendingToken;
        UrlBuilderStatus m_pendingStatus;
    public:
        TestUrlBuilder()
            : m_status(Ok)
            , m_pendingChange(false)
            , m_pendingStatus(NotReady)
        {
        }

        void changeBaseAndToken(const porting::string &base, const porting::string &token, bool delayUntilNextAccess = false) {
            if(delayUntilNextAccess) {
                m_pendingChange = true;
                m_pendingBase = base;
                m_pendingToken = token;
                if(m_pendingStatus != NotReady) {
                    m_pendingStatus = StateChanged;
                } else {
                    m_pendingStatus = Ok;
                }
                if(m_base.empty()) {
                    m_status = NotReady;
                }
            } else {
                m_base = base;
                m_token = token;
                if(m_status != NotReady) {
                    m_status = StateChanged;
                } else {
                    m_status = Ok;
                }
            }
        }

        virtual UrlBuilderStatus prependBaseUrl(const porting::string &path, porting::string &absoluteUrl ) const {
            absoluteUrl = m_base + path;
            UrlBuilderStatus result = m_status;
            if(m_status == StateChanged) {
                m_status = Ok;
            }
            if(m_pendingChange) {
                m_pendingChange = false;
                m_base = m_pendingBase;
                m_token = m_pendingToken;
                m_status = m_pendingStatus;
            }
            return result;
        }
        virtual void appendQueryString(const porting::string &redirectedUrl, porting::string &tokenUrl) const {
            tokenUrl = redirectedUrl + m_token;
        }

        virtual void handleHttpErrorStatusCode(const porting::string &objectUrl, const int httpStatusCode) {}

        // Helper struct to automate cleaning up TestUrlBuilder in tests
        // Automatically creates a builder in its constructor and cleans up in destructor
        // never create more than one at once, global variable being used!
        struct Helper {
            TestUrlBuilder* builder;

            Helper();
            ~Helper();
        };
    };
}
