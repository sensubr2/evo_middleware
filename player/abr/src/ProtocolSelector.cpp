/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "ProtocolSelector.h"
#include "CopyTransferHandler.h"
#include "HlsProtocol.h"
#include "DocTypeSniffer.h"
#include "Protocol.h"

#include "PortableObjectsXML.h"
#include "DashConstants.h"
#include "DashProtocol.h"

#include "ChunkSegmenter.h"


namespace abr {

    ProtocolSelector::ProtocolSelector(ABR_SESSION session,
                                        const ABR_SESSION_CONFIG& sessionConfig,
                                        IFragmentRequester& fragmentRequester,
                                        AsyncBridgeCallbacks &asyncBridgeCallback,
                                        IDocumentRequester& documentRequester,
                                        IDelayedEventQueue& eventQueue,
                                        BaseDeliveryQueue& deliveryQueue,
                                        ChunkSegmenterProvider& segmenterProvider,
                                        BaseBandwidthPolicy& bandwidthPolicy)
                        : m_session(session)
                        , m_sessionConfig(sessionConfig)
                        , m_fragmentRequester(fragmentRequester)
                        , m_asyncBridgeCallback(asyncBridgeCallback)
                        , m_documentRequester(documentRequester)
                        , m_eventQueue(eventQueue)
                        , m_deliveryQueue(deliveryQueue)
                        , m_segmenterProvider(segmenterProvider)
                        , m_bandwidthPolicy(bandwidthPolicy)
    {
    }

    porting::shared_ptr<TransferHandler> ProtocolSelector::getDocumentTransferHandler(const HttpHandleWrapper::Ptr& handle, 
                                                                                        const porting::string& sourceUri,
                                                                                        porting::auto_ptr<TimeoutModel> timeout, 
                                                                                        const UriRedirection& state,
                                                                                        porting::shared_ptr<porting::vector<porting::string> > requestedPrivateHeaders) {
            
        m_sourceUri = sourceUri;
        porting::shared_ptr<TransferHandler> handler(new CopyTransferHandler(handle, timeout, m_eventQueue, NULL, m_sessionConfig._maximumDownloadManifestSize, requestedPrivateHeaders));
        handler->urlState() = state;
        return handler;
    }

    porting::shared_ptr<Protocol> ProtocolSelector::documentTransferComplete(const porting::string& finalUri, const porting::vector<char>& document, const porting::string& responseTime) {
        porting::shared_ptr<Protocol> protocol;
        switch(DocTypeSniffer::sniffFirstLine(document)) {
    #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
        case DocTypeSniffer::M3U8:
            protocol.reset(new HlsProtocol(m_session, m_sessionConfig, m_deliveryQueue, m_segmenterProvider, m_bandwidthPolicy, m_sourceUri, finalUri, document, m_fragmentRequester, m_asyncBridgeCallback, m_documentRequester, m_eventQueue, responseTime));

            break;
    #endif // ABR_ENABLE_HLS_M3U8_SUPPORT
        case DocTypeSniffer::XML:
            {   // Currently the XMLDocument code will compile but not link if PUGI XML and DASH are not being used ! (no way to detect alternative XML implementations?)
    #if defined(ABR_USE_PUGI_XML) || defined(ABR_ENABLE_DASH_MPD_SUPPORT)
                porting::XMLDocument xmlDocument;
                // Using loadBuffer as document is probably not null-terminated
                if(xmlDocument.loadBuffer(&document[0], document.size()) && !xmlDocument.empty()) {
    #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
                    porting::XMLNode mpdNode = xmlDocument.findChild(dash::constants::nodeNameMPD, dash::constants::xmlns, porting::XmlNsCaseInsensitive);
                    if(!mpdNode.empty()) {
                        // root element named MPD and in expected DASH xml namespace, this should be a DASH document
                        if(m_segmenterProvider.getSplitter().usesSoftwareDemux()) {
                            // Acceptible XML document
                            protocol.reset(new DashProtocol(m_session, m_sessionConfig, m_deliveryQueue, m_segmenterProvider, m_bandwidthPolicy, m_sourceUri, finalUri, document, m_fragmentRequester, m_asyncBridgeCallback, m_documentRequester, m_eventQueue, responseTime));
                        } else {
                            LOG_ERROR("DASH manifest, but not using demux output, not supporting DASH!");
                        }
                    } else {
                        LOG_WARNING("XML Document does not have MPD element, not a DASH manifest");
                    }
    #else
                    LOG_ERROR("Got an XML document, but no Protocol for it, compile with DASH support?");
    #endif // ABR_ENABLE_DASH_MPD_SUPPORT
                    // check for other supported XML document types...
                } else {
                    LOG_WARNING("Can't parse XML document");
                }
    #else
                LOG_WARNING("No XML Parser available");
    #endif
            }
            break;
        default:
            break;
        }
        return protocol;
    }

} // namespace abr // LCOV_EXCL_LINE
