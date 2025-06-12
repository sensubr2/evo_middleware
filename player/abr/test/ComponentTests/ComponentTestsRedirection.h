/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef COMPONENTTESTS_REDIRECTION_H
#define COMPONENTTESTS_REDIRECTION_H

#include "ComponentTests.h"
#include "ComponentTestProxies.h"
#include "UrlRedirection.h"

namespace abr {

class ComponentTestsRedirection : public ComponentTests {
protected:
    virtual void SetUp(); // Will be called at every test initialisation

    porting::string::size_type m_lastSlash;
    porting::string m_uriStem;
    porting::string m_masterPlaylist;
    porting::string m_subchannelPlaylistLow;
    porting::string m_subchannelPlaylistHigh;


    porting::shared_ptr<DownloadRecorderCommon> m_recordedDownloads;
    UrlRedirection m_redirector;
    ProxyTimer m_liveTimer;

    porting::shared_ptr<CallbackProxy> m_downloadRedirector;
    porting::shared_ptr<CallbackProxy> m_downloadContentRedirector;
    porting::shared_ptr<CallbackProxy> m_downloadObjectRewriter;
    porting::shared_ptr<CallbackProxy> m_downloadContentRewriter;
    porting::shared_ptr<CallbackProxy> m_customResponseHeader;
    porting::shared_ptr<CallbackProxy> m_downloadRecorder;
    porting::shared_ptr<CallbackProxy> m_downloadContentRecorder;
    porting::shared_ptr<CallbackProxy> m_filterChannel;

};

class ComponentTestsLiveRedirected : public ComponentTestsRedirection {
};

class ComponentTestsLiveRedirectedM3u8 : public ComponentTestsRedirection {	
};

class ComponentTestsVodDashRedirected : public ComponentTestsRedirection {
};
// I know this isnt a redirection test, but it uses all the same stuff, so may as well re-use.
class ComponentTestsIvOverride : public ComponentTestsRedirection {
};

} // namespace abr

#endif

