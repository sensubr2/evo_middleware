/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef URLBUILDERADAPTOR_H
#define URLBUILDERADAPTOR_H

#include "UrlBuilder.h"

namespace abr {

class UrlBuilderFactoryAdaptor : public UrlBuilderFactory
{
public:
    static UrlBuilder* CreateUrlBuilder(ABR_USER_DATA user_data);
};

class UrlBuilderAdaptor : public UrlBuilder, porting::ConditionPredicate::Predicate
{
friend class UrlBuilderFactory;

private:
    porting::string m_base;
    porting::string m_token;
    mutable UrlBuilderStatus m_status;
    mutable porting::mutex m_mutex;
    bool m_stateChangeOnPlaylist;
    mutable bool m_isStateChanged;
    mutable abr::porting::condition m_condWaitforNewURIProcessing;
    mutable abr::porting::condition m_condNumPatches;
    mutable int m_updateCount;

public:
    UrlBuilderAdaptor()
        : m_status(Ok),
        m_stateChangeOnPlaylist(false),
        m_isStateChanged(false),
        m_updateCount(0)
    {
    }

    void changeBaseAndToken(const porting::string &base, const porting::string &token) {
        porting::mutex::scoped_lock lock(m_mutex);
        LOG_LOW("Setting base to " + base + " and token to " + token);
        m_base = base;
        m_token = token;

        // If nothing to append then don't return a change in the prependBaseUrl call
        if (m_base.empty()) {
            m_status = Ok;
        } else {
            m_status = StateChanged;
            m_isStateChanged = true;
        }
    }

    UrlBuilderStatus prependBaseUrl(const porting::string &path, porting::string &absoluteUrl ) const {

        UrlBuilderStatus ret_status = m_status;

        porting::string header = "file://";
        porting::string newPath = path;
        porting::string base;
        LOG_MESSAGE("Original Url " + path + " Modifier: " + m_base);

        porting::mutex::scoped_lock lock(m_mutex);

        // If path does not already have a base just prepend the new one, otherwise
        // remove the old one prior to appending the new one already has a base then remove it and prepend the new one
        if (!m_base.empty()) {
            // If we're to only change state when a playlist is requested, check the file extension
            // to see if we're asking for a .m3u8 file.
            if (!m_stateChangeOnPlaylist || (path.rfind(".m3u8") != porting::string::npos)) {
                // If the new URL already contains the new base then don't mess with it.
                if (path.find(m_base) != 0) {
                    porting::string::size_type headerPos = path.find(header);
                    if (headerPos != porting::string::npos) {
                        // Search for the next delimiter after the end of the "file:://" token
                        std::string::size_type endBasePos = path.find("/", header.length() + headerPos);
                        // Truncate up to but not including the delimiter
                        newPath = path.substr(endBasePos, path.size());
                        base = path.substr(0, endBasePos);

                        LOG_LOW("Old base is " + base + " new base is " + m_base);
                        if (m_updateCount > 0) {
                            --m_updateCount;
                            m_condNumPatches.notify_all();
                        }

                        // Reset the status
                        m_status = Ok;
                    }
                    newPath = m_base + newPath;
                    LOG_MESSAGE("Modified Url: " + newPath);
                } else {
                    // Reset the status
                    m_status = Ok;
                }
                if( m_isStateChanged == true ) {
                    m_isStateChanged = false;
                    m_condWaitforNewURIProcessing.notify_one();
                }
            }
        }
        absoluteUrl = newPath;

        return ret_status;
    }

    void appendQueryString(const porting::string &redirectedUrl, porting::string &tokenUrl) const {
        tokenUrl = redirectedUrl;
    }

    // Helper struct to automate cleaning up UrlBuilderAdaptor in tests
    // Automatically creates a builder in its constructor and cleans up in destructor
    // never create more than one at once, global variable being used!
    struct UrlBuilderAdaptorHelper {
        UrlBuilderAdaptor* builder;

        UrlBuilderAdaptorHelper();
        ~UrlBuilderAdaptorHelper();
    };

    void stateChangeOnPlaylist(bool stateChangeOnPlaylist)
    {
        m_stateChangeOnPlaylist = stateChangeOnPlaylist;
    }

    void waitOnSubsequentDownloadPostUpdatingURI() {
        porting::mutex::scoped_lock lock(m_mutex);
        m_condWaitforNewURIProcessing.wait(lock, abr::porting::make_until_false(m_isStateChanged));
    }

    bool operator()() {
        return m_updateCount <= 0;
    }

    void waitForSoManyURIPatches(int timeout, unsigned int npatches) {
        porting::mutex::scoped_lock lock(m_mutex);
        m_updateCount = npatches;
        m_condNumPatches.timed_wait(lock, porting::milliseconds(timeout), porting::ConditionPredicate(*this));
    }
};

} // namespace abr

#endif // URLBUILDERADAPTOR_H
