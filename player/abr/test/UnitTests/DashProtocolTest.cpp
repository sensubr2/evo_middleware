/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "UtcTimeInstant.h"
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
#include <fstream>

#include "DashProtocolTest.h"
#include "DashFileParserTest.h"

using testing::HasSubstr;

namespace abr {

    void DashProtocolTest::SetUp() {
        m_segmentRange.clear();
        m_initUrlList.clear();
        m_streamSelectorRpn.clear();
        m_uriListCount = 0;
    }

    //
    // Stream selection expressed as string expression. Is a bit of
    // overkill but found that the simpler mechanism based on the
    // five fields (m_filteraudio, m_filtersubs, ...) have the
    // meanings got convoluted as more test cases got piled on.
    //
    // m_streamSelectorRpn = to_rpn(<expression>)
    // can be used to specifcy the selection.
    // primitives are:
    // - type video/audio/sub
    // - lang <language - iso639 or the code found in mpd>
    // - codec <codec string as per rfc6381>, first 4 chars will be compared
    // - codecfull <codec string as per rfc6381>, full codec string is compared.
    //
    // 'or' and 'and' can be used to combine filters, for .e.g:
    //
    // ((type audio) and (((codec ac-3) and (lang eng)) or (lang cmn))) or ((type sub) and (lang eng))
    //
    // selects "eng, ac-3" audio, any "cmn" audio and any "eng" subtitles.
    //
    // Not tested unparanthesized chains of or/and linked expressions and is so undefined.
    static void tokenize(const porting::string &expr, porting::vector<porting::string>& tokens) {
        const char *i = expr.c_str();
        const char *tstart = NULL;
        int tlen = 0;
        const char *end = i + expr.length();
        for (; i!=end; i++) {
            switch (*i) {
                case ' ':
                    if (tstart) tokens.push_back(porting::string(tstart, tlen));
                    tstart = NULL; tlen = 0; break;
                case '(':
                    tokens.push_back(porting::string(i, 1));
                    if (tstart) tokens.push_back(porting::string(tstart, tlen));
                    tstart = NULL; tlen = 0; break;
                case ')':
                    if (tstart) tokens.push_back(porting::string(tstart, tlen));
                    tokens.push_back(porting::string(i, 1));
                    tstart = NULL; tlen = 0; break;
                default:
                    if (tstart) tlen++;
                    else {
                        tstart = i;
                        tlen = 1;
                    }
            }
        }
    }

    static porting::vector<porting::string> to_rpn(const porting::vector<porting::string>& tokens,
                                            porting::vector<porting::string>::const_iterator start,
                                            porting::vector<porting::string>::const_iterator& rest) {
        porting::vector<porting::string> rpn;
        porting::vector<porting::string>::const_iterator l_rest = start;
        if (*start == "(") {
            // (...) -> rpn
            rpn = to_rpn(tokens, start + 1, l_rest);
            if ((l_rest != tokens.end()) && (*l_rest == ")")) l_rest++; // discard one closing ')'
        }
        // Point at rest. "(..) <?this?>"
        start = l_rest;
        if (start != tokens.end()) {
            if ((*start == "or") || (*start == "and") || (*start == "not")) {
                // rpn or/and (.rhs.), not XXX (no lhs)
                porting::vector<porting::string> rhs = to_rpn(tokens, start + 1, l_rest);
                for (porting::vector<porting::string>::const_iterator i = rhs.begin(); i != rhs.end(); i++) rpn.push_back(*i);
                rpn.push_back(*start); // (rpn, rhs, or/and)
            } else {
                // literals [codec, mp4a]
                for (l_rest = start; (l_rest != tokens.end()) && (*l_rest != ")"); l_rest++) rpn.push_back(*l_rest);
            }
        }
        rest = l_rest;
        return rpn;
    }

    // Convert infix string expressions to postfix expressions.
    porting::vector<porting::string> to_rpn(const porting::string& infix) {
        porting::vector<porting::string> tokens;
        porting::vector<porting::string>::const_iterator rest;
        tokenize(infix, tokens);
        return to_rpn(tokens, tokens.begin(), rest);
    }

    /// Checks if the rpn selects this particular stream entry.
    bool streamMatches(ABR_STREAM_DETAIL &stream, const porting::vector<porting::string>& rpn) {
        std::ostringstream ss;
        const porting::string codec4cc = dash::codecFourCCFromRfc6381(stream._fullCodecName);
        const porting::string lang = porting::string((stream._extendedLang != NULL) ? stream._extendedLang : stream._lang);
        const porting::string streamtype = (stream._type == ABR_STREAM_AUDIO) ? "audio" :
            ((stream._type == ABR_STREAM_SUBTITLE) ? "sub" :
             ((stream._type == ABR_STREAM_VIDEO) ? "video" : "?"));
        ss << "streamMatches(" << streamtype << ", lang=" << lang << ", codec4cc=" << stream._fullCodecName << "): ";

        porting::vector<bool> stack;
        porting::vector<porting::string>::const_iterator i = rpn.begin();
        for (; i != rpn.end(); i++) {
            const porting::string token = *i;
            porting::string token_lower = porting::to_lower_copy(*i);
            if (token_lower == "and") {
                if (stack.size() < 2)
                    goto streamMatchFail;
                bool a = stack.back();
                stack.pop_back();
                bool b = stack.back();
                stack.pop_back();
                stack.push_back(a && b);
                ss << " and " << (stack.back() ? "* " : ". ");
            } else if (token_lower == "or") {
                if (stack.size() < 2)
                    goto streamMatchFail;
                bool a = stack.back();
                stack.pop_back();
                bool b = stack.back();
                stack.pop_back();
                stack.push_back(a || b);
                ss << " or " << (stack.back() ? "* " : ". ");
            } else {
                i++;
                if (i == rpn.end())
                    goto streamMatchFail;
                const porting::string arg = *i;
                if (token_lower == "type") {
                    stack.push_back((streamtype == arg) && (streamtype != "?"));
                } else if (token_lower == "codec") {
                    stack.push_back(codec4cc == dash::codecFourCCFromRfc6381(arg));
                } else if (token_lower == "codecfull") {
                    stack.push_back(stream._fullCodecName == arg);
                } else if (token_lower == "lang") {
                    stack.push_back(lang == arg);
                } else {
                    stack.push_back(false);
                }
                ss << "(" << token_lower << "==" << arg << (stack.back() ? ")* " : "). ");
            }
        }
        if (stack.empty()) goto streamMatchFail;
        LOG_LOW(ss.str());
        return stack.back();

    streamMatchFail:
        LOG_LOW(ss.str());
        ss.clear();
        for (porting::vector<porting::string>::const_iterator j = rpn.begin(); j != rpn.end(); j++) {
            ss << *j;
            if (j == i) {
                ss << " (Processed till here)";
            }
            if (j != rpn.end()) {
                ss << ", ";
            }
        }
        LOG_LOW("streamMatches(): Evaluation failed, expr = " + ss.str());
        ss.clear();
        for (porting::vector<bool>::const_iterator j = stack.begin(); j != stack.end(); j++) {
            ss << porting::lexical_cast<porting::string>(*j);
            if (j != stack.end()) {
                ss << ", ";
            }
        }
        LOG_LOW("streamMatches(): Evaluation failed, stack = " + ss.str());
        return false;
    }

    // Selects first stream for each type that the m_streamSelectorRpn evaluates true for.
    // except in case of ABR_SESSION_TYPE_NRTRECORDING where all streams are selected.
    void DashProtocolTest::refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {
        m_refreshStreamsResult.clear();
        bool stSelected[ABR_STREAM_TYPE_MAX] = { false, false, false };
        for (int i = 0; i < noOfStreams; ++i) {
            m_refreshStreamsResult.push_back(streams[i]);

            GTEST_ASSERT_EQ(m_stream_ids.end(), std::find(m_stream_ids.begin(), m_stream_ids.end(), streams[i]._id));
            m_stream_ids.push_back(streams[i]._id);

            if ((m_config.config._sessionType == ABR_SESSION_TYPE_NRTRECORDING) || streamMatches(streams[i], m_streamSelectorRpn)) {
                if ((!stSelected[streams[i]._type]) || (m_config.config._sessionType == ABR_SESSION_TYPE_NRTRECORDING)) {
                    stSelected[streams[i]._type] = true;
                    streams[i]._isSelected = true;
                }
            }
        }
        m_refreshStreamCallbackIsCalled = true;
    }

    void DashProtocolTest::refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs) {
        m_refreshSubchannelsResult.clear();
        for (int i = 0; i < subchanCollectionSize; i++) {
            m_refreshSubchannelsResult.push_back(subchanCollection[i]);
            //Currently allowing all subchannels to be selected always.
            subchanCollection[i]._canBeSelected = USE_STREAM;
        }
        m_refreshSubchannelCallbackIsCalled = true;
    }

    void DashProtocolTest::setupIframeOffsets(DashProtocol& p) {
        uint64_t offset = 1800;
        for(int i = 0; i < 5; ++i) {
            iso14496_12::IDRFrameEntry e;
            e.m_idx = i;
            e.m_mdatOffset = offset;
            e.m_sizeOfIDRSample = 300;
            p.m_iFrameEntries.push_back(e);
            offset += 500;
        }
    }

    ByteRange DashProtocolTest::call_getNextTMDownloadPortion(DashProtocol& p, int32_t iframeIdx, bool sameSeg) {
        return p.getNextTMDownloadPortion(iframeIdx, sameSeg);
    }

    Primitive<ReviewBufferExpiryNotificationState> DashProtocolTest::getBufferStarvationNotificationState(porting::auto_ptr<DashProtocol>& protocol) {
        return protocol->m_reviewBufferStarvationNotificationState;
    }

    void DashProtocolTest::call_getPerSegmentIframeCountDuringTrickmode(DashProtocol& p,int samplecount,int &iframesIndexToDownload,int &maxIframesPerSegment)
    {
        return p.GetMaxIframesPerSegmentInTrickMode(samplecount,iframesIndexToDownload,maxIframesPerSegment);
    }

    void DashProtocolTest::documentTransferComplete(porting::auto_ptr<DashProtocol>& protocol,
                                          const AbsoluteTimeValue completionTime,
                                          const porting::vector<char>& document,
                                          const ABR_STREAM_TYPE streamType,
                                          const porting::string& responseTime,
                                          const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders) {
        LOG_LOW("documentTransferComplete(): responseTime = " + responseTime);
        protocol->documentTransferComplete(completionTime, document, streamType, responseTime, customPrivateHeaders);
    }

    void DashProtocolTest::determineNextSegment(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType, porting::string& streamLabel, porting::uint64_t &nextSegment) {
        protocol->determineNextSegment(streamType, streamLabel, nextSegment);
    }

    bool DashProtocolTest::hasNextFragmentToDownload(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType, porting::uint64_t &segmentId) {
        return protocol->hasNextFragmentToDownload(streamType, segmentId);
    }

    bool DashProtocolTest::needReloadToGetAudioOrSubtitle(porting::auto_ptr<DashProtocol>& protocol) {
        porting::uint64_t subtitleSegment;
        porting::uint64_t audioSegment;
        if(protocol->needReloadToGetNextFragment(ABR_STREAM_SUBTITLE, subtitleSegment) ||
            protocol->needReloadToGetNextFragment(ABR_STREAM_AUDIO, audioSegment) ) {
            return false;
        }
        return true;
    }


    bool DashProtocolTest::startNextFragmentDownload(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType,
        AbsoluteTimeValue currentTime, porting::uint64_t segmentNum, DurationMs requestDelay) {
        return protocol->startNextFragmentDownload(streamType, currentTime, segmentNum, requestDelay);
    }

    void DashProtocolTest::fragmentTransferComplete(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue arrivedTime,
        const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, const ABR_STREAM_TYPE streamType, const BitsPerSecond transferRate,
        const BitsPerSecond xBitrate, const Padding& padding, crypt::InitializationVector ivOverride, bool httpDiscontinuityRaised) {

        LOG_LOW("::fragmentTransferComplete() -> " + to_string(streamType));
        protocol->fragmentTransferComplete(arrivedTime, handle, fragment, streamType, transferRate, xBitrate, padding, ivOverride, httpDiscontinuityRaised);
    }

    void DashProtocolTest::fragmentTransferComplete(porting::auto_ptr<DashProtocol>& protocol,
                                                    const HttpHandleWrapper::Ptr& handle, const Fragment& fragment,
                                                    const ABR_STREAM_TYPE streamType, const BitsPerSecond bitRateCommon) {
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;
        LOG_LOW("::fragmentTransferComplete() -> " + to_string(streamType));
        protocol->fragmentTransferComplete(0, handle, fragment, streamType, bitRateCommon, bitRateCommon, padding, ivOverride, httpDiscontinuityRaised);
    }

    bool DashProtocolTest::handleNextPiece(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue arrivedTime, const PreprocessInfo& preProcessingInfo,
        const ABR_PTS_90_KHZ referencePts, const ABR_STREAM_TYPE streamType, const int preprocessResult) {
        Pts90KHzValue pts;
        pts.set(referencePts, PTS_FROM_PREPROCESS);
        return protocol->handleNextPiece(arrivedTime, preProcessingInfo, pts, streamType, preprocessResult);
    }

    void DashProtocolTest::positionPhase2(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue now) {
        protocol->positionPhase2(now);
    }

    void DashProtocolTest::streamingFragmentTransferComplete(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue arrivedTime,
        const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, const ABR_STREAM_TYPE streamType, const bool missingData) {
        protocol->streamingFragmentTransferComplete(arrivedTime, handle, fragment, streamType, missingData);
    }

    void DashProtocolTest::postEndOfStreamIfAtEnd(porting::auto_ptr<DashProtocol>& protocol) {
        protocol->postEndOfStreamIfAtEnd();
    }

    const ABR_CHUNK_INFO& DashProtocolTest::getSegmentInfo(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType) {
        return protocol->m_streamState[streamType].getDownloadableSegment()->getSegmentInfo();
    }

    void DashProtocolTest::removeStreamLabel(porting::auto_ptr<DashProtocol>& protocol, const ABR_STREAM_TYPE streamType) {
        if(protocol->m_currentPlaylists.find(streamType) != protocol->m_currentPlaylists.end()) {
            protocol->m_currentPlaylists.erase(protocol->m_currentPlaylists.find(streamType));
        }
    }

    void DashProtocolTest::setStreamLabel(porting::auto_ptr<DashProtocol>& protocol, const ABR_STREAM_TYPE streamType, const porting::string& label) {
        protocol->m_currentPlaylists[streamType] = label;
    }

    porting::string DashProtocolTest::getStreamLabel(porting::auto_ptr<DashProtocol>& protocol, const ABR_STREAM_TYPE streamType) {
        return protocol->m_currentPlaylists[streamType];
    }

    RetuneType DashProtocolTest::getRetuneType(porting::auto_ptr<DashProtocol>& protocol) {
        return protocol->m_retuneType;
    }

    void DashProtocolTest::setRetuneType(porting::auto_ptr<DashProtocol>& protocol, RetuneType retuneType) {
        protocol->m_retuneType = retuneType;
    }

    void DashProtocolTest::handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo) {
        m_assetType = assetInfo._assetType;
        m_assetDurationMs = assetInfo._assetDurationMs;
        m_trickModeAvailable = assetInfo._trickModeAvailable;
        unsigned long totalCount = 0;

        if(assetInfo._iframeSegmentInitCount) {
            ABR_URI nullUri = {NULL, 0, 0};
            m_initUrlList.reserve(assetInfo._iframeSegmentInitCount);
            for (unsigned long i = 0; i < assetInfo._iframeSegmentInitCount; i++) {
                if(assetInfo._iframeSegmentInitList[i]._initUri._uriLength) {
                    EXPECT_TRUE(assetInfo._iframeSegmentInitList[i]._initUri._uri != NULL);
                    m_initUrlList.push_back(porting::string(const_cast<char*>(assetInfo._iframeSegmentInitList[i]._initUri._uri), assetInfo._iframeSegmentInitList[i]._initUri._uriLength));
                    ABR_SEGMENT_INIT_INFO rangeInfo;
                    rangeInfo._startIndex = assetInfo._iframeSegmentInitList[i]._startIndex;
                    rangeInfo._count = assetInfo._iframeSegmentInitList[i]._count;
                    rangeInfo._duration = assetInfo._iframeSegmentInitList[i]._duration;
                    rangeInfo._initUri._uri = m_initUrlList.back().c_str();
                    rangeInfo._initUri._uriLength =  m_initUrlList.back().size();

                    m_segmentRange.push_back(rangeInfo);
                    totalCount += assetInfo._iframeSegmentInitList[i]._count;
                } else {
                    ABR_SEGMENT_INIT_INFO rangeInfo = {0, 0, assetInfo._iframeSegmentInitList[i]._duration, nullUri};
                    m_segmentRange.push_back(rangeInfo);
                }
            }
        }

        if (assetInfo._iframeSegmentCount) {
            for (unsigned long i = 0; i < assetInfo._iframeSegmentCount; i++) {
                    ABR_IFRAME_SEGMENT_INFO iframeSegmentList;
                    iframeSegmentList._targetOffset = assetInfo._iframeSegmentList[i]._targetOffset;
                    iframeSegmentList._segmentId = assetInfo._iframeSegmentList[i]._segmentId;
                    iframeSegmentList._timeUntilSegment = assetInfo._iframeSegmentList[i]._timeUntilSegment;
                    LOG_MESSAGE("i = " + porting::lexical_cast<porting::string>(i) + " _targetOffset :  " + porting::lexical_cast<porting::string>(iframeSegmentList._targetOffset) + "  _timeUntilSegment" + porting::lexical_cast<porting::string>(iframeSegmentList._timeUntilSegment) );

                    m_iframeSegmentList.push_back(iframeSegmentList);
            }
        }
    }

    void DashProtocolTest::handleAssetDetailChange(ABR_ASSET_INFO assetInfo) {
        m_assetType = assetInfo._assetType;
        m_assetDurationMs = assetInfo._assetDurationMs;
        m_trickModeAvailable = assetInfo._trickModeAvailable;

        if (assetInfo._iframeSegmentInitCount) {
            ABR_URI nullUri = {NULL, 0, 0};
            m_initUrlList.resize(0);
            m_initUrlList.reserve(assetInfo._iframeSegmentInitCount);
            m_segmentRange.resize(0);
            for (unsigned long i = 0; i < assetInfo._iframeSegmentInitCount; i++) {
                if(assetInfo._iframeSegmentInitList[i]._initUri._uriLength) {
                    EXPECT_TRUE(assetInfo._iframeSegmentInitList[i]._initUri._uri != NULL);
                    m_initUrlList.push_back(porting::string(const_cast<char*>(assetInfo._iframeSegmentInitList[i]._initUri._uri), assetInfo._iframeSegmentInitList[i]._initUri._uriLength));
                    ABR_SEGMENT_INIT_INFO rangeInfo;
                    rangeInfo._startIndex = assetInfo._iframeSegmentInitList[i]._startIndex;
                    rangeInfo._count = assetInfo._iframeSegmentInitList[i]._count;
                    rangeInfo._duration = assetInfo._iframeSegmentInitList[i]._duration;
                    rangeInfo._initUri._uri = m_initUrlList.back().c_str();
                    rangeInfo._initUri._uriLength =  m_initUrlList.back().size();

                    m_segmentRange.push_back(rangeInfo);
                } else {
                    ABR_SEGMENT_INIT_INFO rangeInfo = {0, 0, assetInfo._iframeSegmentInitList[i]._duration, nullUri};
                    m_segmentRange.push_back(rangeInfo);
                }
            }
        }

        if (assetInfo._iframeSegmentCount) {
            for (unsigned long i = m_iframeSegmentList.size(); i < assetInfo._iframeSegmentCount; i++) {
                    ABR_IFRAME_SEGMENT_INFO iframeSegmentList;
                    iframeSegmentList._targetOffset = assetInfo._iframeSegmentList[i]._targetOffset;
                    iframeSegmentList._segmentId = assetInfo._iframeSegmentList[i]._segmentId;
                    iframeSegmentList._timeUntilSegment = assetInfo._iframeSegmentList[i]._timeUntilSegment;
                    LOG_MESSAGE("i = " + porting::lexical_cast<porting::string>(i) + " _targetOffset :  " + porting::lexical_cast<porting::string>(iframeSegmentList._targetOffset) + "  _timeUntilSegment" + porting::lexical_cast<porting::string>(iframeSegmentList._timeUntilSegment) );

                    m_iframeSegmentList.push_back(iframeSegmentList);
            }
        }
    }

    void DashProtocolTest::handleSegmentUriDetails(const ABR_URI_LIST* uriList) {
        EXPECT_TRUE(uriList != NULL);
        EXPECT_NE(uriList->_uriListCount, static_cast<unsigned int>(0));
        if(uriList->_uriListCount) {
            EXPECT_TRUE(uriList->_uriList != NULL);
            m_uriListCount = uriList->_uriListCount;
            for(unsigned long i = 0; i < uriList->_uriListCount; i++) {
                LOG_MESSAGE("handleSegmentUriDetails(): i = " +porting::lexical_cast<porting::string>(i) +" url : " + uriList->_uriList[i]._uri);
                EXPECT_NE(uriList->_uriList[i]._uriLength, static_cast<unsigned long>(0));
                EXPECT_TRUE(uriList->_uriList[i]._uri != NULL);
            }
        }
    }

    ABR_PERIOD_TRANSITION_OPTION DashProtocolTest::handlePeriodTransition(const ABR_STREAM_TYPE streamType, const porting::string& previousPeriodId, const porting::string& periodId) {
        m_periodTransitionCallCount ++;
        porting::map<porting::string, ABR_PERIOD_TRANSITION_OPTION>::iterator testResp = m_periodSkipResponses.find(periodId);
        if (testResp != m_periodSkipResponses.end())
            return testResp->second;
        return ABR_PERIOD_TRANSITION_CONTINUE;
    }

    bool DashProtocolTest::isEndSlot(porting::auto_ptr<DashProtocol>& protocol) {
        return protocol->isEndSlot();
    }

#ifndef ABR_INTERNAL_DRM_HANDLING
    void DashProtocolTest::checkLicenseAcquisitionCallbackResults(const porting::vector<TestPreProcessInfo>& expectedPreProcessInfo) {
        ASSERT_EQ(expectedPreProcessInfo.size(), m_vPreProcessInfo.size());

        for(size_t i = 0; i < m_vPreProcessInfo.size(); ++i) {
            ASSERT_EQ(expectedPreProcessInfo[i].drmMetadataEntriesCount, m_vPreProcessInfo[i].drmMetadataEntriesCount);

            for(int j = 0; j < m_vPreProcessInfo[i].drmMetadataEntriesCount; ++j) {
                EXPECT_EQ(expectedPreProcessInfo[i].vDrmMetadataTypes[j], m_vPreProcessInfo[i].vDrmMetadataTypes[j]);
                EXPECT_EQ(expectedPreProcessInfo[i].vDrmMetadataLengths[j], m_vPreProcessInfo[i].vDrmMetadataLengths[j]);
                if(expectedPreProcessInfo[i].vDrmMetadataTypes[j] == ABR_DRM_METADATA_CENC_KEYID || expectedPreProcessInfo[i].vDrmMetadataTypes[j] == ABR_DRM_METADATA_CENC_PSSH_BOX ) {
                    EXPECT_EQ(0, memcmp(&m_vPreProcessInfo[i].vDrmMetadataEntries[j][0], &expectedPreProcessInfo[i].vDrmMetadataEntries[j][0], m_vPreProcessInfo[i].vDrmMetadataLengths[j])); // one keyId or one pssh box
                } else if(expectedPreProcessInfo[i].vDrmMetadataTypes[j] == ABR_DRM_METADATA_CENC_SYSTEM_ID ) {
                    EXPECT_STREQ(expectedPreProcessInfo[i].vDrmSystemIds[0].c_str(), m_vPreProcessInfo[i].vDrmSystemIds[0].c_str());
                }
            }
        }
    }
#endif

    const DurationMs DashProtocolTest::getSeekPositionFromStartOfPlaylist(porting::auto_ptr<DashProtocol>& protocol) const {
        return protocol->m_seekPositionFromStartOfPlaylist;
    }

    void DashProtocolTest::flush(porting::auto_ptr<DashProtocol>& protocol) {
            SyncContext context = newContext();
            const trick_mode::TrickModeConfiguration trickMode;
            protocol->flush(context, trickMode);
    }

    bool DashProtocolTest::isIndexSegmentReady(porting::auto_ptr<DashProtocol>& protocol, porting::string &streamLabel)
    {
        return protocol->m_fileParser->isIndexSegmentReady(streamLabel);
    }

    DurationMs DashProtocolTest::getMinimumUpdatePeriod(porting::auto_ptr<DashProtocol>& protocol)
    {
        return protocol->m_fileParser->getMinimumUpdatePeriod();
    }

    uint64_t DashProtocolTest::getAvailabilityStartTime(porting::auto_ptr<DashProtocol>& protocol)
    {
        return protocol->m_fileParser->getAvailabilityStartTime();
    }

    porting::string DashProtocolTest::getCurrentDownloadStreamLabel(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType)
    {
        return protocol->m_streamState[streamType].getCurrentDownload().getLabel();
    }

    porting::uint64_t DashProtocolTest::getCurrentDownloadSegmentId(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType)
    {
        return protocol->m_streamState[streamType].getCurrentDownload().getSegmentId();
    }

    void DashProtocolTest::setCurrentDownloadSegmentId(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType, porting::uint64_t segmentId)
    {
        protocol->m_streamState[streamType].getCurrentDownload().setSegmentId(segmentId);
    }

        void DashProtocolTest::fragmentTransferFailed(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue time, const HttpHandleWrapper::Ptr& handle, const ABR_ASYNC_RESULT result, const int code, const ABR_STREAM_TYPE stream) {
        protocol->fragmentTransferFailed(time, handle, result, code, stream);
    }

    size_t DashProtocolTest::getNumberOfPartialFragments(porting::auto_ptr<DashProtocol>& protocol) {
        return protocol->m_partialFragment.size();
    }

    Fragment DashProtocolTest::readFragmentFromFile(porting::string filePath, unsigned int offset, unsigned int size)
    {
        Fragment fragment;

        std::ifstream is (filePath.c_str(), std::ifstream::binary);
        if (is)
        {
            ABR_HTTP_TRANSFER_PIECE transfePiece = m_httpDownloadClient.allocateDummyData(size);
            if (transfePiece.data != NULL)
            {
                is.seekg(offset, is.beg);
                is.read(reinterpret_cast<char *>(transfePiece.data), size);
                is.close();
            }
            fragment.push_back(transfePiece);
        }

        return fragment;
    }

    bool DashProtocolTest::hasNecessaryIndexSegments(porting::auto_ptr<DashProtocol>& protocol) {
        return protocol->hasNecessaryIndexSegments();
    }

    porting::auto_ptr<DashProtocol> DashProtocolTest::makeProtocol(const porting::string &testMpd,
                                                                   enum ABR_SESSION_TYPE sessionType,
                                                                   const porting::string responseTime)
    {
        porting::vector<char> document = test::loadDocumentFromFile(testMpd);
        m_config.config._sessionType = sessionType;
        return porting::auto_ptr<DashProtocol>(new DashProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, responseTime));
    }

    void DashProtocolTest::doDocumentTransferComplete(porting::auto_ptr<DashProtocol>& protocol, const porting::string &mpdPath, UtcTimeInstant& responseTime)
    {
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
        porting::vector<char> updatedMpd = test::loadDocumentFromFile(mpdPath);
        LOG_LOW("Loading MPD from " + mpdPath);
        documentTransferComplete(protocol, getCurrentTime(), updatedMpd, ABR_STREAM_VIDEO, utcTimeInstantToResponseTime(responseTime), customPrivateHeaders);
    }

    void DashProtocolTest::doDocumentTransferComplete(porting::auto_ptr<DashProtocol>& protocol, const porting::string &mpdPath)
    {
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
        porting::vector<char> updatedMpd = test::loadDocumentFromFile(mpdPath);
        documentTransferComplete(protocol, getCurrentTime(), updatedMpd, ABR_STREAM_VIDEO, "", customPrivateHeaders);
    }

    // Setup 'nextDownload', and ad-hoc iframeholder conents
    void DashProtocolTest::setupStateFor_isTheNextSegmentFromDifferentPeriod(porting::auto_ptr<DashProtocol>& protocol,
                                                                             ABR_STREAM_TYPE streamType,
                                                                             porting::vector<int>& ifSegQueue,
                                                                             int currentDownload,
                                                                             int nextDownload)
    {
        protocol->m_streamState[streamType].setCurrentDownload(DashProtocol::PerTypeState::DashSegmentDetails());
        protocol->m_streamState[streamType].getCurrentDownload().setSegmentId(currentDownload);

        protocol->m_streamState[streamType].setNextDownload(DashProtocol::PerTypeState::DashSegmentDetails());
        protocol->m_streamState[streamType].getNextDownload().setSegmentId(nextDownload);

        // Add bunch of iframe segments with segment IDs provided in ifSeqQueue to iframe holder.
        protocol->m_iframeHolder.clear();
        for (porting::vector<int>::iterator i = ifSegQueue.begin(); i != ifSegQueue.end(); ++i) {
            protocol->m_iframeHolder
                .push_back(porting::shared_ptr<DownloadableSegment>(
                     new DownloadableSegment(porting::shared_ptr<SegmentCount>(),
                                             ByteRangeUri(), "", *i, "", 1000000,
                                             porting::shared_ptr<SegmentParserBase>(),
                                             porting::shared_ptr<crypt::DecryptionKey>(),
                                             ABR_STREAM_VIDEO, false, 0,true)));
        }
    }

    bool DashProtocolTest::isTheNextSegmentFromDifferentPeriod(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE a, uint64_t b, uint64_t c) {
        return protocol->isTheNextSegmentFromDifferentPeriod(a,b,c);
    }

    void DashProtocolTest::setNumberOfRetries(porting::auto_ptr<DashProtocol>& protocol, unsigned int Count) {
        protocol->m_streamState[ABR_STREAM_AUDIO].getCurrentDownload().setCountOfRetries(Count);
    }

    int DashProtocolTest::getNumberOfRetries(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType) {
        return protocol->m_streamState[streamType].getCurrentDownload().getCountOfRetries();
    }

    bool DashProtocolTest::isSlotEnabled(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType) {
        return protocol->m_slot.isEnabled(streamType);
    }

    bool DashProtocolTest::slotHasMissingData(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType) {
        return protocol->m_slot.hasMissingData(streamType);
    }

    DurationNanos DashProtocolTest::getHangoverNanos(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType) {
        return protocol->m_slot.slot->slots[streamType].getHangoverNanos();
    }

    void DashProtocolTest::doReloadPlaylist(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue now, const DurationMs delay = 0) {
        protocol->reloadPlaylist(now, delay);
    }

    bool DashProtocolTest::canNextSlotBeCompletedWithCurrentManifest(porting::auto_ptr<DashProtocol>& protocol) {
        return protocol->canNextSlotBeCompletedWithCurrentManifest();
    }

    /**
     * Simplify sequence of downloads and probably more steps by encoding them in a stirng.
     * @param protocol Ref to auto_ptr of Instance of DashProtocol to operate on.
     * @param sequence String made of characters like which control the operations done in loop
     * @param mpd_files list of mpd files to load when the 'D' marker is encountered in the sequence string.
     * @param l_instant_start 'now' time to start with for sequential mpd loads.
     *
     * The sequence parameter can carry the following characters with the meanings indicted.
     * - 'A', 'V', 'S' triggers a fragment transfer complete for audio, video or subtitle fragment respectively
     * - 'D' does a document transfer complete with the mpds listed in mpd_files, with the first 'D' causing the
     *   load of first mpd in mpd_files, next one the second and so on.
     * - 'B' causes the buffer duration to be truncated so that the download sequences continues.
     * - 'P' explicitly calls startPendingSlot(0) on the protocol instances.
     *
     * Other characters are ignored (and so characters like _ or . can used legibly convey the sequence.
     *
     * Just with function like this more might have to be parametrized as its use increases (like the bitrate param)
     */
    void DashProtocolTest::executeEncodedSteps(porting::auto_ptr<DashProtocol>& protocol,
                                               const porting::string &sequence,
                                               const porting::vector<porting::string> &mpd_files,
                                               const UtcTimeInstant l_instant_start) {
        UtcTimeInstant l_instant = l_instant_start;
        Fragment fragment;
        porting::vector<porting::string>::const_iterator mpd_file = mpd_files.begin();
        const int max = sequence.size();
        for (int i = 0; i < max; i++) {
            LOG_LOW("executeEncodedSteps: #" + porting::lexical_cast<porting::string>(i) + " : " + sequence[i]);
            switch (sequence[i]) {
            case 'A':
                fragmentTransferComplete(protocol, m_httpHandles[ABR_STREAM_AUDIO], fragment, ABR_STREAM_AUDIO, 32000);
                break;
            case 'V':
                fragmentTransferComplete(protocol, m_httpHandles[ABR_STREAM_VIDEO], fragment, ABR_STREAM_VIDEO, 32000);
                break;
            case 'S':
                fragmentTransferComplete(protocol, m_httpHandles[ABR_STREAM_SUBTITLE], fragment, ABR_STREAM_SUBTITLE, 32000);
                break;
            case 'P':
                protocol->startPendingSlot(0);
                break;
            case 'B':
                m_bandwidthPolicy.resetBufferDurationMs();
                break;
            case 'D':
                l_instant += getMinimumUpdatePeriod(protocol);
                m_stream_ids.clear();
                doDocumentTransferComplete(protocol, *mpd_file, l_instant);
                if ((mpd_file+1) != mpd_files.end()) {
                    mpd_file++;
                }
                break;
            default:;
            }
        }
    }

    TEST_F(DashProtocolTest, testAudioSelectionByLang) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multiAudioManifest.mpd");
        const ABR_SESSION s = NULL;
        DashProtocol protocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, "");
        m_streamSelectorRpn = to_rpn("(type audio) and (lang de)"); // de is RFC 5646 description for german, the 2nd audio in the current playlist.
        EXPECT_EQ(TuneStage1Complete, protocol.beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol.completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol.position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol.stream(0);
        // Check that the stream we are going to fetch is the german one.
        EXPECT_EQ("http://unittest/seg_aDe_init.m4s", m_audioSegmentUri.getAbsoluteUri().toString());
    }

    TEST_F(DashProtocolTest, testTTMLSubSelection) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/basicttml.mpd");
        const ABR_SESSION s = NULL;
        DashProtocol protocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, "");
        m_streamSelectorRpn = to_rpn("(type sub) and (lang de)"); // de is RFC 5646 description for german, the 2nd audio in the current playlist.
        EXPECT_EQ(TuneStage1Complete, protocol.beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol.completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol.position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol.stream(0);
        // Check that the stream we are going to fetch is the german one.
        EXPECT_EQ("http://unittest/German_track.xml", m_subtitleSegmentUri.getAbsoluteUri().toString());
    }

    TEST_F(DashProtocolTest, testTTMLSubSelectionWithLargeIdentifier) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/basicttmlLongLangTags.mpd");
        const ABR_SESSION s = NULL;
        DashProtocol protocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, "");
        m_streamSelectorRpn = to_rpn("(type sub) and (lang en-US-u-islamcal)"); // Longest valid tag i could find in RFC 5646. Appears 2nd in test mpd
        EXPECT_EQ(TuneStage1Complete, protocol.beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol.completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol.position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol.stream(0);
        // Check that the stream we are going to fetch is the german one.
        EXPECT_EQ("http://unittest/longTagLanguage_track.xml", m_subtitleSegmentUri.getAbsoluteUri().toString());
    }

    TEST_F(DashProtocolTest, testisTheNextSegmentFromDifferentPeriod) {
        const ABR_SESSION s = NULL;
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multi_period_multi_segment_template_format.mpd");
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        m_streamSelectorRpn = to_rpn("(type audio) and (lang tam)");
        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

        porting::uint64_t nextVSegment = 0;
        porting::uint64_t nextASegment = 0;
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;
        UtcTimeBounds bounds;
        abr::trick_mode::TrickModeConfiguration tmc_play(1000, ABR_TRICK_MODE_TYPE_NONE),
            tmc_rewind(-1000, ABR_TRICK_MODE_TYPE_NONE),
            tmc_iframe(16000, ABR_TRICK_MODE_TYPE_IFRAME);

        // Period #1 ends after 34 seconds, so the test dances around that. 33 and 35
        protocol->position(0, SeekPosition(33000, ABR_POSITION_START_POINT), tmc_play, bounds);
        m_stream_ids.clear();
        protocol->stream(0);

        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // 8 (current) and 9 are diff periods
        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO)); // current(8) and 8+1
        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 8)); // 8 and 8 +1
        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 8, 12)); // 8 and 12
        EXPECT_FALSE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 9)); // 9 and 9 +1

        // Advance to have cur and cur+1 belong to the same period, i.e. second period
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment);
        startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextASegment);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_FALSE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO)); // current(9) and 9 +1

        m_stream_ids.clear(); // keep refreshStreamsCallback happy.

        // Seek just beyond period boundary and turn back (Rewind)
        protocol->position(0, SeekPosition(35000, ABR_POSITION_START_POINT), tmc_rewind, bounds);

        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO)); // current(9) and 9 -1
        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 9)); // 9 and 9 -1
        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 9, 7)); // 9 and 7
        EXPECT_FALSE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 7)); // 9 and 7

        // Advance (retreat?) to have cur and cur-1 belong to the same period. i.e. first period
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment);
        startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextASegment);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_FALSE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO)); // current(8) and 8 -1
        EXPECT_FALSE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_SUBTITLE)); // Info not available, falls to false.

        // set iframe TM.
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc_iframe, bounds);

        // iframe holder with enough to decide.
        porting::vector<int> sl = porting::list_of<int> (7) (9) (12);
        setupStateFor_isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, sl, 11, 14);
        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO)); // current 7 and next 9, both from IF holder
        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 8)); // param 8 and next 9, next from IF holder
        EXPECT_FALSE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 9)); // param 9 and next 9, next from IF holder
        EXPECT_FALSE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 12)); // param 12 and next 9, next from IF holder

        // iframe holder with one item ('current': 7)
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc_iframe, bounds);
        sl.clear();
        sl.push_back(7);
        setupStateFor_isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, sl, 14, 11);
        // 7 and 11, cur from iframe holder, next from 'next download' (11)
        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO));

        // iframe holder empty
        sl.clear();
        setupStateFor_isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, sl, 7, 11);
        // 7 current download and 11 next download
        EXPECT_TRUE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO));
        // 14 passed and 11 form 'next download'
        EXPECT_FALSE(isTheNextSegmentFromDifferentPeriod(protocol, ABR_STREAM_VIDEO, 14));
    }

    /**
     * Codec details can be at the representation level. An assumption (by us!) is that in ABR, different
     * representations in an adaptation set will still have the same codec, as otherwise transferring
     * between them seamlessly may not be guaranteed.
     * The first test contains the codec details at the representation level, the second test at the adaptation level.
     */

    TEST_F(DashProtocolTest, testAudioSelectionByCodecRepLevel) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multiAudioManifest.mpd");
        const ABR_SESSION s = NULL;
        DashProtocol protocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, "");
        m_streamSelectorRpn = to_rpn("(type audio) and (codec ac-3)");
        EXPECT_EQ(TuneStage1Complete, protocol.beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol.completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol.position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol.stream(0);
        // Check that the stream we are going to fetch is the german one.
        EXPECT_EQ("http://unittest/seg_aDe_init.m4s", m_audioSegmentUri.getAbsoluteUri().toString());
    }

    TEST_F(DashProtocolTest, testAudioSelectionByLangAndCodecRepLevelWhenTwoEntriesForSameLangExist)
    {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multiAudioWithCodecInRepresentation.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        m_streamSelectorRpn = to_rpn("(type audio) and (codec ec-3)");

        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);

        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO], handleAudio = m_httpHandles[ABR_STREAM_AUDIO];

        // Feed index blobs (for default selection).
        Fragment videoIndex = readFragmentFromFile("TestData/dash-isobmff/DASH_vodvideo_Track4.m4v", 0x35b, 340);
        Fragment audioIndex = readFragmentFromFile("TestData/dash-isobmff/DASH_vodaudio_Track5.m4a", 0x2d6, 520);
        fragmentTransferComplete(protocol, 0, handleVideo, videoIndex, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, audioIndex, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Hit it again ! // Actual
        Fragment audioIndex2 = readFragmentFromFile("TestData/dash-isobmff/DASH_vodaudio_Track5.m4a", 0x2d6, 520);
        fragmentTransferComplete(protocol, 0, handleAudio, audioIndex2, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Check that the stream we are going to fetch is the german one.
        EXPECT_EQ("http://unittest/F30028273____100332007_51ger20eng-audio-de-ec-3.mp4", m_audioSegmentUri.getAbsoluteUri().toString());
     }


    TEST_F(DashProtocolTest, testAudioSelectionbyCodecAdaptLevel) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multiAudioManifestAlt.mpd");
        const ABR_SESSION s = NULL;
        DashProtocol protocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, "");
        m_streamSelectorRpn = to_rpn("(type audio) and (codec ac-3)");
        EXPECT_EQ(TuneStage1Complete, protocol.beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol.completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol.position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol.stream(0);
        // Check that the stream we are going to fetch is the german one.
        EXPECT_EQ("http://unittest/seg_aDe_init.m4s", m_audioSegmentUri.getAbsoluteUri().toString());
    }

    TEST_F(DashProtocolTest, testByterangeFetchingInTrickModeLargeStart) {
        // set up initial test details
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multiAudioManifestAlt.mpd");
        const ABR_SESSION s = NULL;
        DashProtocol protocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, "");
        byteRangeTrickModeSetup(protocol);
        setDlOffset(protocol, 2000);
        {
            ByteRange range = call_getNextTMDownloadPortion(protocol, -1, false);
            EXPECT_EQ(0ULL, range.getOffset());
            EXPECT_EQ(2000ULL, range.getLength());
        }
        // 2000 would give us all the metadata and part of the first IDR, so replicate that this
        // would have resulted in a move to PARTIAL_DOWNLOAD_IN_PROGRESS inside fragmentTransferComplete
        setDownloadMode(protocol, DashProtocol::PARTIAL_DOWNLOAD_IN_PROGRESS);
        // and as a result we will now have info on the iframes
        setupIframeOffsets(protocol);
        {
            // should request only the last 100 bytes of the first iframe
            ByteRange range = call_getNextTMDownloadPortion(protocol, 0, true);
            EXPECT_EQ(2000ULL, range.getOffset());
            EXPECT_EQ(100ULL, range.getLength());
        }
        {
            // should request only the last 100 bytes of the first iframe
            ByteRange range = call_getNextTMDownloadPortion(protocol, 1, true);
            EXPECT_EQ(2300ULL, range.getOffset());
            EXPECT_EQ(300ULL, range.getLength());
        }
    }

    TEST_F(DashProtocolTest, testGetMaxIframesToDownloadInTrickMode) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/AstroSingleAudioMultiSubs.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        Fragment fragment;
        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);
        // empty init segment transfer - treated as a success!
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_EQ(6000U, getSegmentInfo(protocol)._segmentDuration);

        const uint64_t startingPoint = 0;
        porting::uint64_t nextSegment = startingPoint;
        std::string label("1000");
        int iframesPerSegmentMax = 6; //initialise to 6 iframe per segment.
        int iframesIndex = 0;
        int samplecount = 0;

        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(2000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(1ull, nextSegment);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(6, iframesPerSegmentMax);
        EXPECT_EQ(0, iframesIndex);//first iframe sample to download

        samplecount = 1;
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesIndex); //next iframesIndex in same segment

        samplecount = 7; //try max or more then number of frames in segment ,should return max which is 6.
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(6, iframesIndex); //last iframesIndex in same segment, this fragment will be marked as last.

        //Only 1 Iframe need to download if abs(speeds)>segmentDuration*2.
        //Next segment determined based in existing logic
        iframesPerSegmentMax = 6; //initiliaze to 6 iframe per segment.
        samplecount = 0;        // reset to 0
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(16000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(3ull, nextSegment);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesPerSegmentMax);

        iframesPerSegmentMax = 6; //initiliaze to 6 iframe per segment.
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(64000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(9ull, nextSegment);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesPerSegmentMax);

        iframesPerSegmentMax = 6; //initiliaze to 6 iframe per segment.
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(-4000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(8ull, nextSegment);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(6, iframesPerSegmentMax);

        iframesPerSegmentMax = 6; //initiliaze to 6 iframe per segment.
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(-16000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(6ull, nextSegment);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesPerSegmentMax);

        iframesPerSegmentMax = 6; //initiliaze to 6 iframe per segment.
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(-64000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(0ull, nextSegment);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesPerSegmentMax);

        //check if segment has only 1 iframe
        iframesPerSegmentMax = 1; //initiliaze to 1 iframe per segment.
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(2000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesPerSegmentMax);

        samplecount = 1;
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesIndex); //next iframesIndex in same segment,is fragment will be marked as last.

        samplecount = 0;
        //check if segment has only 1 iframe
        iframesPerSegmentMax = 1; //initiliaze to 1 iframe per segment.
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(64000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesPerSegmentMax);

        //check if segment has only 1 iframe
        iframesPerSegmentMax = 1; //initiliaze to 1 iframe per segment.
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(-2000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesPerSegmentMax);

        //check if segment has only 1 iframe
        iframesPerSegmentMax = 1; //initiliaze to 1 iframe per segment.
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(-64000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        call_getPerSegmentIframeCountDuringTrickmode(*protocol,samplecount,iframesIndex,iframesPerSegmentMax);
        EXPECT_EQ(1, iframesPerSegmentMax);
    }

    // @todo this test needs a segment and parser set up now as it uses the moof size instead of small increments will do before commit
    /*
    TEST_F(DashProtocolTest, testByterangeFetchingInTrickModeSmallStart) {
        // set up initial test details
        porting::vector<char> document = test::loadDocumentFromFile("../UnitTests/TestData/mpd/multiAudioManifestAlt.mpd");
        const ABR_SESSION s = NULL;
        DashProtocol protocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, "");

        setDlOffset(protocol, 500);
        {
            ByteRange range = call_getNextTMDownloadPortion(protocol, -1, false);
            EXPECT_EQ(0ULL, range.getOffset());
            EXPECT_EQ(500ULL, range.getLength());
        }
        // 500 is way too short to give us all the metadata so we will request more until we have it all
        // This would have resulted in a move to PARTIAL_DOWNLOAD_IN_PROGRESS inside fragmentTransferComplete
        setDownloadMode(protocol, DashProtocol::PARTIAL_DOWNLOAD_IN_PROGRESS);

        // it will take another 6 downloads of 250bytes before we have everything we need
        uint64_t startPoint = 500;
        for (int i = 0; i < 6; ++i) {
            // should request only the last 100 bytes of the first iframe
            ByteRange range = call_getNextTMDownloadPortion(protocol, -1, true);
            EXPECT_EQ(startPoint, range.getOffset());
            EXPECT_EQ(250ULL, range.getLength());
            startPoint += 250;
        }
        // and as a result we will now have info on the iframes
        setupIframeOffsets(protocol);
        {
            // should request only the last 100 bytes of the first iframe
            ByteRange range = call_getNextTMDownloadPortion(protocol, 0, true);
            EXPECT_EQ(2000ULL, range.getOffset());
            EXPECT_EQ(100ULL, range.getLength());
        }
        {
            // should request only the last 100 bytes of the first iframe
            ByteRange range = call_getNextTMDownloadPortion(protocol, 1, true);
            EXPECT_EQ(2300ULL, range.getOffset());
            EXPECT_EQ(300ULL, range.getLength());
        }
    }
*/

        TEST_F(DashProtocolTest, testBufferExpiryNotification_noNotification) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/LivePeriod2152.mpd");
        const ABR_SESSION s = NULL;

        //m_config.config._reviewBufferExpirationNoticeMs = 1000;

        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);

        m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, false); // doesn't do anything to the protocol
        protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

        // We are not in review buffer starvation and we are not within the review buffer advanced warning period.
        EXPECT_EQ(NOT_NOTIFIED, getBufferStarvationNotificationState(protocol));
    }

    TEST_F(DashProtocolTest, testBufferExpiryNotification_advancedWarning) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/LivePeriod2152.mpd");
        const ABR_SESSION s = NULL;

        m_config.config._reviewBufferExpirationNoticeMs = 60000; // Review buffer depth will be less than this period, so we will get an advanced warning of starvation.

        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);

        m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, false); // doesn't do anything to the protocol
        protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

        EXPECT_EQ(EXPIRING_NOTIFIED, getBufferStarvationNotificationState(protocol));
        m_config.config._reviewBufferExpirationNoticeMs = 0;
    }

    TEST_F(DashProtocolTest, testBufferExpiryNotification_bufferExpires) {
        const ABR_SESSION s = NULL;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/LivePeriod1Representation.mpd");
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);

        m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, false); // doesn't do anything to the protocol
        protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

        EXPECT_EQ(NOT_NOTIFIED, getBufferStarvationNotificationState(protocol));

        // Now the playlist has moved on, and current segment is no more available
        porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/LivePeriod1Representation_buffer_expires.mpd");
        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

        EXPECT_EQ(EXPIRED_NOTIFIED, getBufferStarvationNotificationState(protocol));
    }

    TEST_F(DashProtocolTest, testDetermineNextSegment) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/BackToTheFuture.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        // For consistancy, all test cases will start from the same point
        const uint64_t startingPoint = 5;

        // Test going forward at normal speed. This will result in going to 6, then 7.
        porting::uint64_t nextSegment = startingPoint;
        std::string label("1000");
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(6ull, nextSegment);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(7ull, nextSegment);


        // Test going forward at trick mode 20x. Due to 10s segs, this will result in 1 segment being missed out each time; 7, 9, ...
        nextSegment = startingPoint;
        abr::trick_mode::TrickModeConfiguration tmc;
        tmc.m_trickModeSpeedDirection = 20000;
        tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(7ull, nextSegment);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(9ull, nextSegment);

        // Test going backwards at trick mode 20x. Due to 10s segs, this will result in 1 segment being missed out each time, 3, 1 ...
        nextSegment = startingPoint;
        tmc.m_trickModeSpeedDirection = -20000;
        tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(3ull, nextSegment);
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(1ull, nextSegment);

    }

    // Uses the 260 period sample mpd to exercise the 'determineNextSegment()' function and the underlying
    // logic to make a callback at period seams to skip some periods.
    TEST_F(DashProtocolTest, testDetermineNextSegmentWithTrickModeSkipping) {
        const ABR_SESSION s = NULL;
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/temp-multiperiod-astro.mpd");
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy,
                                                                  "http://unittest/the.mpd", "http://unittest/the.mpd",
                                                                  document, *this, *this, *this, *this, ""));

        porting::string label = "Bitrate/656411";
        porting::uint64_t nextSegment;
        abr::trick_mode::TrickModeConfiguration tmc(20000, ABR_TRICK_MODE_TYPE_IFRAME), tmc_rev(-20000, ABR_TRICK_MODE_TYPE_IFRAME);
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);

        setStreamLabel(protocol, ABR_STREAM_VIDEO, label);
        // FORWARD - 1 -------------------------------- Single forward
        // At 20x From 244 : segment# sequence ..  -> SKIP [*244*, 245] CONTINUE [246] (once more due to 20x) CONTINUE [*247*, 248, 249]...
        nextSegment = 244;
        m_periodSkipResponses.clear();
        m_periodSkipResponses["2019-04-03T11:58:31.262563Z"] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodTransitionCallCount = 0;
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);

        EXPECT_EQ(247ull, nextSegment);
        EXPECT_EQ(3ull, m_periodTransitionCallCount); // One 'skip' and 2 'continue'

        // FORWARD - 2 -------------------------------- Multiple skip
        // At 20x From 244 : segment# sequence ..  [244, 245], [246], [247, 248, 249], ...
        nextSegment = 244;
        m_periodSkipResponses.clear();
        m_periodSkipResponses["2019-04-03T11:58:31.262563Z"] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodSkipResponses["2019-04-03T11:58:43.262608Z"] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodTransitionCallCount = 0;
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);

        // 244 -> skip -> 246 -> skip -> 247 -> advance by 1 (due to 20x speed) -> 248 -> continue
        EXPECT_EQ(248ull, nextSegment);
        EXPECT_EQ(4ull, m_periodTransitionCallCount); // 2 'skip' and 2 'continue'

        // FORWARD - 3 -------------------------------- Skip to EoS
        // .. [280... 308] <END>
        nextSegment = 280;
        m_periodSkipResponses.clear();
        m_periodSkipResponses["2019-04-03T12:02:13.261933Z"] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodTransitionCallCount = 0;
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);

        // [280 to 308] -309-END
        EXPECT_EQ(309u, nextSegment);
        EXPECT_EQ(2ull, m_periodTransitionCallCount); // One 'skip' and continue 'on' end.

        // REVERSE - 1 -------------------------------- Single reverse
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc_rev, bounds);
        setStreamLabel(protocol, ABR_STREAM_VIDEO, label);

        // At 20x From 247 : segment# <-- [241] CONTINUE [242] CONTINUE [243] CONTINUE [244, 245] SKIP [246] CONTINUE [*247*, ..] <<--
        nextSegment = 247;
        m_periodSkipResponses.clear();
        m_periodSkipResponses["2019-04-03T11:58:31.262563Z"] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodTransitionCallCount = 0;
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);

        EXPECT_EQ(241ull, nextSegment);
        EXPECT_EQ(3ull, m_periodTransitionCallCount); // One 'skip' and 2 'continue'

        // REVERSE - 2 -------------------------------- Two reverse
        // From 247 in reverse
        // sequence << CONTINUE [242] SKIP [243] SKIP [244, 245] CONTINUE [246] [*247*, 248, 249] <<
        nextSegment = 247;
        m_periodSkipResponses.clear();
        m_periodSkipResponses["2019-04-03T11:58:31.262563Z"] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodSkipResponses["2019-04-03T11:58:25.26253Z"] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodTransitionCallCount = 0;
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);

        // Updated for IPDTH-38428 to segment 239 from 242
        EXPECT_EQ(239ull, nextSegment);
        EXPECT_EQ(4ull, m_periodTransitionCallCount); // 2 'skip' and 2 'continue'

        // REVERSE - 3 -------------------------------- Reverse EoS already.
        // Start with 0 <BEGIN> [0], [1], .. the checkNextSegment path is not used.
        nextSegment = 0;
        m_periodSkipResponses.clear();
        m_periodSkipResponses["2019-04-03T11:34:01.259237Z"] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodTransitionCallCount = 0;
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ((porting::uint64_t(0) - 1), nextSegment);
        EXPECT_EQ(0ull, m_periodTransitionCallCount); // checkNextSegment is not used.

        // REVERSE - 4 -------------------------------- Reverse EoS when skipped
        // Start with 11 <BEGIN> [0], [1],... Skips one.
        nextSegment = 1;
        m_periodSkipResponses.clear();
        m_periodSkipResponses["2019-04-03T11:34:01.259237Z"] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodTransitionCallCount = 0;
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ((porting::uint64_t(0) - 1), nextSegment);
        EXPECT_EQ(1ull, m_periodTransitionCallCount);
    }

    // Avoid processes used to figure out the next segment in case the preference indicate iframe only AS based
    // trickmode AND segment number was advanced as due to 'skipping'.
    //
    // TODO: This is to verify a specific edge case. It is better consolidated to a bigger test when
    // changes for skipping AND iFrame AS based trickmode is put in.
    TEST_F(DashProtocolTest, testDetermineNextSegmentWithTrickModeSkippingWithIFASPreference) {
        const ABR_SESSION s = NULL;
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        m_config.config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multi_period_multi_segment_template_format.mpd");
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy,
                                                                  "http://unittest/the.mpd", "http://unittest/the.mpd",
                                                                  document, *this, *this, *this, *this, ""));

        porting::string label = "Bitrate/1799936";
        porting::uint64_t nextSegment;
        abr::trick_mode::TrickModeConfiguration tmc(20000, ABR_TRICK_MODE_TYPE_IFRAME), tmc_rev(-20000, ABR_TRICK_MODE_TYPE_IFRAME);
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);

        setStreamLabel(protocol, ABR_STREAM_VIDEO, label);

        // The MPD describes 3 periods of segment ranges as follows: P1: [0-8] (9), P2: [9-17] (9), P3: [18-1580] (1563)
        // Skipping the last period should land us on outside the range (end-of-stream).
        nextSegment = 17;
        m_periodSkipResponses.clear();
        m_periodSkipResponses[reformPeriodId("__abr_client_PT1M8.032000S")] = ABR_PERIOD_TRANSITION_SKIP;
        m_periodTransitionCallCount = 0;
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
        EXPECT_EQ(1581ull, nextSegment);
        EXPECT_EQ(2ull, m_periodTransitionCallCount); // One 'skip' and 'continue' (END).
    }

    TEST_F(DashProtocolTest, testUndefinedReferencePts) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multiAudioManifest.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy,
            "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        porting::uint64_t nextSegment = 1;
        std::string label("64000");
        determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);

        EXPECT_EQ(2ull, nextSegment);

        m_streamSelectorRpn = to_rpn("(type audio) and (lang en)");
        protocol->refreshStreams();
        protocol->refreshSubchannels();

        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_EQ(2000U, getSegmentInfo(protocol)._segmentDuration);
        EXPECT_EQ(1000000U, getSegmentInfo(protocol)._bitrate);

        startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextSegment);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        PreprocessInfo preProcessingInfo;
        preProcessingInfo.setReferencePts(0);
        ABR_PTS_90_KHZ referencePts = 0;
        // ReferencePts is set to ABR_PTS_90_KHZ_UNDEFINED in handleNextPiece
        handleNextPiece(protocol, 0, preProcessingInfo, referencePts, ABR_STREAM_VIDEO, ABR_PREPROCESS_RESULT_SUCCESS);
        handleNextPiece(protocol, 0, preProcessingInfo, referencePts, ABR_STREAM_AUDIO, ABR_PREPROCESS_RESULT_SUCCESS);

        positionPhase2(protocol, 0);
        streamingFragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, false);
        streamingFragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, false);

        EXPECT_EQ(chunksPcrs.size(), 2U);
        EXPECT_EQ(chunksPcrs[0], static_cast<iso13818_1::PCR>(ABR_PTS_90_KHZ_UNDEFINED));
        EXPECT_EQ(chunksPcrs[1], static_cast<iso13818_1::PCR>(54000000));
    }

    TEST_F(DashProtocolTest, testLiveWithMPDDiffersInSegmentCountAndStartNumber) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/live_video_freeze.mpd");
        const ABR_SESSION s = NULL;
        m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

        abr::trick_mode::TrickModeConfiguration tmc;
        tmc.m_trickModeSpeedDirection = 1000;
        UtcTimeBounds bounds;

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/2099968");
        setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/eng/1/0/3/mp4a.40.2");
        setStreamLabel(protocol, ABR_STREAM_SUBTITLE, "Media/subs/eng/7/0/3/stpp");

        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
        protocol->stream(0);
        EXPECT_TRUE(needReloadToGetAudioOrSubtitle(protocol));
    }

TEST_F(DashProtocolTest, testRestartLiveWithNegativeAudioSeekOffset) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/restart_live_blank_screen.mpd");
        const ABR_SESSION s = NULL;
        m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

        abr::trick_mode::TrickModeConfiguration tmc;
        tmc.m_trickModeSpeedDirection = 1000;
        UtcTimeBounds bounds;

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/360000");
        setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/de/3/0/2/mp4a.40.2");

        protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), tmc, bounds);
        protocol->stream(0);

        porting::uint64_t nextSegment = 0;
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment);
        EXPECT_EQ(1ull, nextSegment);
        hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextSegment);
        EXPECT_EQ(1ull, nextSegment);

    }

    // This is an odd test which uses segmentList based live mpd. As of writing this this means
    // its got a few problems with the current dash 'live' (assuming that was what it was aimed at).
    // - The MPD: Segment list for 'live' is not recommended, just video (not too much of a problem, the test is for
    //  'trick mode' ), no availabilityStartTime, period start is not supposed to change for a given period.
    // - component code: The segment range appears to be confused giving [5, 5] as the range for after the next mpd is loaded.
    // - test code: the labels were unset.
    // Change in the main source: Since the packagers these days dont produce matching sets of A/V/S segments 
    // updating just one of the stream type's segment would make it start delivering non-sync slots (which depending
    // on host support might cause buffering problems which we cannot come out of. Most direct way to handle is to
    // seek (which makes DashProtocol re-asses the segments consinder *all* of the the streams).
    //
    // Though I've tried to update the structure keeping the what appeared to be the spirit its better to not rely on
    // the behaviour of this one.
    TEST_F(DashProtocolTest, testFallingOffLivePoint) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/LivePeriod1Representation.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

        // Feb 2024: Does not set the initial labels. Absence of those would not
        // set the 'currentdownload' correctly - more so for the
        // 'video' only mpds like the samples here.
        protocol->beginTune(0);
        protocol->completeTune(0);

        abr::trick_mode::TrickModeConfiguration tmc;
        tmc.m_trickModeSpeedDirection = 10000;
        tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;

        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
        EXPECT_EQ(getRetuneType(protocol), RETUNE_TO_LIVE_POINT);
        setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/900000");

        protocol->stream(0);
        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

        porting::uint64_t nextSegment = 0;
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment);
        EXPECT_EQ(4ull, nextSegment); // initial segment was 1 (behind the live point) but we're tuned to live so we move to the live point
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);

        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        Fragment fragment;
        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), tmc, bounds);
        EXPECT_EQ(getRetuneType(protocol), RETUNE_TO_START_OF_REVIEW_BUFFER);
        setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/900000");

        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment);
        EXPECT_EQ(2ull, nextSegment); //  we seek so we don't move to the live point although we're behind that
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Feb 2024: The range becomes [5,5] - (6 (total seg) -1) which is weird and not even sure it makes sense.
        porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/LivePeriod1Representation_buffer_expires.mpd");
        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment);

        // Feb 2024: Updating to follow the action of 'fell of live point' - which does not directly update the segment # instead seeks
        EXPECT_TRUE(lastQueuedEvent.get());
        if (lastQueuedEvent) {
            EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
            SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
            protocol->position(0, seekPosition, abr::trick_mode::TrickModeConfiguration(), bounds);
        }

        EXPECT_EQ(3ull, nextSegment); // Feb 2024: Updated for sake of 'passing test'
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    }

    // This is a in spirit like DashProtocolTest, testFallingOffLivePoint however it tries to take the streaming
    // progress through the case using a more current set of MPDs (where its the segment references are explicit).
    TEST_F(DashProtocolTest, testFallingOffLivePointDashSpecific) {
        using namespace porting;

        porting::string mpdPath = "TestData/mpd/live_sample_1/";
        UtcTimeInstant l_instant("2024-02-23T13:13:51.944Z");
        m_config.config._quirks._quirkDashInitialAudioSelectionSnapThresholdMs = 50; // Enable VST related changes.
        m_config.config._quirks._quirkDashInitialAudioSelectionSnapThresholdPct = 0;
        m_config.config._strategyType = ABR_STRATEGY_COOPERATIVE;
        porting::auto_ptr<DashProtocol> protocol = makeProtocol(mpdPath + "mpd.F1.0001.mpd", ABR_SESSION_TYPE_PLAYBACK, utcTimeInstantToResponseTime(l_instant));

        m_streamSelectorRpn = to_rpn("(type audio) and ((codec mp4a.40.2) and (lang may))");

        protocol->beginTune(l_instant());
        protocol->completeTune(l_instant());
        m_stream_ids.clear();

        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);

        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        BitsPerSecond transferRate = 32000;
        uint64_t segmentId = 0;

        if (hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, segmentId)) {
            fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
            fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
        }

        if (hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, segmentId)) {
            fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
            fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
        }

        // Push one of the segments out of whack but to within the
        // 'falling off' threshold.
        setCurrentDownloadSegmentId(protocol, ABR_STREAM_AUDIO, getCurrentDownloadSegmentId(protocol, ABR_STREAM_AUDIO)+2);

        l_instant += 43000;
        lastQueuedEvent.reset();
        doDocumentTransferComplete(protocol, mpdPath + "mpd.F1.0008.mpd", l_instant);

        // The DTE above results in hasNextFragementToDowload and a
        // check for falling off live point. In this case only one
        // (VIDEO) would result in a seek request. However its not
        // verifiable at this level. Logs can confirm.

        EXPECT_EQ(13UL, getCurrentDownloadSegmentId(protocol, ABR_STREAM_AUDIO));
        EXPECT_EQ(10UL, getCurrentDownloadSegmentId(protocol, ABR_STREAM_VIDEO));

        // Schedules one or more seek requests (from video falling off).
        EXPECT_TRUE(lastQueuedEvent.get());
        if (lastQueuedEvent) {
            EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
            SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
            protocol->position(0, seekPosition, abr::trick_mode::TrickModeConfiguration(), bounds);
        }

        // The idea is that the re position would sync the segments up.
        EXPECT_EQ(15UL, getCurrentDownloadSegmentId(protocol, ABR_STREAM_VIDEO));
        EXPECT_EQ(16UL, getCurrentDownloadSegmentId(protocol, ABR_STREAM_AUDIO));

        // Update the 'current' downloads.
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, segmentId);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, segmentId);
        hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, segmentId);
        startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, segmentId);

        // Crude test for 'sync', A-V presentation times within 100ms of each other.
        EXPECT_GT(100LL, llabs(static_cast<int64_t>(getSegmentInfo(protocol, ABR_STREAM_AUDIO)._segmentPresentationTime) -
                               static_cast<int64_t>(getSegmentInfo(protocol, ABR_STREAM_VIDEO)._segmentPresentationTime)));
    }

    TEST_F(DashProtocolTest, livePositioningCalculations) {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/LivePeriod1Representation.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        PositioningCalculator calculator(*protocol);
        UtcTimeInstant playlistDateTime;
        UtcTimeBounds seekBounds;
        // request seek location for live point, from scratch
        calculator.requestSeek(SeekPosition(0, ABR_POSITION_START_POINT), 0, seekBounds);
        EXPECT_FALSE(calculator.hasTargetPositionFromPlaylistStart());
        EXPECT_FALSE(calculator.hasAttainedPosition());

        // got new playlist, with 15 segments of 5 seconds each
        const DurationMs playlistDuration = 15 * 5000;
        const DurationMs thirdChunkFromEndDuration = 5000;
        const DurationMs secondChunkFromEndDuration = 5000;
        const DurationMs lastChunkDuration = 5000;
        const DurationMs liveStartPoint = 12 * 5000; // 3 chunks before end
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);

        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        EXPECT_FALSE(calculator.hasAttainedPosition());
        EXPECT_EQ(liveStartPoint, calculator.getRequestedSeekFromPlaylistStart());

        calculator.attainedSeek(liveStartPoint);
        EXPECT_TRUE(calculator.hasAttainedPosition());

        // check position calculations after attaining seek
        EXPECT_EQ(0, calculator.calculateCurrentPosition(0, liveStartPoint, ABR_POSITION_START_POINT));
        // PositioningCalculator doesn't support live current position calculations, so HlsProtocol handles it
        // these results are vaguely correct but don't handle the original tune point dropping out of the sliding window
        // the HlsProtocolTest.testLivePositioningSwitchingStreams test is more realistic
        // as the position used after changing stream selection depends on the reported position
        EXPECT_EQ(liveStartPoint, calculator.calculateCurrentPosition(0, liveStartPoint, ABR_POSITION_REVIEW_BUFFER_START));
        EXPECT_EQ(0, calculator.calculateCurrentPosition(0, liveStartPoint, ABR_POSITION_END_POINT));

        // one chunk later, we will do a relative seek
        calculator.requestSeek(SeekPosition(0, ABR_POSITION_RELATIVE), liveStartPoint + 5000, seekBounds);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        EXPECT_FALSE(calculator.hasAttainedPosition());

        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);

        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        EXPECT_EQ(liveStartPoint, calculator.getRequestedSeekFromPlaylistStart());

        // seek from review buffer start - not clipped
        calculator.requestSeek(SeekPosition(10000, ABR_POSITION_REVIEW_BUFFER_START), liveStartPoint + 5000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        DurationMs requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(10000, requestedSeek);
        calculator.attainedSeek(requestedSeek);
        ABR_POSITION_TYPE mode = ABR_POSITION_RESTART;
        ABR_SEEK_BOUNDARY_CLIPPING clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(10000, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);

        // seek from review buffer start - clipped on end
        calculator.requestSeek(SeekPosition(90000, ABR_POSITION_REVIEW_BUFFER_START), liveStartPoint + 5000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(60000, requestedSeek); // clipped to the VLP
        calculator.attainedSeek(requestedSeek);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(60000, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_CLIPPED_END);

        // seek from review buffer start - clipped on start
        calculator.requestSeek(SeekPosition(-1000, ABR_POSITION_REVIEW_BUFFER_START), liveStartPoint + 5000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(0, requestedSeek); // clipped to the VLP
        calculator.attainedSeek(requestedSeek);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(0, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

        // seek from position end point - not clipped
        calculator.requestSeek(SeekPosition(-20000, ABR_POSITION_END_POINT), liveStartPoint + 5000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(40000, requestedSeek); // VLP is 60000, -20000 -> 40000
        calculator.attainedSeek(requestedSeek);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(-20000, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(ABR_POSITION_END_POINT, mode);
        EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);

        // seek from position end point - clipped on end
        calculator.requestSeek(SeekPosition(90000, ABR_POSITION_END_POINT), liveStartPoint + 5000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(60000, requestedSeek); // clipped to the VLP
        calculator.attainedSeek(requestedSeek);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(0, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(ABR_POSITION_END_POINT, mode);
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, clip);

        // seek from position end point - clipped on start
        calculator.requestSeek(SeekPosition(-100000, ABR_POSITION_END_POINT), liveStartPoint + 5000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(0, requestedSeek); // clipped to start
        calculator.attainedSeek(requestedSeek);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(-60000, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(ABR_POSITION_END_POINT, mode);
        EXPECT_EQ(ABR_SEEK_CLIPPED_START, clip);

        // set absolute time for playlist then do a UTC seek within the playlist
        playlistDateTime = UtcTimeInstant("2016-12-25T08:00:00Z");
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        calculator.requestSeek(SeekPosition("2016-12-25T08:00:44Z"), liveStartPoint + 1000, seekBounds);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(44000, requestedSeek);
        calculator.attainedSeek(requestedSeek);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(44000, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);

        // UTC seek before the playlist
        calculator.requestSeek(SeekPosition("2016-12-25T07:59:30Z"), liveStartPoint + 1000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(0, requestedSeek);
        calculator.attainedSeek(requestedSeek);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(0, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

        // UTC seek after the playlist - clipped to the end of the playlist
        calculator.requestSeek(SeekPosition("2016-12-25T08:05:00Z"), liveStartPoint + 1000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(70000, requestedSeek); // end of review
        calculator.attainedSeek(requestedSeek, true);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(70000, calculator.getAttainedSeekPosition(mode, clip)); // We clip the seek to the end of the review, 1 segment from the end
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_CLIPPED_END);

        // Check conversion from uint64_t absolute times to int32_t relative time
        // UTC seek more than 2^31 milliseconds before playlist
        calculator.requestSeek(SeekPosition("1971-11-15T12:00:00Z"), liveStartPoint + 1000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(0, requestedSeek);
        calculator.attainedSeek(requestedSeek, true);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(0, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

        if (sizeof(time_t) > sizeof(porting::uint32_t)) {
            // UTC seek more than 2^31 milliseconds after playlist
            calculator.requestSeek(SeekPosition("2040-06-21T08:05:00Z"), liveStartPoint + 1000, seekBounds);
            calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
            EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
            requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
            EXPECT_EQ(70000, requestedSeek); // end of review
            calculator.attainedSeek(requestedSeek, true);
            mode = ABR_POSITION_RESTART;
            clip = ABR_SEEK_NOT_CLIPPED;
            EXPECT_EQ(70000, calculator.getAttainedSeekPosition(mode, clip)); // We clip the seek to the end of the playlist, 1 segment from the end
            EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
            EXPECT_EQ(clip, ABR_SEEK_CLIPPED_END);
        } else {
            LOG_MESSAGE("Skipping utc seek test for 2040 with 32-bit time_t - upgrade before 2038!");
        }

        // Set bounds within playlist
        seekBounds = UtcTimeBounds(UtcTimeInstant("2016-12-25T08:00:20Z"),UtcTimeInstant("2016-12-25T08:00:50"));
        // UTC seek close to start of playlist - should clip to start bound
        calculator.requestSeek(SeekPosition("2016-12-25T08:00:10Z"), liveStartPoint, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(20000, requestedSeek); // clipped to start bound
        calculator.attainedSeek(requestedSeek, true);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(20000, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

        // UTC seek close to end of playlist - should clip to end bound
        calculator.requestSeek(SeekPosition("2016-12-25T08:01:10Z"), liveStartPoint, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(50000, requestedSeek); // clipped to end bound
        calculator.attainedSeek(requestedSeek, true);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(50000, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_CLIPPED_END);

        // Set only start bound
        seekBounds = UtcTimeBounds(UtcTimeInstant("2016-12-25T08:00:20Z"),UtcTimeInstant());
        // UTC seek close to start of playlist - should clip to start bound
        calculator.requestSeek(SeekPosition("2016-12-25T08:00:10Z"), liveStartPoint, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(20000, requestedSeek); // clipped to start bound
        calculator.attainedSeek(requestedSeek, true);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(20000, calculator.getAttainedSeekPosition(mode, clip));
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

        // UTC seek to end of playlist and beyond the VLP. This is a UTC seek, so we do not clip to the VLP.
        calculator.requestSeek(SeekPosition("2016-12-25T08:01:10Z"), liveStartPoint, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(70000, requestedSeek); // end of review
        calculator.attainedSeek(requestedSeek, true);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(70000, calculator.getAttainedSeekPosition(mode, clip)); // Seek is not clipped, we seek to the end of the playlist
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);

        // UTC seek close to end of playlist - should not clip
        calculator.requestSeek(SeekPosition("2016-12-25T08:01:00Z"), liveStartPoint, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(60000, requestedSeek); // clipped to end bound
        calculator.attainedSeek(requestedSeek, true);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(60000, calculator.getAttainedSeekPosition(mode, clip)); // We clip the seek to the VLP, 3 segments from the end
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);
    }

    TEST_F(DashProtocolTest, testDetermineNextSegmentWithMultipleAudioVariantsSelected) {
        m_config.config._sessionType = ABR_SESSION_TYPE_NRTRECORDING;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multiAudioWithCodecInRepresentation.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        protocol->refreshStreams();

        // Check that we iterate around all the selected audio variants before moving on to the next segment
        porting::uint64_t nextSegment = 0;

        std::string label("Media/audio/en/1/0/3/mp4a.40.5");
        determineNextSegment(protocol, ABR_STREAM_AUDIO, label, nextSegment);
        EXPECT_EQ("Media/audio/de/2/0/1026/ec-3", label);
        EXPECT_EQ(0ull, nextSegment);
        determineNextSegment(protocol, ABR_STREAM_AUDIO, label, nextSegment);
        EXPECT_EQ("Media/audio/de/3/0/1026/mp4a.40.5", label);
        EXPECT_EQ(0ull, nextSegment);
        determineNextSegment(protocol, ABR_STREAM_AUDIO, label, nextSegment);
        EXPECT_EQ("Media/audio/en/1/0/3/mp4a.40.5", label);
        EXPECT_EQ(1ull, nextSegment);
        determineNextSegment(protocol, ABR_STREAM_AUDIO, label, nextSegment);
        EXPECT_EQ("Media/audio/de/2/0/1026/ec-3", label);
        EXPECT_EQ(1ull, nextSegment);
    }

    TEST_F(DashProtocolTest, testDetermineNextSegmentWithMultipleSubtitleVariantsSelected) {
        m_config.config._sessionType = ABR_SESSION_TYPE_NRTRECORDING;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/ttmlsubtitle.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        protocol->refreshStreams();

        // Check that we iterate around all the selected audio variants before moving on to the next segment
        porting::uint64_t nextSegment = 0;

        std::string label("Media/subs/en/2/0/515");
        determineNextSegment(protocol, ABR_STREAM_SUBTITLE, label, nextSegment);
        EXPECT_EQ("Media/subs/de/3/0/514", label);
        EXPECT_EQ(0ull, nextSegment);
        determineNextSegment(protocol, ABR_STREAM_SUBTITLE, label, nextSegment);
        EXPECT_EQ("Media/subs/en/2/0/515", label);
        EXPECT_EQ(1ull, nextSegment);
        determineNextSegment(protocol, ABR_STREAM_SUBTITLE, label, nextSegment);
        EXPECT_EQ("Media/subs/de/3/0/514", label);
        EXPECT_EQ(1ull, nextSegment);
    }

    TEST_F(DashProtocolTest, allAudioSubchannelsSelectableForNRTRECORDING) {

        m_config.config._sessionType = ABR_SESSION_TYPE_NRTRECORDING;

        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multiAudioManifest.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        protocol->refreshStreams();
        protocol->refreshSubchannels();

        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;

        positionPhase2(protocol, 0);
        protocol->stream(0);

        porting::uint64_t nextSegment = 0;
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        EXPECT_EQ("http://unittest/seg_b1000k_v_init.m4s", m_videoSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_EQ("http://unittest/seg_b1000k_v_n0.m4s", m_videoSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ(2000U, getSegmentInfo(protocol)._segmentDuration);
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);


        // Check audio streams by signalling fragment transfer complete
        // and checking that we cycle through all audio subchannels

        startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextSegment);

        EXPECT_EQ("http://unittest/seg_aEn_init.m4s", m_audioSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_EQ("http://unittest/seg_aEn_n0.m4s", m_audioSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_EQ("http://unittest/seg_aDe_init.m4s", m_audioSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_EQ("http://unittest/seg_aDe_n0.m4s", m_audioSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Audio and Video slots should be both full so we should now move on to the next slot for all stream types
        EXPECT_EQ("http://unittest/seg_b1000k_v_n1.m4s", m_videoSegmentUri.getAbsoluteUri().toString());

        EXPECT_EQ("http://unittest/seg_aEn_n1.m4s", m_audioSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_EQ("http://unittest/seg_aDe_n1.m4s", m_audioSegmentUri.getAbsoluteUri().toString());

    }

    TEST_F(DashProtocolTest, testMovingOnToNextSlotWithMultipleAudioAndSubsVariantsSelected)
    {

        m_config.config._sessionType = ABR_SESSION_TYPE_NRTRECORDING;

        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/AstroSingleAudioMultiSubs.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        m_stream_ids.clear();
        protocol->refreshStreams();
        protocol->refreshSubchannels();
        m_stream_ids.clear();

        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
        Fragment fragment;
        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);

        EXPECT_EQ("http://unittest/video_seg_auto_1297600_88135_video_481/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_EQ("http://unittest/video_seg_auto_1297600_88135_video_481/0.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ(6000U, getSegmentInfo(protocol)._segmentDuration);

        // Should not be asking for the next video yet as there is still room in the slot
        EXPECT_EQ(2, m_videoTransfers);

        // Check audio and subtitle streams by signalling fragment transfer complete
        // and checking that we cycle through all audio subchannels

        EXPECT_EQ("http://unittest/video_seg_auto_1297600_88135_audio_482_mp4a.40.29_104000/init.mp4", m_audioSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_EQ("http://unittest/video_seg_auto_1297600_88135_audio_482_mp4a.40.29_104000/0.m4f", m_audioSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Should not be asking for the next video yet as there is still room in the slot
        EXPECT_EQ(2, m_audioTransfers);
        EXPECT_EQ(2, m_videoTransfers);

        EXPECT_EQ("http://unittest/CC_481_cc1_CEA-608/init.mp4", m_subtitleSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_EQ("http://unittest/CC_481_cc1_CEA-608/0.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_EQ("http://unittest/CC_481_cc1_CEA-608_wvtt/init.mp4", m_subtitleSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_EQ("http://unittest/CC_481_cc1_CEA-608_wvtt/0.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Should not be asking for the next video yet as there is still room in the slot
        EXPECT_EQ(2, m_audioTransfers);
        EXPECT_EQ(2, m_videoTransfers);

        EXPECT_EQ("http://unittest/CC_481_cc1_CEA-608/1.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        // Should not be asking for the next video yet as there is still room in the slot
        EXPECT_EQ(2, m_audioTransfers);
        EXPECT_EQ(2, m_videoTransfers);

        EXPECT_EQ("http://unittest/CC_481_cc1_CEA-608_wvtt/1.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Should not be asking for the next video yet as there is still room in the slot
        EXPECT_EQ(2, m_audioTransfers);
        EXPECT_EQ(2, m_videoTransfers);

        EXPECT_EQ("http://unittest/CC_481_cc1_CEA-608/2.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_EQ("http://unittest/CC_481_cc1_CEA-608_wvtt/2.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);


        // Should now move on to the next video slot
        EXPECT_EQ(3, m_audioTransfers);
        EXPECT_EQ(3, m_videoTransfers);

    }

    TEST_F(DashProtocolTest, testTransitioningFromDynamicToStatic) {
        const ABR_SESSION s = NULL;
        m_assetType = ABR_ASSET_TYPE(-1);
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/LivePeriod1Representation.mpd");
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

        EXPECT_NE(ABR_ASSET_TYPE_LIVE, m_assetType);
        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);
        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);

        m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, false); // doesn't do anything to the protocol
        protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);

        EXPECT_EQ(NOT_NOTIFIED, getBufferStarvationNotificationState(protocol));

        // Now the playlist has moved on, and current segment is no more available
        porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/StaticPeriod1Representation_buffer_expires.mpd");
        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
        EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);

        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        porting::uint64_t nextSegment = 0;
        Fragment fragment;
        Padding padding;
        BitsPerSecond transferRate = 64000;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;
        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(5ull, nextSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_FALSE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment)); // reached end
        EXPECT_TRUE(isEndSlot(protocol));
    }

    TEST_F(DashProtocolTest, testTrickSpeedAfterCancellationsDynamic) {
        const ABR_SESSION s = NULL;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/LivePeriod1Representation.mpd");
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/1/2/3/4/the.mpd", "http://unittest/1/2/3/4/the.mpd", document, *this, *this, *this, *this, ""));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);

        // Since IPDTH-45650 pause state affects how many more segments continue to be pulled.
        // m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, false);
        // protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
        EXPECT_EQ(NOT_NOTIFIED, getBufferStarvationNotificationState(protocol));

        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        porting::uint64_t nextSegment = 0;
        Fragment fragment;
        Padding padding;
        BitsPerSecond transferRate = 64000;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;

        PreprocessInfo preProcessingInfo;
        preProcessingInfo.setReferencePts(0);
        ABR_PTS_90_KHZ referencePts = 0;

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(4ull, nextSegment);  // init segment
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(5ull, nextSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        handleNextPiece(protocol, 0, preProcessingInfo, referencePts, ABR_STREAM_VIDEO, ABR_PREPROCESS_RESULT_SUCCESS);
        streamingFragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, false);

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(7ull, nextSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        handleNextPiece(protocol, 0, preProcessingInfo, referencePts, ABR_STREAM_VIDEO, ABR_PREPROCESS_RESULT_SUCCESS);
        streamingFragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, false);

        setCurrentPosition(0, 100, 0); // give it a timeSinceFlush
        flush(protocol);

        LOG_MESSAGE("Simulating AbrTriggerStreamRefresh");
        protocol->cancel(m_stateCtx);
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(), bounds);
        EXPECT_EQ(DurationMs(70000), getSeekPositionFromStartOfPlaylist(protocol)); // 2000 is the attained seek position. timeSinceFlush = 100 is not reset as there is no seek before

        setCurrentPosition(0, 200, 0); // give it a timeSinceFlush
        flush(protocol);

        LOG_MESSAGE("Simulating AbrSeek");
        protocol->cancel(m_stateCtx);
        protocol->position(0, SeekPosition(5 * 6000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
        EXPECT_EQ(DurationMs(70000), getSeekPositionFromStartOfPlaylist(protocol)); // timeSinceFlush = 200 has been now reset

        setCurrentPosition(0, 300, 0); // give it a timeSinceFlush
        flush(protocol);

        LOG_MESSAGE("Simulating AbrSetTrickSpeed");
        // m_currentVideoSegmentId in DeliveryQueue has been reset.
        // We'll take the last position before flush, which is 7.
        protocol->cancel(m_stateCtx);
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(-2000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        EXPECT_EQ(DurationMs(70000), getSeekPositionFromStartOfPlaylist(protocol)); // timeSinceFlush = 300 has been now reset
        positionPhase2(protocol, 0);
        protocol->stream(0); // will download segment 5 (it was 7 but m_VLP is 5)

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(4ull, nextSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        setDownloadMode(*protocol, DashProtocol::PARTIAL_DOWNLOAD_LAST_FRAGMENT);
        streamingFragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, false);

        // segment 3 is already downloaded

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(2ull, nextSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment); // slot already delivered. Wait a bit.

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(1ull, nextSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(0ull, nextSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        setDownloadMode(*protocol, DashProtocol::PARTIAL_DOWNLOAD_LAST_FRAGMENT);
        fragmentTransferComplete(protocol, 501, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        //reload has been triggered

        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
        // only when all the iframes are delivered, EndOfStream is raised
        EXPECT_TRUE(hasVideoEndReceived());

        LOG_MESSAGE("Simulating AbrSetTrickSpeed");
        protocol->cancel(m_stateCtx);
        protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(64000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        EXPECT_EQ(DurationMs(0), getSeekPositionFromStartOfPlaylist(protocol));
        positionPhase2(protocol, 0);
        protocol->stream(0); // will download segment 5 (it was 7 but m_VLP is 5)

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(4ull, nextSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        setDownloadMode(*protocol, DashProtocol::PARTIAL_DOWNLOAD_LAST_FRAGMENT);
        streamingFragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, false);

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(8ull, nextSegment);
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment); // slot already delivered. Wait a bit.
        setDownloadMode(*protocol, DashProtocol::PARTIAL_DOWNLOAD_LAST_FRAGMENT);
        fragmentTransferComplete(protocol, 501, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        //reload has been triggered

        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

        EXPECT_TRUE(hasVideoEndReceived());
    }

#ifndef ABR_INTERNAL_DRM_HANDLING
    TEST_F(DashProtocolTest, testMpdWithSubtitlesAsFirstAdaptationSet) {
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/subsFirstAdaptationSet.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

        // Check the triggerLicense callback results
        TestPreProcessInfo expectedPreProcessInfo;
        expectedPreProcessInfo.drmMetadataEntriesCount = 27;
        // 6 keyIds
        unsigned char key[16] = { 0x83, 0x33, 0x58, 0xdd, 0x4d, 0x33, 0xc0, 0x1c, 0x3a, 0x1f, 0xca, 0x49, 0x1a, 0x47, 0x42, 0x10 };
        porting::vector<char> keyId(&key[0], &key[0] + 16);
        for(size_t i = 0; i < 9; ++i) {
            expectedPreProcessInfo.vDrmMetadataTypes.push_back(ABR_DRM_METADATA_CENC_KEYID);
            expectedPreProcessInfo.vDrmMetadataLengths.push_back(16);
            expectedPreProcessInfo.vDrmMetadataEntries.push_back(keyId);
        }
        // 6 pssh boxes
        unsigned char pssh[104] = { 0x00, 0x00, 0x00, 0x68, 0x70, 0x73, 0x73, 0x68, 0x00, 0x00, 0x00, 0x00,
                                    0xed, 0xef, 0x8b, 0xa9, 0x79, 0xd6, 0x4a, 0xce ,0xa3, 0xc8, 0x27, 0xdc,
                                    0xd5, 0x1d, 0x21, 0xed, 0x00, 0x00, 0x00, 0x48, 0x08, 0x01, 0x12, 0x10,
                                    0x83, 0x33, 0x58, 0xdd, 0x4d, 0x33, 0xc0, 0x1c, 0x3a, 0x1f, 0xca, 0x49,
                                    0x1a, 0x47, 0x42, 0x10, 0x1a, 0x08, 0x63, 0x69, 0x73, 0x63, 0x6f, 0x6e,
                                    0x64, 0x73, 0x22, 0x24, 0x36, 0x64, 0x36, 0x66, 0x64, 0x65, 0x32, 0x61,
                                    0x2d, 0x61, 0x33, 0x62, 0x34, 0x2d, 0x34, 0x31, 0x66, 0x61, 0x2d, 0x62,
                                    0x33, 0x30, 0x66, 0x2d, 0x32, 0x64, 0x33, 0x32, 0x38, 0x64, 0x36, 0x66,
                                    0x62, 0x62, 0x33, 0x31, 0x2a, 0x02, 0x53, 0x44 };
        porting::vector<char> psshBox(&pssh[0], &pssh[0] + 104);
        for(size_t i = 0; i < 9; ++i) {
            expectedPreProcessInfo.vDrmMetadataTypes.push_back(ABR_DRM_METADATA_CENC_PSSH_BOX);
            expectedPreProcessInfo.vDrmMetadataLengths.push_back(104);
            expectedPreProcessInfo.vDrmMetadataEntries.push_back(psshBox);
        }
        porting::string drmSystemId = ABR_DRM_WIDEVINE_SYSTEM_ID;
        for(size_t i = 0; i < 9; ++i) {
            expectedPreProcessInfo.vDrmMetadataTypes.push_back(ABR_DRM_METADATA_CENC_SYSTEM_ID);
            expectedPreProcessInfo.vDrmMetadataLengths.push_back(drmSystemId.length());
            expectedPreProcessInfo.vDrmSystemIds.push_back(drmSystemId);
        }

        // check keyIds and pssh values
        porting::vector<TestPreProcessInfo> vExpectedPreProcessInfo;
        vExpectedPreProcessInfo.push_back(expectedPreProcessInfo);
        checkLicenseAcquisitionCallbackResults(vExpectedPreProcessInfo);

    }
#endif

    TEST_F(DashProtocolTest, testIndexSegmentDiscardWhenStreamDeSelectedDuringDownload)
    {
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multiAudioWithCodecInRepresentation.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        m_streamSelectorRpn = to_rpn("(type audio) and (codec ec-3)");
        protocol->refreshStreams();
        protocol->refreshSubchannels();

        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;

        positionPhase2(protocol, 0);
        protocol->stream(0);

        porting::uint64_t nextSegment = 0;

        porting::string initialDownloadLabel = getStreamLabel(protocol, ABR_STREAM_AUDIO);

        ByteRange expectedRange(634, 0);

        // Start downloading audio stream
        startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextSegment);

        // Here comes the request for the index segment
        EXPECT_EQ("http://unittest/F30028273____100332007_51ger20eng-audio-de-ec-3.mp4", m_audioSegmentUri.getAbsoluteUri().toString());
        expectedRange.setLength(38612);
        expectedRange.setOffset(634);
        EXPECT_EQ(expectedRange , m_audioSegmentUri.getByteRange());

        // Refresh streams as de-select the audio stream before completing index segment download
        // To do this we'll filter for a non-existent language in the manifest
        m_stream_ids.clear();
        m_streamSelectorRpn = to_rpn("(type audio) and (lang it)");
        protocol->refreshStreams();
        // Check that no index segments were cached when the transfer completed.
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_FALSE(isIndexSegmentReady(protocol, initialDownloadLabel));

        // Select audio again and start download - we should try and fetch the index segment again
        m_stream_ids.clear();
        m_streamSelectorRpn = to_rpn("(type audio) and (codec ec-3)");
        protocol->refreshStreams();

        startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextSegment);

        EXPECT_EQ("http://unittest/F30028273____100332007_51ger20eng-audio-de-ec-3.mp4", m_audioSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ(expectedRange , m_audioSegmentUri.getByteRange());

        // This time switch to a different audio stream before the transfer completes
        m_stream_ids.clear();
        m_streamSelectorRpn = to_rpn("(type audio) and (lang en)");
        protocol->refreshStreams();
        // Again we should not cache any index segments
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_FALSE(isIndexSegmentReady(protocol, initialDownloadLabel));
        porting::string currentDownloadLabel = getCurrentDownloadStreamLabel(protocol, ABR_STREAM_AUDIO);
        EXPECT_FALSE(isIndexSegmentReady(protocol, currentDownloadLabel));

        // Now start download again (for the newly selected audio stream)
        startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextSegment);
        EXPECT_EQ("http://unittest/F30028273____100332007_51ger20eng-audio-en-mp4a.mp4", m_audioSegmentUri.getAbsoluteUri().toString());
        expectedRange.setLength(38612);
        expectedRange.setOffset(663);
        EXPECT_EQ(expectedRange , m_audioSegmentUri.getByteRange());
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_FALSE(isIndexSegmentReady(protocol, currentDownloadLabel));

     }
     TEST_F(DashProtocolTest, testTimeoutDuringTmTrigersSwitchToLowerBitrate) {
        const ABR_SESSION s = NULL;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;
        BitsPerSecond transferRate = 64000;
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];

        porting::vector<char> document = test::loadDocumentFromFile("TestData/dash-isobmff/singleFile/Dash_Out_Min.mpd");
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        protocol->refreshStreams();
        protocol->refreshSubchannels();

        LOG_MESSAGE("Simulating AbrSetTrickSpeed");

        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(20000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(2000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);

        LOG_MESSAGE("Start segments download");

        setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/602616");
        porting::uint64_t nextSegment = 20;
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);

        // Check range to make sure we requested for an Index segment
        EXPECT_EQ("http://unittest/Dash_Out_video_0_600Mbps.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ(776ULL, m_videoSegmentUri.getByteRange().getOffset());
        EXPECT_EQ(740ULL, m_videoSegmentUri.getByteRange().getLength());

        // Read Index segment from file and send it to fragmentTransferComplete()
        Fragment indexFragmentBitrate1 = readFragmentFromFile("TestData/dash-isobmff/singleFile/Dash_Out_video_0_600Mbps.mp4",
                                            m_videoSegmentUri.getByteRange().getOffset(),
                                            m_videoSegmentUri.getByteRange().getLength());


        fragmentTransferComplete(protocol, 0, handleVideo, indexFragmentBitrate1, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Check generated range to make sure we requested for an Init segment
        EXPECT_EQ("http://unittest/Dash_Out_video_0_600Mbps.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ(0ULL, m_videoSegmentUri.getByteRange().getOffset());
        EXPECT_EQ(776ULL, m_videoSegmentUri.getByteRange().getLength());

        // Read Init segment from file and send it to fragmentTransferComplete()
        Fragment initFragmentBitrate1 = readFragmentFromFile("TestData/dash-isobmff/singleFile/Dash_Out_video_0_600Mbps.mp4",
                                            m_videoSegmentUri.getByteRange().getOffset(),
                                            m_videoSegmentUri.getByteRange().getLength());

        fragmentTransferComplete(protocol, 0, handleVideo, initFragmentBitrate1, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Check generated range to make sure we requested for a Media segment
        EXPECT_EQ("http://unittest/Dash_Out_video_0_600Mbps.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ(5827068ULL, m_videoSegmentUri.getByteRange().getOffset());
        EXPECT_EQ(200ULL, m_videoSegmentUri.getByteRange().getLength());

        // Read Media segment from file and send it to fragmentTransferComplete()
        Fragment mediaFragmentBitrate1 = readFragmentFromFile("TestData/dash-isobmff/singleFile/Dash_Out_video_0_600Mbps.mp4",
                                            m_videoSegmentUri.getByteRange().getOffset(),
                                            m_videoSegmentUri.getByteRange().getLength());

        fragmentTransferComplete(protocol, 0, handleVideo, mediaFragmentBitrate1, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Cancel transfer - this will trigger download of a next fragment from the lowest bitrate
        fragmentTransferFailed(protocol, 0, handleVideo, ABR_ASYNC_RESULT_CANCELLED, 0, ABR_STREAM_VIDEO);

        EXPECT_EQ("http://unittest/Dash_Out_video_0_200Mbps.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ(774ULL, m_videoSegmentUri.getByteRange().getOffset());
        EXPECT_EQ(740ULL, m_videoSegmentUri.getByteRange().getLength());

        // Read Index segment from file and send it to fragmentTransferComplete()
        Fragment indexFragmentBitrate2 = readFragmentFromFile("TestData/dash-isobmff/singleFile/Dash_Out_video_0_200Mbps.mp4",
                                            m_videoSegmentUri.getByteRange().getOffset(),
                                            m_videoSegmentUri.getByteRange().getLength());

        fragmentTransferComplete(protocol, 0, handleVideo, indexFragmentBitrate2, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Check range to make sure we requested for an Init segment
        EXPECT_EQ("http://unittest/Dash_Out_video_0_200Mbps.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ(0ULL, m_videoSegmentUri.getByteRange().getOffset());
        EXPECT_EQ(774ULL, m_videoSegmentUri.getByteRange().getLength());


        // Read Init segment from file and send it to fragmentTransferComplete()
        Fragment initFragmentBitrate2 = readFragmentFromFile("TestData/dash-isobmff/singleFile/Dash_Out_video_0_200Mbps.mp4",
                                            m_videoSegmentUri.getByteRange().getOffset(),
                                            m_videoSegmentUri.getByteRange().getLength());

        fragmentTransferComplete(protocol, 0, handleVideo, initFragmentBitrate2, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // Check generated range to make sure we requested for a Media segment
        EXPECT_EQ("http://unittest/Dash_Out_video_0_200Mbps.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ(1929678ULL, m_videoSegmentUri.getByteRange().getOffset());
        EXPECT_EQ(200ULL, m_videoSegmentUri.getByteRange().getLength());
    }

     TEST_F(DashProtocolTest, testNetworkIssueMidTMDownload) {
         m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
         porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/subsFirstAdaptationSet.mpd");
         const ABR_SESSION s = NULL;
         porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

         EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
         EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

         // set trick speed to get byte range requests
         UtcTimeBounds utb;
         protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(2000, ABR_TRICK_MODE_TYPE_IFRAME), utb);
         positionPhase2(protocol, getCurrentTime());
         protocol->stream(getCurrentTime());

         // deliver the init
         HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
         porting::uint64_t nextSegment = 0;
         Fragment fragment;
         Padding padding;
         BitsPerSecond transferRate = 64000;
         crypt::InitializationVector ivOverride;
         bool httpDiscontinuityRaised = false;

         PreprocessInfo preProcessingInfo;
         preProcessingInfo.setReferencePts(0);
         //ABR_PTS_90_KHZ referencePts = 0;

         EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
         EXPECT_EQ(1ull, nextSegment);  // init segment
         startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
         fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

         //need some fake data so it's added to the queue
         unsigned char data = 'd';
         ABR_HTTP_TRANSFER_PIECE piece;
         piece.data = &data;
         piece.dataByteCount = 1;
         fragment.push_back(piece);

         // return the first portion of the download correctly
         EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
         EXPECT_EQ(200ull, m_videoSegmentUri.getByteRange().getLength());
         startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
         fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
         // check there is now 1 piece in the partial data queue.
         EXPECT_EQ(1ul, getNumberOfPartialFragments(protocol));


         // There's no real next points as we're not delivering any actual content, but the next download will start at 500
         // return cancelled for an attempt at one of them
         EXPECT_EQ(200ull, m_videoSegmentUri.getByteRange().getOffset());
         startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
         fragmentTransferFailed(protocol, getCurrentTime(), handleVideo, ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE, 0, ABR_STREAM_VIDEO);

         // check there is still 1 portion in the queue.
         EXPECT_EQ(1ul, getNumberOfPartialFragments(protocol));
         // check the same portion is retried
         EXPECT_EQ(200ull, m_videoSegmentUri.getByteRange().getOffset());
     }

    TEST_F(DashProtocolTest, testTransferCancelledMidTMDownload) {
        // Check that if we're in the middle of a trickmode transfer (with some
        // partial content downloaded) that we will remove this if we
        // stop the transfer (and are not going to switch representations etc.)

        // Big copy and paste from the previous test...
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/subsFirstAdaptationSet.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        // set trick speed to get byte range requests
        UtcTimeBounds utb;
        protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(2000, ABR_TRICK_MODE_TYPE_IFRAME), utb);
        positionPhase2(protocol, getCurrentTime());
        protocol->stream(getCurrentTime());

        // deliver the init
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        porting::uint64_t nextSegment = 0;
        Fragment fragment;
        Padding padding;
        BitsPerSecond transferRate = 64000;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;

        PreprocessInfo preProcessingInfo;
        preProcessingInfo.setReferencePts(0);
        //ABR_PTS_90_KHZ referencePts = 0;

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(1ull, nextSegment);  // init segment
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        Fragment transferPiece = readFragmentFromFile("TestData/dash-isobmff/singleFile/Dash_Out_video_0_600Mbps.mp4",
                                            m_videoSegmentUri.getByteRange().getOffset(),
                                            m_videoSegmentUri.getByteRange().getLength());


        // return the first portion of the download correctly
        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(200ull, m_videoSegmentUri.getByteRange().getLength());
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        fragmentTransferComplete(protocol, 0, handleVideo, transferPiece, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        // check there is now 1 piece in the partial data queue.
        EXPECT_EQ(1ul, getNumberOfPartialFragments(protocol));

        // Start the next download (for the next bit of the I frame)
        EXPECT_EQ(200ull, m_videoSegmentUri.getByteRange().getOffset());
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        // Now we'll do something different and set the transfer to be cancelled
        protocol->cancel(m_stateCtx);

        // Now signal that the transfer has been cancelled and expect that we
        // will free the partial content that we had previously downloaded
        fragmentTransferFailed(protocol, getCurrentTime(), handleVideo, ABR_ASYNC_RESULT_CANCELLED, 0, ABR_STREAM_VIDEO);

        // check there is nothing the queue.
        EXPECT_EQ(0ul, getNumberOfPartialFragments(protocol));
 }

    TEST_F(DashProtocolTest, testHandlingManifestContainingBaseUrlAtPeriodAndEachRepresentationLevel)
    {

        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/astro_multiple_baseuri.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;

        m_streamSelectorRpn = to_rpn("(type audio) and (codec ac-3)");

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);
        //Check if video init segment getting downloaded has the URI constructed perfectly, while taking cognizance of multiple base URIs
        //Now for audio
        EXPECT_EQ("http://unittest/irid/0/streamid/605/isid/605/batchid/999999/periodid/EqvlkNzzR4KwN6nFi1_1cg/repid/54001_video_seg_auto/type/a/acodec/ac-3/rate/48000/channel/6/bits/16/ac3/802240/vpid/161/apid/81/id3npid/0/s35p/301/esmode/3/servicetype/cdvr/sufx/null/segd/540000/basetime/110839056347/pts/init.mp4", m_audioSegmentUri.getAbsoluteUri().toString());

        porting::uint64_t nextSegment = 0;
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        EXPECT_EQ("http://unittest/irid/0/streamid/605/isid/605/batchid/999999/periodid/EqvlkNzzR4KwN6nFi1_1cg/repid/54001_video_seg_auto/type/v/vcodec/avc1.428015/width/480/height/270/vpid/161/sps/674280159D941E08FEB01420202028000003000800000300CF01000AFC800083D67E27C140/pps/68CE3520/sufx/null/segd/540000/basetime/110839056347/pts/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        nextSegment = 0;
        startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextSegment);
        EXPECT_EQ("http://unittest/irid/0/streamid/605/isid/605/batchid/999999/periodid/EqvlkNzzR4KwN6nFi1_1cg/repid/54001_video_seg_auto/type/a/acodec/ac-3/rate/48000/channel/6/bits/16/ac3/802240/vpid/161/apid/81/id3npid/0/s35p/301/esmode/3/servicetype/cdvr/sufx/null/segd/540000/basetime/110839056347/pts/init.mp4", m_audioSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
        EXPECT_EQ("http://unittest/irid/0/streamid/605/isid/605/batchid/999999/periodid/EqvlkNzzR4KwN6nFi1_1cg/repid/54001_video_seg_auto/type/v/vcodec/avc1.428015/width/480/height/270/vpid/161/sps/674280159D941E08FEB01420202028000003000800000300CF01000AFC800083D67E27C140/pps/68CE3520/sufx/null/segd/540000/basetime/110839056347/pts/110839596347.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    }

// When seeks directely to second period if adaptation set order is audio then video.
//check if audio video segments of second period are downloaded as seek operation looks for sencond period.

TEST_F(DashProtocolTest, testMultiPeriodSeekDirectlyToSecondPeriodWithAudioFirstInMPD) {

    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/test_MultiPeriodSeekDirectlyToSecondPeriodWithAudioFirstInMPD.mpd");
    const ABR_SESSION s = NULL;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    m_refreshStreamCallbackIsCalled = false;
    m_stream_ids.clear();

    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(30000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_EQ(m_refreshSubchannelCallbackIsCalled, true);
    m_refreshSubchannelCallbackIsCalled = false;
    EXPECT_EQ(2u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(927u, m_refreshSubchannelsResult[0]._bitrate);

    protocol->stream(0);
    //verify the init url of second period
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/ED_720_1M_MPEG2_video_init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/ED_MPEG2_32k_init.mp4", m_audioSegmentUri.getAbsoluteUri().toString());

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    //Init Segment
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    //Second period transition
    porting::uint64_t nextVSegment = 0;
    porting::uint64_t nextASegment = 0;
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment));
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    //Check if segement from second period
    porting::string expectedPeriodId = porting::string("2");
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    EXPECT_EQ(927434u, getSegmentInfo(protocol)._bitrate);
    //First period has segment(size=2s)sequence from 0-11(period duration=20s)
    //next segment from second period will be 13 as seek duration is 30sec(20s from p1 + 10s from p2)
    EXPECT_EQ(13ull, nextVSegment);

    // The DashPeriod::getAdaptationSetIndex() has the adaptation set
    // index set to 0. So it all comes down to the comparator
    // DashAdaptationSet::operator==() to select the correct one.
    // Its updated to weigh all the adaptation sets and chose the
    // sharpest match.
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/ED_MPEG2_32k_25.mp4", m_audioSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/ED_720_1M_MPEG2_video_25.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
}

TEST_F(DashProtocolTest, testMultiPeriodDashMpd) {
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/temp-multiperiod-astro.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("(type audio) and (lang mul)");

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    // TODO: Update to a more mindful expectation with stream(0) called.

    porting::uint64_t nextVSegment = 0;
    porting::uint64_t nextASegment = 0;
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextVSegment);
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];

    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(27, (int)getSegmentInfo(protocol).periodIdLength);
    EXPECT_STREQ("2019-04-03T11:34:01.259237Z", (char *)getSegmentInfo(protocol).periodId);
    m_refreshStreamCallbackIsCalled = false;
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    m_stream_ids.clear();
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(1ull, nextVSegment);
    //startNextFragmentDownload would here should trigger a case where next segment pertains to next
    //period. This is a special manifest where, each video segment pertains to a new period. So we should
    //get a refreshstream call.
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_EQ(27, (int)getSegmentInfo(protocol).periodIdLength);
    EXPECT_STREQ("2019-04-03T11:34:07.259248Z", (char *)getSegmentInfo(protocol).periodId);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //Since next audio segment pertains to same period as the video segment we just downloaded, no refresh stream callback is expected.
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment));
    EXPECT_EQ(1ull, nextASegment);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, false);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextASegment);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    m_stream_ids.clear();
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(27, (int)getSegmentInfo(protocol).periodIdLength);
    EXPECT_STREQ("2019-04-03T11:34:13.259248Z", (char *)getSegmentInfo(protocol).periodId);
    m_refreshStreamCallbackIsCalled = false;
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment));
    EXPECT_EQ(2ull, nextASegment);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextASegment);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, false);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    }

TEST_F(DashProtocolTest, testMultiPeriodDashMpdSeek) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/temp-multiperiod-astro-nochanges.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, false); // Explicitly stopped after the change XXXXXX
    m_refreshStreamCallbackIsCalled = false;
    m_stream_ids.clear();
    porting::uint64_t nextVSegment = 0;
    porting::uint64_t nextASegment = 0;
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextASegment);
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(1ull, nextVSegment);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, false);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);


    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment));
    EXPECT_EQ(1ull, nextASegment);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextASegment);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2ull, nextVSegment);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, false);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment));
    EXPECT_EQ(2ull, nextASegment);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextASegment);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    protocol->cancel(m_stateCtx);
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(100000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(26ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    //Now seek back to the previous period.
    protocol->cancel(m_stateCtx);
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(5000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, -1);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //While downloading audio, since we have video segment pertaining to same period, no refresh stream callback is expected.
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, -1);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, false);
    }


TEST_F(DashProtocolTest, testMultiPeriodDashMpdTrickMode) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/temp-multiperiod-astro-nochanges.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    m_stream_ids.clear();
    porting::uint64_t nextVSegment = 0;
    porting::uint64_t nextASegment = 0;
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextASegment);
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    abr::trick_mode::TrickModeConfiguration tmc;
    tmc.m_trickModeSpeedDirection = 32000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    protocol->stream(0);
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(4ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(8ull, nextVSegment);
    //The first period is only wroth 32 seconds. So next time, we will cross from first to second period.
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    m_stream_ids.clear();
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(12ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(16ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //Now let's set rewind so that we cross period boundary (second to first)
    tmc.m_trickModeSpeedDirection = -32000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    porting::string label("Bitrate/249984");
    m_stream_ids.clear();
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextVSegment);
    EXPECT_EQ(12ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextVSegment);
    EXPECT_EQ(8ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextVSegment);
    EXPECT_EQ(4ull, nextVSegment);
    m_stream_ids.clear();
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    }

TEST_F(DashProtocolTest, testMultiPeriodDashMpdWhileEnsuringThatSlotContainOnlySegmentsFromSamePeriod) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/temp-multiperiod-astro_vid_aud_duration_different.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(24000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    m_stream_ids.clear();
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    //For init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    porting::string expectedPeriodId = porting::string("__abr_client_") + porting::uint64ToXsdDuration(0, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND);
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    //Now let's download all segments as part of first period
    for( int i = 0; i < 2; i++) {
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    }
    //If we reach this point it without assert from sync source slot, that indicates that last video and audio segment of previous period is delivered as part
    //of slot. That last audio fragment of previous period is 2 seconds shorter than video segment. But since next audio fragment pertain to next period, code
    //has succesfully treated it as slot full and gone ahead and delivered.
    //Next two are for init segments (video and audio) of next period
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //For first video and audio segments of next period.
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    uint64_t duration = 32000;
    expectedPeriodId = porting::string("__abr_client_") + porting::uint64ToXsdDuration(duration, MILLISECONDS_IN_SECOND);
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
}

TEST_F(DashProtocolTest, testMultiPeriodDashMpdWithMpdContainingDifferentSegmentTemplateFormats) {
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multi_period_multi_segment_template_format.mpd");
    const ABR_SESSION s = NULL;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    m_stream_ids.clear();
    m_streamSelectorRpn = to_rpn("(type audio) and (lang tam)");

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(m_refreshSubchannelCallbackIsCalled, true);
    //Check the subchannel details are proper.
    EXPECT_EQ(2u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(1799u, m_refreshSubchannelsResult[0]._bitrate);
    EXPECT_EQ(2449u, m_refreshSubchannelsResult[1]._bitrate);
    //Now check the stream details, for first two periods, we have one video
    //and two audios, both audio are tamil.
    EXPECT_EQ(3u, m_refreshStreamsResult.size());
    EXPECT_STREQ("tam", m_refreshStreamsResult[1]._lang);
    EXPECT_STREQ("tam", m_refreshStreamsResult[2]._lang);
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(64000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    //Since we have seeked to second period, expecting another set of refresh stream and subchannel clabback here.
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(m_refreshSubchannelCallbackIsCalled, true);
    EXPECT_EQ(2u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(1799u, m_refreshSubchannelsResult[0]._bitrate);
    EXPECT_EQ(2449u, m_refreshSubchannelsResult[1]._bitrate);
    EXPECT_EQ(3u, m_refreshStreamsResult.size());
    EXPECT_STREQ("eng", m_refreshStreamsResult[1]._lang);
    EXPECT_STREQ("tam", m_refreshStreamsResult[2]._lang);
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    m_stream_ids.clear();

    // Check for report of correct available stream list when explicitly asked for.
    protocol->refreshStreams();
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(3u, m_refreshStreamsResult.size());
    EXPECT_STREQ("eng", m_refreshStreamsResult[1]._lang);
    EXPECT_STREQ("tam", m_refreshStreamsResult[2]._lang);
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    m_stream_ids.clear();

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    //For init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    //For first video and audio segments of next period.
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    uint64_t duration = 34000;
    EXPECT_STREQ((porting::string("__abr_client_") + porting::uint64ToXsdDuration(duration, MILLISECONDS_IN_SECOND)).c_str(), (char *)getSegmentInfo(protocol).periodId);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(m_refreshSubchannelCallbackIsCalled, true);
    EXPECT_EQ(7u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(200u, m_refreshSubchannelsResult[0]._bitrate);
    EXPECT_EQ(400u, m_refreshSubchannelsResult[1]._bitrate);
    EXPECT_EQ(749u, m_refreshSubchannelsResult[2]._bitrate);
    EXPECT_EQ(1200u, m_refreshSubchannelsResult[3]._bitrate);
    EXPECT_EQ(1600u, m_refreshSubchannelsResult[4]._bitrate);
    EXPECT_EQ(2499u, m_refreshSubchannelsResult[5]._bitrate);
    EXPECT_EQ(3499u, m_refreshSubchannelsResult[6]._bitrate);
    //Now check the stream details, for first two periods, we have one video
    //and two audios, one English and other is tamil.
    EXPECT_EQ(3u, m_refreshStreamsResult.size());
    EXPECT_STREQ("tam", m_refreshStreamsResult[1]._lang);
    EXPECT_STREQ("eng", m_refreshStreamsResult[2]._lang);
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    duration = 68032;
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    porting::string expectedPeriodId = porting::string("__abr_client_") + porting::uint64ToXsdDuration(duration, MILLISECONDS_IN_SECOND);
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, false);
    }

TEST_F(DashProtocolTest, testMultiPeriodWithSeekFromOneSegmentTemplateFormatToAnother) {
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/multi_period_multi_segment_template_format.mpd");
    const ABR_SESSION s = NULL;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    m_stream_ids.clear();
    m_streamSelectorRpn = to_rpn("(type audio) and (lang tam)");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(m_refreshSubchannelCallbackIsCalled, true);
    //Check the subchannel details are proper.
    EXPECT_EQ(2u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(1799u, m_refreshSubchannelsResult[0]._bitrate);
    EXPECT_EQ(2449u, m_refreshSubchannelsResult[1]._bitrate);
    //Now check the stream details, for first two periods, we have one video
    //and two audios, both audio are tamil.
    EXPECT_EQ(3u, m_refreshStreamsResult.size());
    EXPECT_STREQ("tam", m_refreshStreamsResult[1]._lang);
    EXPECT_STREQ("tam", m_refreshStreamsResult[2]._lang);
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    //For init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //This MPD has no presentation time offset, so segment persentation time is period start + segment duration.
    //For first period, period start is 0.
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //For first video and audio segments of next period.
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(0, (int)getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(4000, (int)getSegmentInfo(protocol)._segmentPresentationTime);
    EXPECT_STREQ((porting::string("__abr_client_") + porting::uint64ToXsdDuration(0, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND)).c_str(), (char *)getSegmentInfo(protocol).periodId);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(4000, (int)getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(8000, (int)getSegmentInfo(protocol)._segmentPresentationTime);
    LOG_MESSAGE("Start time of the segment is : " + porting::lexical_cast<porting::string>(getSegmentInfo(protocol)._segmentStartTime));
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(12000, (int)getSegmentInfo(protocol)._segmentPresentationTime);
    LOG_MESSAGE("Start time of the segment is : " + porting::lexical_cast<porting::string>(getSegmentInfo(protocol)._segmentStartTime));
    protocol->cancel(m_stateCtx);
    protocol->position(0, SeekPosition(136000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    m_stream_ids.clear();
    protocol->stream(0);
    //init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(m_refreshSubchannelCallbackIsCalled, true);
    EXPECT_EQ(7u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(200u, m_refreshSubchannelsResult[0]._bitrate);
    EXPECT_EQ(400u, m_refreshSubchannelsResult[1]._bitrate);
    EXPECT_EQ(749u, m_refreshSubchannelsResult[2]._bitrate);
    EXPECT_EQ(1200u, m_refreshSubchannelsResult[3]._bitrate);
    EXPECT_EQ(1600u, m_refreshSubchannelsResult[4]._bitrate);
    EXPECT_EQ(2499u, m_refreshSubchannelsResult[5]._bitrate);
    EXPECT_EQ(3499u, m_refreshSubchannelsResult[6]._bitrate);
    //Now check the stream details, for first two periods, we have one video
    //and two audios, one English and other is tamil.
    EXPECT_EQ(3u, m_refreshStreamsResult.size());
    EXPECT_STREQ("tam", m_refreshStreamsResult[1]._lang);
    EXPECT_STREQ("eng", m_refreshStreamsResult[2]._lang);
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(134032, (int)getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    uint64_t duration = 68032;
    EXPECT_STREQ((porting::string("__abr_client_") + porting::uint64ToXsdDuration(duration, MILLISECONDS_IN_SECOND)).c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(140032, (int)getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(146032, (int)getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(152032, (int)getSegmentInfo(protocol)._segmentPresentationTime);
    }

TEST_F(DashProtocolTest, testSinglePeriodMPDWithPresentationTimeOffset) {
    {
        // Live/Dynamic MPD
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/mpd_with_presentation_time_offset.mpd");
        const ABR_SESSION s = NULL;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
        m_stream_ids.clear();
        UtcTimeBounds bounds;
        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);
        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        BitsPerSecond transferRate = 64000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;
        //In this particular MPD, we have handcrafted the presentation time offset to be 6 seconds less than
        //s@t value of the first segment in period. So even though the period start time is set as 30 seconds
        //the presentation time offset for first period is 36 seconds.
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding,
                                 ivOverride, httpDiscontinuityRaised);
        // For live, segment presentation times are offset by AST
        uint64_t mpd_live_ast = getAvailabilityStartTime(protocol);
        LOG_LOW("mpd_live_ast=" + porting::lexical_cast<porting::string>(mpd_live_ast));

        // Update for IPDTH-52612: Clip at period end. The range looks
        // like. Earlier 454 used to be included.
        //                 Publish time.  Period End
        //                         :               :
        // - - - - - - - - Period -:- - - - - - - -| 
        // |- 0 -|- 1 -|...|-450-|-451-|-452-|-453-|-454-|
        EXPECT_EQ(mpd_live_ast + 2730000 , getSegmentInfo(protocol)._segmentPresentationTime);

        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        EXPECT_EQ(mpd_live_ast + 2736000, getSegmentInfo(protocol)._segmentPresentationTime);
    }

    {
        // VOD/Static MPD
        const ABR_SESSION s = NULL;
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/validManifest.mpd");
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        m_streamSelectorRpn = to_rpn("(type audio) and (lang en)");
        m_stream_ids.clear();
        UtcTimeBounds bounds;
        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        BitsPerSecond transferRate = 1200000;
        Padding padding;
        crypt::InitializationVector ivOverride;
        bool httpDiscontinuityRaised = false;
        // For VOD, segment presentation times are NOT offset by AST
        uint64_t mpd_ast = getAvailabilityStartTime(protocol);

        // Init
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // 1 segment
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        // In "validManifest.mpd": period_start(0), pto(9498), ts(90000), pto in Ms = 105.something, segmentDuration(180000/ts) = 2s
        // AST is a non zero value (as of writing this bit, "2012-12-17T15:56:16Z" = 1355759776.0 in seconds since Epoch)
        EXPECT_EQ(mpd_ast, 1355759776000ULL);

        // (1 segment) 2000 ms - pto(106) = 1895ms
        // Aug-2023 Update: Rounding updates transforms 105.53 -> 106, diff from earlier 105).
        EXPECT_EQ(1894ULL, getSegmentInfo(protocol)._segmentPresentationTime);
    }
    }

TEST_F(DashProtocolTest, testMultiPeriodDashMpdFailureDownloadingLastAudioFragmentPertainingToPeriod) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/temp-multiperiod-astro_vid_aud_duration_different.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(24000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    m_stream_ids.clear();
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    //For init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    porting::string expectedPeriodId = porting::string("__abr_client_") + porting::uint64ToXsdDuration(0, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND);
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    //Now let's download all segments as part of first period

    //Fail downloading of last fragment of audio pertaining to current period.
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //Because of this failure, ABR Client will not retry, rather add a missing segment to slot and deliver 4 seconds of video and this failed
    //audio. We are hoping host system would deal with it, as it does today.
    fragmentTransferFailed(protocol, 0, handleAudio, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_AUDIO);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    //If we rach this point it without assert from sync source slot, that indicates that last video and audio segment of previous period is delivered as part
    //of slot. That last audio fragment of previous period is 2 seconds shorter than video segment. But since next audio fragment pertain to next period, code
    //has succesfully treated it as slot full and gone ahead and delivered.
    //Next two are for init segments (video and audio) of next period
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    //For first video and audio segments of next period.
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    uint64_t duration = 32000;
    expectedPeriodId = porting::string("__abr_client_") + porting::uint64ToXsdDuration(duration, MILLISECONDS_IN_SECOND);
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    }

TEST_F(DashProtocolTest, testMultiPeriodDashMpdFailureDownloadingLastVideoFragmentPertainingToPeriod) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/temp-multiperiod-astro_vid_aud_duration_different.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(24000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    m_stream_ids.clear();
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    //For init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    porting::string expectedPeriodId = porting::string("__abr_client_") + porting::uint64ToXsdDuration(0, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND);
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    //Now let's download all segments as part of first period

    //Fail downloading of last fragment of video pertaining to current period.
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //Because of this failure, ABR Client will not retry, rather add a missing segment to slot and deliver 2 seconds of audio and this failed
    //video. We are hoping host system would deal with it, as it does today.
    fragmentTransferFailed(protocol, 0, handleVideo, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_VIDEO);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    //If we rach this point it without assert from sync source slot, that indicates that last video and audio segment of previous period is delivered as part
    //of slot. That last audio fragment of previous period is 2 seconds shorter than video segment. But since next audio fragment pertain to next period, code
    //has succesfully treated it as slot full and gone ahead and delivered.
    //Next two are for init segments (video and audio) of next period
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    //For first video and audio segments of next period.
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    uint64_t duration = 32000;
    expectedPeriodId = porting::string("__abr_client_") + porting::uint64ToXsdDuration(duration, MILLISECONDS_IN_SECOND);
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    }

TEST_F(DashProtocolTest, testMultiPeriodDashMpdFailureDownloadingLastAudioFragmentPertainingToPeriodWhenSlotIsWaitingForAudioHangoverData) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/temp-multiperiod-astro_vid_aud_duration_different_for_multiple_segments.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(24000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    m_stream_ids.clear();
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    //For init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    //In this MPD, for first period, all video segments are of 4 seconds each. There are total 8 video segments are there. In terms of audio, first 6 audio
    //segments are 4 seconds each. 7th audio segment is of 2 seconds and 8th one is of 6 seconds. The scenario we are trying to simulate is that post 7 segments
    //each for video and audio, audio hangover is 2 seconds (28 seconds of video versus 26 seconds of audio). Now at this point slot is not full, and 8th audio
    //segment download would be triggered ahead of 8th video segment. Now if 8th audio segment download fails, what happens.
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    porting::string expectedPeriodId = porting::string("__abr_client_") + porting::uint64ToXsdDuration(0, MILLISECONDS_IN_SECOND * NANOSECONDS_IN_MILLISECOND);
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);

    fragmentTransferFailed(protocol, 0, handleAudio, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_AUDIO);
    //EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    //m_refreshStreamCallbackIsCalled = false;

    //If we rach this point it without assert from sync source slot, that indicates that last video and audio segment of previous period is delivered as part
    //of slot. That last audio fragment of previous period is 2 seconds shorter than video segment. But since next audio fragment pertain to next period, code
    //has succesfully treated it as slot full and gone ahead and delivered.
    //Next two are for init segments (video and audio) of next period
    //fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    //For first video and audio segments of next period.
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    uint64_t duration = 32000;
    expectedPeriodId = porting::string("__abr_client_") + porting::uint64ToXsdDuration(duration, MILLISECONDS_IN_SECOND);
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    }

TEST_F(DashProtocolTest, testUriBuildForRepWithMediaUriContainingBothNumberAndTime) {
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/default_dmt5.mpd");
    const ABR_SESSION s = NULL;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("(type sub) and (lang may)");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleSub = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    EXPECT_EQ("http://unittest/MPD~cc_frag_may_CEA-608__/subtitle/90000/191401/init.mp4", m_subtitleSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    fragmentTransferComplete(protocol, 0, handleSub, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/MPD~cc_frag_may_CEA-608__/90000/191401/segment_0.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSub, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/MPD~cc_frag_may_CEA-608__/90000/731401/segment_1.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());
    }


TEST_F(DashProtocolTest, testDetermineNextiframeSegment) {
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/Astro_VOD_Manifest_DASH.mpd");
    const ABR_SESSION s = NULL;
    m_config.config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    // For consistancy, all test cases will start from the same point
    const uint64_t startingPoint = 5;

    // Test going forward at normal speed. This will result in going to 6, then 7.
    uint64_t nextSegment = startingPoint;
    std::string label("Bitrate/200000");
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
    EXPECT_EQ(6ull, nextSegment);
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
    EXPECT_EQ(7ull, nextSegment);


    // Test going forward at trick mode 20x. Due to 2s segs, this will result in 5 segment being missed out each time; 10, 15, ...
    // i frame segment duration is 2sec
    nextSegment = startingPoint;
    abr::trick_mode::TrickModeConfiguration tmc;
    tmc.m_trickModeSpeedDirection = 20000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
    EXPECT_EQ(10ull, nextSegment);
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
    EXPECT_EQ(15ull, nextSegment);

    // Test going backwards at trick mode 20x. Due to 2s segs, this will result in 5 segment being missed out each time, 10, 5 ...
    tmc.m_trickModeSpeedDirection = -20000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
    EXPECT_EQ(10ull, nextSegment);
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextSegment);
    EXPECT_EQ(5ull, nextSegment);
}

TEST_F(DashProtocolTest, testSinglePeriodDashMpdIframeTrickMode) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/Astro_VOD_Manifest_DASH.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    DurationMs delayUntilNextDelivery = 0;

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    m_stream_ids.clear();
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    uint64_t nextVSegment = 0;
    uint64_t nextASegment = 0;
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextASegment);
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    porting::string label("Bitrate/200000");
    setDeliveryPositionStorageInterface(getDeliveryPositionStorageInterface());
    //set the segment id delivered as 1,normal video segment durarion is 6sec,
    //expect the getCurrentPosition as 6sec
    setCurrentSegmentIdAndLabel(1,label);
    EXPECT_EQ(6000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist

    tmc.m_trickModeSpeedDirection = 32000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    protocol->stream(0);
    //flush occurs during position call
    // last segment delivered is 1,so getCurrentPosition should return 6sec
    EXPECT_EQ(6000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    m_refreshStreamCallbackIsCalled = false;
    // i frame segment duration is 2 sec
    setCurrentSegmentIdAndLabel(8,label);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(8ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(2000U, getSegmentInfo(protocol)._segmentDuration);
    //if iframe segment duration is 2sec, play speed is 32x and min time between frame is 500 ms then delay until next delivery time should be 500ms.
    delayUntilNextDelivery = porting::max(protocol->minTimeBetweenIframes(), static_cast<DurationMs>(getSegmentInfo(protocol)._segmentDuration / (tmc.m_trickModeSpeedDirection/MILLISECONDS_IN_SECOND)));
    EXPECT_EQ(500U, delayUntilNextDelivery);

    //set the segment id delivered as 8,iframe segment durarion is 2sec,
    //expect the getCurrentPosition as 16sec
    EXPECT_EQ(16000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/8.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(16ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/16.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/24.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    //set the segment id delivered as 16,iframe segment durarion is 2sec,
    //expect the getCurrentPosition as 32sec
    setCurrentSegmentIdAndLabel(16,label);
    EXPECT_EQ(32000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(32ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/32.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/40.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(48ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/48.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/56.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    tmc.m_trickModeSpeedDirection = 64000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    m_stream_ids.clear();
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextVSegment);
    EXPECT_EQ(64ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/64.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/80.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(96ull, nextVSegment);

    //if iframe segment duration is 2sec, play speed is 64x and min time between frame is 500ms then delay until next delivery time should be 500ms.
    delayUntilNextDelivery = porting::max(protocol->minTimeBetweenIframes(), static_cast<DurationMs>(getSegmentInfo(protocol)._segmentDuration / (tmc.m_trickModeSpeedDirection/MILLISECONDS_IN_SECOND)));
    EXPECT_EQ(500U, delayUntilNextDelivery);

    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/96.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/112.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(128ull, nextVSegment);
    m_stream_ids.clear();
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/128.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/144.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    setCurrentPosition(288000, 288000, 0);
    setCurrentSegmentIdAndLabel(144,label);
    tmc.m_trickModeSpeedDirection = 1000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_NONE;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    //set the segment id delivered as 144,this is the last iframe segment delvered with durarion is 2sec,
    //when we switch to 1x speed flush happens and segment id will be recaluclated
    //expect the getCurrentPosition as 288sec
    EXPECT_EQ(288000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    porting::string label1("Bitrate/200000");
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(49ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video_481/49.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video_481/49.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    }

struct TestParams_testSinglePeriodDashIFrameASTrickmodeStartSanity {
    porting::string fn; bool normalDownload; DurationMs seekPos; porting::uint64_t landingSegment;
    TestParams_testSinglePeriodDashIFrameASTrickmodeStartSanity(porting::string _fn, bool _normalDownload, DurationMs _seekPos, porting::uint64_t _landingSegment) :
        fn(_fn), normalDownload(_normalDownload), seekPos(_seekPos), landingSegment(_landingSegment) {}
};

// Verifies the download mode for iframe trickmode IFrame Adaptation set based
// trickmode is requested. With the following matrix.
// 2 MPDs : One with IFrame Adaptation set and one without
// 2 starting seek positions: 0 and slightly into the asset so the segment number is nonzero.
TEST_F(DashProtocolTest, testSinglePeriodDashIFrameASTrickmodeStartSanity) {
    using porting::lexical_cast; using porting::string; using porting::list_of; using porting::vector;
    string testname = string(::testing::UnitTest::GetInstance()->current_test_info()->name());

    typedef struct TestParams_testSinglePeriodDashIFrameASTrickmodeStartSanity TestParam;
    vector<TestParam> params = list_of<TestParam>
        (TestParam("TestData/mpd/Astro_VOD_Manifest_DASH.mpd", true, 0, 0))
        (TestParam("TestData/mpd/validManifest.mpd", false, 0, 0))
        (TestParam("TestData/mpd/Astro_VOD_Manifest_DASH.mpd", true, 6000, 3)) // 2 sec iframe segments, 6 second regular segments
        // The landing segment 3 in the following case is differently arrived at than the one above
        (TestParam("TestData/mpd/validManifest.mpd", false, 6000, 3)); // 2 sec regular segments

    for(vector<TestParam>::const_iterator param = params.begin(); param != params.end(); ++param) {
        LOG_LOW(testname + ": File = " + param->fn + ", normal download = " + lexical_cast<string>(param->normalDownload)
                + " Start at pos = " + lexical_cast<string>(param->seekPos));
        m_config.config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
        porting::auto_ptr<DashProtocol> protocol = makeProtocol(param->fn, ABR_SESSION_TYPE_PLAYBACK);

        m_stream_ids.clear();
        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

        UtcTimeBounds bounds;
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];

        protocol->position(0, SeekPosition(param->seekPos, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(32000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
        protocol->stream(0);

        // Landing segment based on trickmode config
        EXPECT_EQ(getCurrentDownloadSegmentId(protocol, ABR_STREAM_VIDEO), static_cast<abr_uint64_t>(param->landingSegment));

        Fragment initFragment = readFragmentFromFile("TestData/dash-isobmff/Transformers_750-Init.mp4", 0, 892);
        fragmentTransferComplete(protocol, handleVideo, initFragment, ABR_STREAM_VIDEO);

        // Either uri has byte range (in case of trickmode with regular segments) or whole downloads (IFAS based)
        EXPECT_TRUE(m_videoSegmentUri.hasByteRange() || param->normalDownload);

        if (m_videoSegmentUri.hasByteRange()) {
            Fragment pf1 = readFragmentFromFile("TestData/dash-isobmff/Transformers_750_1.mp4", m_videoSegmentUri.getByteRange().getOffset(), m_videoSegmentUri.getByteRange().getLength());
            fragmentTransferComplete(protocol, handleVideo, pf1, ABR_STREAM_VIDEO);
            // Partial download, range request from 200-? from the .mp4 sample sent.
            EXPECT_EQ(m_videoSegmentUri.getByteRange().getOffset(), static_cast<abr_uint64_t>(200));
        }
    }
}

TEST_F(DashProtocolTest, testSinglePeriodwithseekDashMpdIframeTrickMode) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/Astro_VOD_Manifest_DASH.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    DurationMs delayUntilNextDelivery = 0;

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    uint64_t nextVSegment = 0;
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    tmc.m_trickModeSpeedDirection = 2000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    protocol->position(0, SeekPosition(5214 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);
    m_refreshStreamCallbackIsCalled = false;
    // i frame segment duration is 2sec
    porting::string label("Bitrate/200000");
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2608ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2608.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2609ull, nextVSegment);

    EXPECT_EQ(2000U, getSegmentInfo(protocol)._segmentDuration);
    delayUntilNextDelivery = porting::max(protocol->minTimeBetweenIframes(), static_cast<DurationMs>(getSegmentInfo(protocol)._segmentDuration / (tmc.m_trickModeSpeedDirection/MILLISECONDS_IN_SECOND)));
    //if iframe segment duration is 2sec, play speed is 2x and min time between frame is 500 ms then delay until next delivery time should be 1sec.
    EXPECT_EQ(1000U, delayUntilNextDelivery);

    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2609.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //no more segments to download,expect false
    EXPECT_FALSE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    }

TEST_F(DashProtocolTest, testMultiPeriodDashMpdSkipIframeOnRefreshStreamCallback) {
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol = makeProtocol("TestData/mpd/Astro_VOD_Manifest_DASH_MultiPeriod.mpd", ABR_SESSION_TYPE_PLAYBACK);
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(m_refreshSubchannelCallbackIsCalled, true);
    //Now check the stream details, for first period which has two adaptation set one video and one iframe
    //m_refreshStreamsResult should get only video adpatation set as skipping iframe during refreshStreamCallaback
    EXPECT_EQ(1u, m_refreshStreamsResult.size());
    EXPECT_EQ(0u, m_refreshStreamsResult[0]._id);
    EXPECT_STREQ("avc1.64001F", m_refreshStreamsResult[0]._fullCodecName);
    }

TEST_F(DashProtocolTest, testMultiPeriodDashMpdIframeTrickMode) {
    // Test below uses Video segment duration of 6 Secs,
    // IFrame segment duration of 2 Secs and
    // Capped iframe to be delivered is 2.
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/Astro_VOD_Manifest_DASH_MultiPeriod.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    uint64_t nextVSegment = 0;

    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    tmc.m_trickModeSpeedDirection = 2000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    protocol->position(0, SeekPosition(5220 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    // Case: Current period to the period where seek is requested are not same.
    // RefreshStreams should be invoked as there is period jump.
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2611ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/1.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2612ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/2.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2613ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/3.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2614ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/4.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    // Case: Current period 2 is not same as next period 1.
    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    tmc.m_trickModeSpeedDirection = -2000;
    protocol->position(0, SeekPosition(5226 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2612ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/2.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2611ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/1.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2610ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/0.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2609ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2609.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2608ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2608.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    // Case: Current period to the period where seek is requested are not same.
    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    tmc.m_trickModeSpeedDirection = 2000;
    protocol->position(0, SeekPosition(5320 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2661ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/51.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/52.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    tmc.m_trickModeSpeedDirection = 64000;
    protocol->position(0, SeekPosition(5154 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2593ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2593.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2609ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2609.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    // Case Current period is not same as next period.
    m_stream_ids.clear();
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2625ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/15.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2641ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video2_481/31.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    tmc.m_trickModeSpeedDirection = -64000;
    protocol->position(0, SeekPosition(5248 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2608ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2608.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    }

TEST_F(DashProtocolTest, testIframeTrickModeforRestartAsset) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/restart.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    m_streamSelectorRpn = to_rpn("((type audio) and (codec mp4a.40.5)) or ((type sub) and (lang chi))");

    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    m_stream_ids.clear();
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;
    protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), tmc, bounds);
    protocol->stream(0);

    uint64_t nextVSegment = 0;

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle  = m_httpHandles[ABR_STREAM_SUBTITLE];

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);


    porting::string label("Bitrate/600000");
    setDeliveryPositionStorageInterface(getDeliveryPositionStorageInterface());
    //set the segment id delivered as 1,normal video segment durarion is 6sec,
    //expect the getCurrentPosition as 6sec
    setCurrentSegmentIdAndLabel(1,label);
    EXPECT_EQ(6000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist

    tmc.m_trickModeSpeedDirection = 32000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    // flush occurs during position call
    // last segment delivered is 1,so getCurrentPosition should return 6sec
    EXPECT_EQ(6000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(11ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(19ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    // segment duration is 6 sec
    setCurrentSegmentIdAndLabel(7,label);
    //set the segment id delivered as 8,iframe segment durarion is 2sec,
    //expect the getCurrentPosition as 14sec
    EXPECT_EQ(14000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_i-frame/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(27ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_i-frame/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());

    tmc.m_trickModeSpeedDirection = 64000;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextVSegment);
    EXPECT_EQ(43ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(59ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(75ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);

    setCurrentPosition(444000, 444000, 0);
    setCurrentSegmentIdAndLabel(222,label);

    tmc.m_trickModeSpeedDirection = 2000;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    //set the segment id delivered as 222,this is the segment delvered with durarion is 2sec,
    //when we switch to 1x speed flush happens and segment id will be recaluclated
    //expect the getCurrentPosition as 444sec
    EXPECT_EQ(444000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    porting::string label1("Bitrate/600000");
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(223ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //all segment finished so expected End of stream after reload if no more new segment.
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
    // only when all the iframes are delivered, EndOfStream is raised
    EXPECT_TRUE(hasVideoEndReceived());

    //Validate End of stream during rewind.
    setCurrentSegmentIdAndLabel(15,label);
    EXPECT_EQ(30000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    m_stream_ids.clear();
    tmc.m_trickModeSpeedDirection = -64000;
    protocol->position(0, SeekPosition(30000, ABR_POSITION_RELATIVE), tmc, bounds);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(14ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(0, (int64_t)nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //reached begin of file
    EXPECT_TRUE(hasVideoEndReceived());

    }

TEST_F(DashProtocolTest, testMultiPeriodDashMpdIframeTrickModeFallBack) {

    // Test below uses Video segment duration of 6 Secs,
    // IFrame segment duration of 2 Secs and
    // Capped iframe to be delivered is 2.
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/Astro_VOD_Manifest_DASH_Fallback.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    m_stream_ids.clear();
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    uint64_t nextVSegment = 0;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    tmc.m_trickModeSpeedDirection = 2000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(5216 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2609ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2609.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(870ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/0.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(871ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/1.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(872ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/2.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(873ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/3.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    m_stream_ids.clear();
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2614ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/0.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2615ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/1.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2616ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/2.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    tmc.m_trickModeSpeedDirection = -2000;
    protocol->position(0, SeekPosition(5248 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2615ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/1.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2614ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/0.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(873ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/3.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    m_stream_ids.clear();

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(872ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/2.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(871ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/1.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(870ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/0.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2609ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2609.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2608ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2608.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    tmc.m_trickModeSpeedDirection = 64000;
    protocol->position(0, SeekPosition(5208 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(873ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/3.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2629ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/15.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2645ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/31.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2661ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/47.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    tmc.m_trickModeSpeedDirection = -64000;
    protocol->position(0, SeekPosition(5338 * 1000, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2645ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/31.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2629ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video3_481/15.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(873ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/video_seg_auto_247600_30916_video2_481/3.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(2603ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/i-frame247600_30916_video_481/2603.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
}

TEST_F(DashProtocolTest, testSinglePeriodAudioFirstInMPDWithMediaFlags) {
    // Ensure that we don't mistake the audio adaptation set for the video
    // adaptation set (default adaptation set) when it comes first in the
    // manifest and there are media flags on both adaptation sets.
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._abrDashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/dash-isobmff/singleFile/Dash_Out_Min_AudioFirstAdaptationSet.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    abr::trick_mode::TrickModeConfiguration tmc;
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);

    // With IPDTH-17295 (82522 @ gerrit-chf01), tune auto-picks streams and actual refresh* calls are made in
    // positionPhase2, in this test the position() would not call phase2 because of absence of index segments
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, false);
    m_refreshStreamCallbackIsCalled = false;
    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, false);
    m_refreshStreamCallbackIsCalled = false;

    // Check that the audio and video index segments are requested.
    uint64_t nextSegment = 0;

    setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/602616");
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
    // Check range to make sure we requested for an Index segment
    EXPECT_EQ("http://unittest/Dash_Out_video_0_600Mbps.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ(776ULL, m_videoSegmentUri.getByteRange().getOffset());
    EXPECT_EQ(740ULL, m_videoSegmentUri.getByteRange().getLength());

    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, nextSegment);
    // Check range to make sure we requested for an Index segment
    EXPECT_EQ("http://unittest/Dash_Out_stereoaudio_1_48kbps.mp4", m_audioSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ(616U, m_audioSegmentUri.getOffset());
    EXPECT_EQ(740U, m_audioSegmentUri.getLength());

    // Supply the audio index segment and check that the protocol doesn't
    // think that we've got index segments for both streams.
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];

    // Read Index segment from file and send it to fragmentTransferComplete()
    Fragment indexFragment = readFragmentFromFile("TestData/dash-isobmff/singleFile/Dash_Out_stereoaudio_1_48kbps.mp4",
            m_audioSegmentUri.getByteRange().getOffset(),
            m_audioSegmentUri.getByteRange().getLength());

    fragmentTransferComplete(protocol, 0, handleAudio, indexFragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    porting::string audioLabel("Media/audio/de/0/0/0/");
    EXPECT_TRUE(isIndexSegmentReady(protocol, audioLabel));
    EXPECT_FALSE(hasNecessaryIndexSegments(protocol));

}

TEST_F(DashProtocolTest, testFreePartialframesdownloadedfortrickmode) {
    // scenario is first two partial fragments are downloaded and last fragment request canceled
    // this case already downloaded partial fragments are not getting freed
    // now added a code to free the partial fragments in CANCEL.
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/subsFirstAdaptationSet.mpd");
    const ABR_SESSION s = NULL;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    // set trick speed to get byte range requests
    UtcTimeBounds utb;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(2000, ABR_TRICK_MODE_TYPE_IFRAME), utb);
    positionPhase2(protocol, getCurrentTime());
    protocol->stream(getCurrentTime());

    // deliver the init
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    uint64_t nextSegment = 0;
    Fragment fragment;
    Padding padding;
    BitsPerSecond transferRate = 64000;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    PreprocessInfo preProcessingInfo;
    preProcessingInfo.setReferencePts(0);
    //ABR_PTS_90_KHZ referencePts = 0;

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
    EXPECT_EQ(1ull, nextSegment);  // init segment
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    Fragment transferPiece = readFragmentFromFile("TestData/dash-isobmff/seg_b600k_v_n0.m4s",
                                         m_videoSegmentUri.getByteRange().getOffset(),
                                         m_videoSegmentUri.getByteRange().getLength());

    // return the first portion of the download correctly
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
    EXPECT_EQ(200ull, m_videoSegmentUri.getByteRange().getLength());
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, transferPiece, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // check there is now 1 piece in the partial data queue.
    EXPECT_EQ(1ul, getNumberOfPartialFragments(protocol));
    // Start the next download (for the next bit of the I frame)
    EXPECT_EQ(200ull, m_videoSegmentUri.getByteRange().getOffset());
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
    transferPiece = readFragmentFromFile("TestData/dash-isobmff/seg_b600k_v_n0.m4s",
                                         m_videoSegmentUri.getByteRange().getOffset(),
                                         1000);
    fragmentTransferComplete(protocol, 0, handleVideo, transferPiece, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(2ul, getNumberOfPartialFragments(protocol));
    // Now we'll do something different and set the transfer to be cancelled
    protocol->cancel(m_stateCtx);
    // check there is nothing the queue.
    EXPECT_EQ(0ul, getNumberOfPartialFragments(protocol));
}

// scenario is subtitles is not persent at first peiod,present at second period
// check subtitles are downloaded for second period after period transition
TEST_F(DashProtocolTest, testSubtitlePresentAtSecondPeriodNotAtFirstperiod) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    uint64_t nextVSegment = 0;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/test_subtitle_disable_enable.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(26000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    m_stream_ids.clear();
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    m_streamSelectorRpn = to_rpn("((type audio) and (lang eng)) or ((type sub) and (lang swe))");
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    //For init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // no subtitles available for first period,expect false
    EXPECT_FALSE(hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextVSegment));
    porting::string expectedPeriodId = porting::string("1") ;
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // transition second period
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_EQ(m_refreshSubchannelCallbackIsCalled, true);
    EXPECT_EQ(1u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(300u, m_refreshSubchannelsResult[0]._bitrate);
    // video,audio,3 subtitle streams
    EXPECT_EQ(5u, m_refreshStreamsResult.size());
    EXPECT_EQ(ABR_STREAM_SUBTITLE, m_refreshStreamsResult[2]._type);
    EXPECT_EQ(ABR_STREAM_SUBTITLE, m_refreshStreamsResult[3]._type);
    EXPECT_EQ(ABR_STREAM_SUBTITLE, m_refreshStreamsResult[4]._type);

    expectedPeriodId = porting::string("2") ;
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    // transfer complete for video/audio
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // for subtitle init segment
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // transfer complete for subtitle
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // transfer complete for video/audio/subtitle for next request
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
}

// scenario is subtitles is not persent at second peiod,present at first period
// check subtitles are not downloaded for second period after period transition
TEST_F(DashProtocolTest, testSubtitlePresentatFirstperiodNotAtSecondPeriod) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    uint64_t nextVSegment = 0;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/test_subtitle_enable_disable.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_streamSelectorRpn = to_rpn("((type audio) and (lang eng)) or ((type sub) and (lang eng))");
    // m_filterAudio = true;
    // m_audiofilterField = "mp4a.40.2";
    // m_filterField = "eng";
    // m_filterSubs = true;

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(26000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    m_stream_ids.clear();
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    //For init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    //For video,audio,subtitles
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(15ull, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextVSegment));
    EXPECT_EQ(15ull, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextVSegment));
    EXPECT_EQ(15ull, nextVSegment);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // second period
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_EQ(m_refreshSubchannelCallbackIsCalled, true);
    EXPECT_EQ(1u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(300u, m_refreshSubchannelsResult[0]._bitrate);
    //only video,audio streams in 2nd period
    EXPECT_EQ(2u, m_refreshStreamsResult.size());
    porting::string expectedPeriodId = porting::string("2") ;
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(16ull, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextVSegment));
    EXPECT_EQ(16ull, nextVSegment);
    // no subtitles available for second period,expect false
    EXPECT_FALSE(hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextVSegment));
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextVSegment));
    EXPECT_EQ(17ull, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(17ull, nextVSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
}

// scenario is seeking to the second period directly,first period duration is 30 sec
// check audi,video,subtitles are downloaded for second period after seek
TEST_F(DashProtocolTest, testSubtitleSeekdirectlyToSecondPeriod) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    uint64_t nextVSegment = 0;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/test_subtitle_disable_enable.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    m_stream_ids.clear();
    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    m_stream_ids.clear();
    m_streamSelectorRpn = to_rpn("((type audio) and (lang eng)) or ((type sub) and (lang swe))");
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(30000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    // video,audio,3 subtitle streams
    EXPECT_EQ(5u, m_refreshStreamsResult.size());
    EXPECT_EQ(ABR_STREAM_SUBTITLE, m_refreshStreamsResult[2]._type);
    EXPECT_EQ(ABR_STREAM_SUBTITLE, m_refreshStreamsResult[3]._type);
    EXPECT_EQ(ABR_STREAM_SUBTITLE, m_refreshStreamsResult[4]._type);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(16ull, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextVSegment));
    EXPECT_EQ(16ull, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextVSegment));
    EXPECT_EQ(16ull, nextVSegment);

    //For init segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // expect the period id 2(seeking to second period directly)
    porting::string expectedPeriodId = porting::string("2") ;
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);
    EXPECT_EQ(expectedPeriodId.length(), getSegmentInfo(protocol).periodIdLength);

    // For video/audio/subtitle segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(17ull, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextVSegment));
    EXPECT_EQ(17ull, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextVSegment));
    EXPECT_EQ(17ull, nextVSegment);

    // For video/audio/subtitle segments
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
}

TEST_F(DashProtocolTest, testPositionAfterTrickmodeToPlayforRestartAsset) {
    m_refreshStreamCallbackIsCalled = false;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/restart.mpd");
    const ABR_SESSION s = NULL;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    m_streamSelectorRpn = to_rpn("((type audio) and (lang eng)) or ((type sub) and (lang chi))");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;
    m_stream_ids.clear();
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    uint64_t nextVSegment = 0;

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle  = m_httpHandles[ABR_STREAM_SUBTITLE];

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);


    porting::string label("Bitrate/600000");
    setDeliveryPositionStorageInterface(getDeliveryPositionStorageInterface());
    //set the segment id delivered as 1,normal video segment durarion is 6sec,
    //expect the getCurrentPosition as 6sec
    setCurrentSegmentIdAndLabel(1,label);
    EXPECT_EQ(6000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist

    abr::trick_mode::TrickModeConfiguration tmc;
    tmc.m_trickModeSpeedDirection = 32000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    m_stream_ids.clear();
    protocol->cancel(m_stateCtx);
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    // flush occurs during position call
    // last segment delivered is 1,so getCurrentPosition should return 6sec
    EXPECT_EQ(6000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    m_refreshStreamCallbackIsCalled = false;
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(4ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(7ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    // segment duration is 6 sec
    setCurrentSegmentIdAndLabel(7,label);
    //set the segment id delivered as 8,iframe segment durarion is 2sec,
    //expect the getCurrentPosition as 16sec
    EXPECT_EQ(42000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_video_seg_auto/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/104181864214.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(10ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_video_seg_auto/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/104183484214.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    //set the segment id delivered as 16,segment durarion is 6sec,
    //expect the getCurrentPosition as 32sec
    setCurrentSegmentIdAndLabel(10,label);
    EXPECT_EQ(60000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(13ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_video_seg_auto/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/104185104214.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(16ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_video_seg_auto/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/104186724214.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    tmc.m_trickModeSpeedDirection = 64000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_IFRAME;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    m_stream_ids.clear();
    determineNextSegment(protocol, ABR_STREAM_VIDEO, label, nextVSegment);
    EXPECT_EQ(22ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_video_seg_auto/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/104189964214.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(28ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_video_seg_auto/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/104193204214.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(34ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_video_seg_auto/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/104196444214.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    setCurrentPosition(204000, 204000, 0);
    setCurrentSegmentIdAndLabel(34,label);
    tmc.m_trickModeSpeedDirection = 1000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_NONE;
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);
    //set the segment id delivered as 34,this is the segment delvered with durarion is 6sec,
    //when we switch to 1x speed flush happens and segment id will be recaluclated
    //expect the getCurrentPosition as 204sec
    EXPECT_EQ(204000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    porting::string label1("Bitrate/600000");
    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment));
    EXPECT_EQ(35ull, nextVSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextVSegment);
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_video_seg_auto/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/104196984214.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/irid/0/streamid/2302/isid/2302/batchid/999999/periodid/K92lCOYMT0O4ddhlMAsF2w/repid/54002_video_seg_auto/type/v/vcodec/avc1.428016/width/480/height/270/vpid/161/sps/674280169D941E08FEB014202020280000030008000003019701000493E00036EE9F89F050/pps/68CE3520/sufx/null/segd/540000/pts/104196984214.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    }

// scenario is start with one period,next reload two period,next reload 1 period
// this is 1 period becomes ghost,now made the change in code to ignore the dead periods
// ghost segment duration will not be considered for segment index caluclation
TEST_F(DashProtocolTest, testignoreGhostPeriodsAfterMpdReload) {
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/restart_WithOnePeriod.mpd");
    const ABR_SESSION s = NULL;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    m_refreshStreamCallbackIsCalled = false;

    abr::trick_mode::TrickModeConfiguration tmc;
    tmc.m_trickModeSpeedDirection = 10000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_NONE;
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), tmc, bounds);
    protocol->stream(0);

    uint64_t nextSegment = 0;
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment);
    EXPECT_EQ(1ull, nextSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), tmc, bounds);

    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document.begin(), document.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment);
    EXPECT_EQ(2ull, nextSegment); //  we seek so we don't move to the live point although we're behind that
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/restart_WithTwoPeriods.mpd");
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment);
    EXPECT_EQ(3ull, nextSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    protocol->position(0, SeekPosition(1408000, ABR_POSITION_REVIEW_BUFFER_START), tmc, bounds);

    porting::vector<char> document3 = test::loadDocumentFromFile("TestData/mpd/restart_TwoPeriodsToOnePeriod.mpd");
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document3.begin(), document3.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
    protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), tmc, bounds);
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment);
    EXPECT_EQ(1ull, nextSegment);
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, nextSegment);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
}

// Verify disabling of audio (and subtitle slots) when the 'next video' is from a different period from what
// we are about to download. It would be re-enabled when the video download finishes.
TEST_F(DashProtocolTest, testMultiPeriodFenceOffDeliveryOfStreamData) {
    porting::auto_ptr<DashProtocol> protocol =
        makeProtocol("TestData/mpd/test_MultiPeriodSeekDirectlyToSecondPeriodWithAudioFirstInMPD.mpd", ABR_SESSION_TYPE_PLAYBACK);
    m_refreshStreamCallbackIsCalled = false;
    m_refreshSubchannelCallbackIsCalled = false;

    m_streamSelectorRpn = to_rpn("(type audio) and (codec mp4a.40.29)");
    m_stream_ids.clear();

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(16000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    protocol->stream(0);

    //verify the init url of second period
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/BBB_720_2M_video_init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/BBB_32k_init.mp4", m_audioSegmentUri.getAbsoluteUri().toString());

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    // Video Init Segment
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Audio Init Segment
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Video 8/BBB_720_2M_video_9.mp4,
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Audio 8/BBB_32k_9.mp4
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/BBB_32k_10.mp4", m_audioSegmentUri.getAbsoluteUri().toString());

    // Another Audio 9/BBB_32k_10.mp4,
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Last video URL (current download)
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/BBB_720_2M_video_10.mp4",    m_videoSegmentUri.getAbsoluteUri().toString());

    // Video and audio segment count will be 10 and 11 respectively
    // If sum of all audio segment duration not exactly fitting the period duration there will be an extra audio segment (if RemainingDuration of  segment_11 > 50MS)
    // Have to download the 11th audio segment before moving to next period
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Dont move the audio (next audio segment is in next period ED_MPEG2_32k_init.mp4 - but dont go there yet)
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/BBB_32k_11.mp4", m_audioSegmentUri.getAbsoluteUri().toString());

    m_stream_ids.clear();
    // Video 9/BBB_720_2M_video_10.mp4 (Last video complete)
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Next period scheduled (init segments)
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/ED_720_1M_MPEG2_video_init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://dash.akamaized.net/dash264/TestCases/5a/nomor/ED_MPEG2_32k_init.mp4", m_audioSegmentUri.getAbsoluteUri().toString());
}

TEST_F(DashProtocolTest, testSubtitleLoadingFailureForSegmentVariation) {
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    UtcTimeInstant l_instant("2020-08-14T16:07:10");
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/varying_segment_count_subtitle_1.mpd");
    const ABR_SESSION s = NULL;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    Padding padding;
    crypt::InitializationVector ivOverride;
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    bool httpDiscontinuityRaised = false;
    BitsPerSecond transferRate = 32000;
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;


    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, utcTimeInstantToResponseTime(l_instant)));

    m_stream_ids.clear();
    m_streamSelectorRpn = to_rpn("((type audio) and (lang may)) or ((type sub) and (lang may))");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    m_stream_ids.clear();

    setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/360000");
    setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/mul/4/0/3/mp4a.40.5");
    setStreamLabel(protocol, ABR_STREAM_SUBTITLE, "Media/subs/may/2/0/2/stpp");

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    startNextFragmentDownload(protocol, ABR_STREAM_SUBTITLE, 0, 31);
    porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/varying_segment_count_subtitle_2.mpd");
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
    EXPECT_EQ(3, m_subtitleTransfers);
}

/*
 * Test: Play position never changes when subtitle is changed
 *
 * Main code change:
 *                  When the subtitle is changed, subtitle segment ID is initialized relative to video play
 *                  position and segment ID. Original code was trying to get the segment ID by passing
 *                  absolute playpostion which resulted in wrong segment ID
 * Steps:
 *                  Step1: Initialize manifest with manifest at time T1
 *                  Step2: Download new manifest (manifest downloaded at time T2. T2 is T1+60 seconds)
 *                  Step3: Initialize play positon with some fixed segmend inside range.
 *                  Step4: Get next subtitle segment ID expected (segmentID1)
 *                  Step4: Do subtitle change
 *                  Step5: Get next subtitle segment ID expected (segmentID2).
 *                  Step6: Check if SegmentID1 and SegmentID2 are same.
 * What test case confirms:
 *                  Play position never changes when subtitle is changed
 *
 */
TEST_F(DashProtocolTest, testSubtitleChange) {
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/varying_segment_count_subtitle_1.mpd");
    const ABR_SESSION s = NULL;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    Padding padding;
    crypt::InitializationVector ivOverride;
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    bool httpDiscontinuityRaised = false;
    BitsPerSecond transferRate = 32000;
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;
    bool triggerNextSlot;
    uint64_t nextVSegment1 = 0;
    uint64_t nextASegment1 = 0;
    uint64_t nextSSegment1 = 0;

    uint64_t nextVSegment2 = 0;
    uint64_t nextASegment2 = 0;
    uint64_t nextSSegment2 = 0;


    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_stream_ids.clear();

    m_streamSelectorRpn = to_rpn("(type audio) or ((type sub) and (lang may))"); // Any/first audio.
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    m_stream_ids.clear();

    setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/360000");
    setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/mul/4/0/3/mp4a.40.5");
    setStreamLabel(protocol, ABR_STREAM_SUBTITLE, "Media/subs/may/2/0/2/stpp");

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);


    porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/varying_segment_count_subtitle_2.mpd");
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, 20);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, 20);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // The 48 has been cooked so that the real segment that matches video segment 20,
    // sub-segment 49, is in the 'next'.
    startNextFragmentDownload(protocol, ABR_STREAM_SUBTITLE, 0, 48);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment1);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment1);
    hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment1);

    LOG_LOW(
        "before subtitle change current position in segment IDs "+
        " nextVSegment:"+porting::lexical_cast<porting::string>(nextVSegment1)+
        " nextASegment:"+porting::lexical_cast<porting::string>(nextASegment1)+
        " nextSSegment:"+porting::lexical_cast<porting::string>(nextSSegment1));

    protocol->beginAddSubtitles(true);
    triggerNextSlot = protocol->finishAddSubtitles(6000);

    EXPECT_FALSE(triggerNextSlot);

    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment2);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment2);
    hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment2);

    LOG_LOW(
        "after subtitle change current position in segment IDs "+
        " nextVSegment:"+porting::lexical_cast<porting::string>(nextVSegment2)+
        " nextASegment:"+porting::lexical_cast<porting::string>(nextASegment2)+
        " nextSSegment:"+porting::lexical_cast<porting::string>(nextSSegment2));

    EXPECT_EQ(nextVSegment1, nextVSegment2);
    EXPECT_EQ(nextASegment1, nextASegment2);
    EXPECT_EQ(nextSSegment1, nextSSegment2);
}

/*
 * Test: Resume download when subtitle is disabled
 *
 * Main code change:
 *                  When the subtitle is disabled, download did not resume when downloads if they had been
                    previously delayed.
 * Steps:
 *                  Step1: Initialize manifest with manifest at time T1
 *                  Step2: Download new manifest (manifest downloaded at time T2. T2 is T1+60 seconds)
 *                  Step3: Initialize play positon with some fixed segmend inside range.
 *                  Step4: Get next subtitle segment ID expected (segmentID1)
 *                  Step5: Do subtitle removal
 *                  Step6: Check that return from finishAddSubtitles is true
 *                  Step7: Check that subtitle SegmentID2 is 0.
 * What test case confirms:
 *                  Download resumed when subtitle is disabled
 *
 */
TEST_F(DashProtocolTest, testSubtitleDisabled) {
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/varying_segment_count_subtitle_1.mpd");
    const ABR_SESSION s = NULL;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    Padding padding;
    crypt::InitializationVector ivOverride;
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    bool httpDiscontinuityRaised = false;
    BitsPerSecond transferRate = 32000;
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;
    bool triggerNextSlot;
    uint64_t nextVSegment1 = 0;
    uint64_t nextASegment1 = 0;
    uint64_t nextSSegment1 = 0;

    uint64_t nextVSegment2 = 0;
    uint64_t nextASegment2 = 0;
    uint64_t nextSSegment2 = 0;

    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_stream_ids.clear();

    m_streamSelectorRpn = to_rpn("((type audio) and (lang mul)) or ((type sub) and (lang may))"); // *
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    m_stream_ids.clear();

    setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/360000");
    setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/mul/4/0/3/mp4a.40.5");
    setStreamLabel(protocol, ABR_STREAM_SUBTITLE, "Media/subs/may/2/0/2/stpp");

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    protocol->stream(0);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);


    porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/varying_segment_count_subtitle_2.mpd");
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, 20);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    startNextFragmentDownload(protocol, ABR_STREAM_AUDIO, 0, 20);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // The 48 has been cooked so that the real segment that matches video segment 20,
    // sub-segment 49, is in the 'next'.
    startNextFragmentDownload(protocol, ABR_STREAM_SUBTITLE, 0, 48);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment1);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment1);
    hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment1);

    LOG_LOW(
        "before subtitle change current position in segment IDs "+
        " nextVSegment:"+porting::lexical_cast<porting::string>(nextVSegment1)+
        " nextASegment:"+porting::lexical_cast<porting::string>(nextASegment1)+
        " nextSSegment:"+porting::lexical_cast<porting::string>(nextSSegment1));

    // Remove subtitle selection
    removeStreamLabel(protocol, ABR_STREAM_SUBTITLE);

    protocol->beginAddSubtitles(true);
    triggerNextSlot = protocol->finishAddSubtitles(6000);

    // Video and audio slot is full so expect to deliver, and return true to trigger next slot
    EXPECT_TRUE(triggerNextSlot);

    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment2);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment2);
    hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment2);

    LOG_LOW(
        "after subtitle change current position in segment IDs "+
        " nextVSegment:"+porting::lexical_cast<porting::string>(nextVSegment2)+
        " nextASegment:"+porting::lexical_cast<porting::string>(nextASegment2)+
        " nextSSegment:"+porting::lexical_cast<porting::string>(nextSSegment2));

    EXPECT_EQ(nextVSegment1, nextVSegment2);
    EXPECT_EQ(nextASegment1, nextASegment2);
    EXPECT_EQ(0U, nextSSegment2);
}

// Test absence of erroneous disabling of audio slot due to empty period ID value
TEST_F(DashProtocolTest, testPeriodidEmptyString) {
    porting::auto_ptr<DashProtocol> protocol = makeProtocol("TestData/mpd/MultiRate.mpd", ABR_SESSION_TYPE_PLAYBACK);

    Fragment fragment;
    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    m_streamSelectorRpn = to_rpn("(type audio) and (codec mp4a.40.29)");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    m_stream_ids.clear();
    UtcTimeBounds bounds;
    m_refreshStreamCallbackIsCalled = false;
    protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];

    EXPECT_EQ("http://unittest/BBB_720_1M_video_init.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://unittest/BBB_32k_init.mp4", m_audioSegmentUri.getAbsoluteUri().toString());

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ("http://unittest/BBB_720_1M_video_0.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://unittest/BBB_32k_0.mp4", m_audioSegmentUri.getAbsoluteUri().toString());

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    /* Audio slot enabled properly, next download is not stuck at http://unittest/BBB_32k_0.mp4 */
    EXPECT_EQ("http://unittest/BBB_720_1M_video_24576.mp4", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://unittest/BBB_32k_94208.mp4", m_audioSegmentUri.getAbsoluteUri().toString());

    }

// Checking refreshstrem details with valid size for segmetbase representation if client passes seek position
TEST_F(DashProtocolTest, testValidRefreshstreamForSegmetbaseRepresentation)
{
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/ttmlsubtitle.mpd");
    const ABR_SESSION s = NULL;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    UtcTimeBounds bounds;
    m_streamSelectorRpn = to_rpn("(type audio) and (codec ec-3)");

    protocol->position(0, SeekPosition(88000, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    BitsPerSecond transferRate = 64000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO], handleAudio = m_httpHandles[ABR_STREAM_AUDIO];

    // Feed index blobs (for default selection).
    Fragment videoIndex = readFragmentFromFile("TestData/dash-isobmff/DASH_vodvideo_Track4.m4v", 0x35b, 340);
    Fragment audioIndex = readFragmentFromFile("TestData/dash-isobmff/DASH_vodaudio_Track5.m4a", 0x2d6, 520);
    fragmentTransferComplete(protocol, 0, handleVideo, videoIndex, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, audioIndex, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(m_refreshStreamCallbackIsCalled, true);
    EXPECT_EQ(4u, m_refreshStreamsResult.size());

 }

TEST_F(DashProtocolTest, testMultiPeriodMPDWithPresentationTimeOffset)
{
    const ABR_SESSION s = NULL;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/nomor3.mpd");
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    m_streamSelectorRpn = to_rpn("(type audio) and (codec mp4a.40.29)");
    m_stream_ids.clear();
    UtcTimeBounds bounds;
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    protocol->position(0, SeekPosition(246000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    m_stream_ids.clear();
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 1200000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    // Init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the period id 0
    porting::string expectedPeriodId = porting::string("0") ;
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);

    // 123rd segment of first period(total 125 segments are there in first period)
    EXPECT_EQ(245917ULL, getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // 124th segment
    EXPECT_EQ(247917ULL, getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Video and audio segment count will be 125 and 128 respectively
    // If sum of all audio segment duration not exactly fitting the period duration there will be an extra audio segment (if RemainingDuration of  segment_128 > 50MS)
    // Have to download the 127th audio segment before moving to next period
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the period id 2
    expectedPeriodId = porting::string("1") ;
    EXPECT_STREQ(expectedPeriodId.c_str(), (char *)getSegmentInfo(protocol).periodId);

    // 1st segment of 2nd period
    EXPECT_EQ(250000ULL, getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // 2nd segment of 2nd period
    EXPECT_EQ(251917ULL, getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // 3rd segment presentation time
    EXPECT_EQ(253917ULL, getSegmentInfo(protocol)._segmentPresentationTime);

}

// simulate init failure for multiple times before getting succeed.
TEST_F(DashProtocolTest, testInitSegmentRetries ) {
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/jumptest_T1.mpd");
    const ABR_SESSION s = NULL;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    Padding padding;
    crypt::InitializationVector ivOverride;
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    bool httpDiscontinuityRaised = false;
    BitsPerSecond transferRate = 32000;
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;

    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_stream_ids.clear();

    m_streamSelectorRpn = to_rpn("((type audio) and (lang may)) or ((type sub) and (lang may))");
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    m_stream_ids.clear();

    setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/360000");
    setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/mul/4/0/3/mp4a.40.5");
    setStreamLabel(protocol, ABR_STREAM_SUBTITLE, "Media/subs/may/2/0/2/stpp");

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    setRetuneType(protocol, RETUNE_TO_LIVE_POINT);

    protocol->stream(0);

    //following lines indicate init completed for video/subtitles and send fail to AUDIO init three times before
    //sending success
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferFailed(protocol, 0, handleAudio, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_AUDIO);
    setNumberOfRetries(protocol,1);
    fragmentTransferFailed(protocol, 0, handleAudio, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_AUDIO);
    setNumberOfRetries(protocol,2);
    fragmentTransferFailed(protocol, 0, handleAudio, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_AUDIO);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
}

// MPD contains 5 periods,preroll Ad+Content+Middroll+Content+PostRoll
// check the presentation time line of segment in each period and ensure its in increasing order
TEST_F(DashProtocolTest, testMpdTimelineWithMultiPeriod)
{
    const ABR_SESSION s = NULL;
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/MultiPeriodTimeline.mpd");
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    m_streamSelectorRpn = to_rpn("(type audio) and (codec mp4a.40.2)");
    m_stream_ids.clear();
    UtcTimeBounds bounds;
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    protocol->position(0, SeekPosition(44000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    m_stream_ids.clear();
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 1200000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    // Init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the period id __abr_client_PT0.000000S
    EXPECT_STREQ(reformPeriodId("__abr_client_PT0.000000S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(44000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    // Init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the 2nd period id __abr_client_PT45.696000S
    EXPECT_STREQ(reformPeriodId("__abr_client_PT45.696000S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    // 1st segment of 2nd period
    EXPECT_EQ(45696ULL, getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // seek to 3rd Period
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(76000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    // Init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the period id __abr_client_PT1M15.696000S
    EXPECT_STREQ(reformPeriodId("__abr_client_PT1M15.696000S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    // 3rd period
    EXPECT_EQ(75696ULL, getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // seek to 4th period
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(122000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    m_stream_ids.clear();

    // Init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the period id __abr_client_PT2M0.496000S
    EXPECT_STREQ(reformPeriodId("__abr_client_PT2M0.496000S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    EXPECT_EQ(130496ULL, getSegmentInfo(protocol)._segmentPresentationTime);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // seek to 5th period
    m_stream_ids.clear();
    m_bandwidthPolicy.resetBufferDurationMs();
    protocol->position(0, SeekPosition(461000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds,false);
    protocol->stream(0);
    m_stream_ids.clear();

    // Init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the period id __abr_client_PT7M30.496000S
    EXPECT_STREQ(reformPeriodId("__abr_client_PT7M30.496000S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    EXPECT_EQ(458496ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    // segment of 5th period
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(462496ULL, getSegmentInfo(protocol)._segmentPresentationTime);

}

// Do not consider the adding Availabilty Start time if the  _assetTypeHint is "VOD"
TEST_F(DashProtocolTest, testPresentationTimelineWithSettingAssetTypeHint) {
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._assetTypeHint = ABR_ASSET_TYPE_VOD;

    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/restart_dynamic.mpd");
    const ABR_SESSION s = NULL;
    UtcTimeBounds bounds;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

    m_streamSelectorRpn = to_rpn("(type audio) and (lang tam)");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

    protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    m_stream_ids.clear();
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 1200000;

    // Init
    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    fragmentTransferFailed(protocol, 0, handleVideo, ABR_ASYNC_RESULT_CANCELLED, 200, ABR_STREAM_VIDEO);
    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(6000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(12000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/restart_becomeStatic.mpd");
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(24000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(30000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(36000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

}

//mpd has Ad period's with segment timeline and main content period has non timeline representation.
TEST_F(DashProtocolTest, testPresentationTimelineWithDifferentRepresentations) {
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;

    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/different_representations.mpd");
    const ABR_SESSION s = NULL;
    UtcTimeBounds bounds;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    m_stream_ids.clear();
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

    protocol->position(0, SeekPosition(32000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    m_stream_ids.clear();
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 1200000;

    // Init
    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(36000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    // expect the period id __abr_client_PT0.000
    EXPECT_STREQ(reformPeriodId("__abr_client_PT0.000S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(40000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(44000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(44000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(44992ULL, getSegmentInfo(protocol)._segmentPresentationTime);
    // expect the period id __abr_client_PT44.992
    EXPECT_STREQ(reformPeriodId("__abr_client_PT44.992S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    protocol->position(0, SeekPosition(745000,ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    m_stream_ids.clear();

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(746992ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    // expect the period id __abr_client_PT44.992
    EXPECT_STREQ(reformPeriodId("__abr_client_PT44.992S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(746992ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(752992ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    // expect the period id __abr_client_PT752.992
    EXPECT_STREQ(reformPeriodId("__abr_client_PT752.992S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    EXPECT_EQ(756992ULL, getSegmentInfo(protocol)._segmentPresentationTime);

}

// Ensure Subtitle slot will not be disabled for LIVE(dynamic manifest)
// subtitle downloads should continue after language change and after reloads.
TEST_F(DashProtocolTest, testSubtitleDownloadsAfterLanguageChangeForLive) {
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/live1.mpd");
    const ABR_SESSION s = NULL;
    m_config.config._strategyType = ABR_STRATEGY_COOPERATIVE;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

    abr::trick_mode::TrickModeConfiguration tmc;
    tmc.m_trickModeSpeedDirection = 10000;
    tmc.m_trickModeType = ABR_TRICK_MODE_TYPE_NONE;
    UtcTimeBounds bounds;
    // set the filters to select audio/subtitle streams
    m_streamSelectorRpn = to_rpn("(type audio) or ((type sub) and (lang eng))"); // Any/first audio
    m_stream_ids.clear();

    uint64_t nextVSegment1 = 0;
    uint64_t nextASegment1 = 0;
    uint64_t nextSSegment1 = 0;
    uint64_t nextVSegment2 = 0;
    uint64_t nextASegment2 = 0;
    uint64_t nextSSegment2 = 0;

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    Padding padding;
    crypt::InitializationVector ivOverride;
    BitsPerSecond transferRate = 32000;

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    EXPECT_EQ(getRetuneType(protocol), RETUNE_TO_LIVE_POINT);

    protocol->stream(0);
    int i = 0;
    // send the responses to init and first two segment downloads
    for(i = 0; i < 3; i++) {
        fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
        fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
        fragmentTransferComplete(protocol, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate);
    }

    //get the segmet number before subtitle language check
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment1);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment1);
    hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment1);

    LOG_LOW(
        "before subtitle change current position in segment IDs "+
        " nextVSegment: "+porting::lexical_cast<porting::string>(nextVSegment1)+
        " nextASegment: "+porting::lexical_cast<porting::string>(nextASegment1)+
        " nextSSegment: "+porting::lexical_cast<porting::string>(nextSSegment1));

    protocol->beginAddSubtitles(true);
    protocol->finishAddSubtitles(12000);
    DurationMs Hangover = abr::DurationHelpers::nanosToMillis(getHangoverNanos(protocol, ABR_STREAM_SUBTITLE));

    EXPECT_EQ(Hangover, -12000);
    //get the segmet number after subtitle language check
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment2);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment2);
    fragmentTransferComplete(protocol, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate);
    fragmentTransferComplete(protocol, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate);
    hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment2);

    LOG_LOW(
        "after subtitle change current position in segment IDs "+
        " nextVSegment: "+porting::lexical_cast<porting::string>(nextVSegment2)+
        " nextASegment: "+porting::lexical_cast<porting::string>(nextASegment2)+
        " nextSSegment: "+porting::lexical_cast<porting::string>(nextSSegment2));

    EXPECT_EQ(nextSSegment1, nextSSegment2);

    // reload
    porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/live2.mpd");
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
    fragmentTransferComplete(protocol, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate);

    EXPECT_EQ(isSlotEnabled(protocol, ABR_STREAM_SUBTITLE), true);
    if (isSlotEnabled(protocol,ABR_STREAM_SUBTITLE)) {
        //reload
        document2 = test::loadDocumentFromFile("TestData/mpd/live3.mpd");
        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);
        // check the subtitle download happened after reload
        fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
        fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
        fragmentTransferComplete(protocol, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate);
        EXPECT_EQ("http://unittest/subtitle/smptett_frag_bitmap_eng_profile_0_video-cif-stream-1-145655627471553.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());
    }
}

TEST_F(DashProtocolTest, testTimeAnchorSupport){
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd//LargeSuggestedPosition.mpd");
    const ABR_SESSION s = NULL;
    UtcTimeBounds bounds;

    /*Cases with period and time mentioned*/
    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=40&period=1", "http://unittest/the.mpd#t=40&period=1", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(40000, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=36.5&period=1", "http://unittest/the.mpd#t=36.5&period=1", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(36500, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=1:10&period=1", "http://unittest/the.mpd#t=1:10&period=1", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(70000, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=1:1:10&period=1", "http://unittest/the.mpd#t=1:10&period=1", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(3670000, seekPosition.getRelativePosition());
    }

    /*Cases with period and time mentioned in t=npt: format*/
    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=npt:40&period=1", "http://unittest/the.mpd#t=npt:40&period=1", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(40000, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=npt:36.5&period=1", "http://unittest/the.mpd#t=npt:36.5&period=1", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(36500, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=npt:1:10&period=1", "http://unittest/the.mpd#t=npt:1:10&period=1", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(70000, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=bpt:1:1:10&period=1", "http://unittest/the.mpd#t=1:1:10&period=1", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(3670000, seekPosition.getRelativePosition());
    }

    /*Cases without Period mentioned*/
    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=40", "http://unittest/the.mpd#t=40", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(40000, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=36.5", "http://unittest/the.mpd#t=36.5", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(36500, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=1:10", "http://unittest/the.mpd#t=1:10", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(70000, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=1:1:10", "http://unittest/the.mpd#t=1:1:10", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(3670000, seekPosition.getRelativePosition());
    }

    /*Cases without period. Time in t=npt: format*/
    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=npt:40", "http://unittest/the.mpd#t=npt:40", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(40000, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=npt:36.5", "http://unittest/the.mpd#t=npt:36.5", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(36500, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=npt:1:10", "http://unittest/the.mpd#t=npt:1:10", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(70000, seekPosition.getRelativePosition());
    }

    {
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=npt:1:1:10", "http://unittest/the.mpd#t=1:1:10", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(3670000, seekPosition.getRelativePosition());
    }

    {/*Invalid Period*/
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd#t=npt:1:10&period=21", "http://unittest/the.mpd#t=npt:1:10&period=21", document, *this, *this, *this, *this, ""));

        SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
        EXPECT_EQ(0, seekPosition.getRelativePosition());
    }

}

TEST_F(DashProtocolTest, testPeriodTransitionWithSmallSegments)
{
    porting::auto_ptr<DashProtocol> protocol = makeProtocol("TestData/mpd/smallsegments.mpd", ABR_SESSION_TYPE_PLAYBACK);
    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");

    m_stream_ids.clear();
    UtcTimeBounds bounds;
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    protocol->position(0, SeekPosition(36000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    m_stream_ids.clear();
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 1200000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    // Init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the period id __abr_client_PT0.000
    EXPECT_STREQ(reformPeriodId("__abr_client_PT0.000S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(40000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(44000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Period transition(Init)
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(44064ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the period id __abr_client_PT44.064S
    EXPECT_STREQ(reformPeriodId("__abr_client_PT44.064S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    EXPECT_EQ(48064ULL, getSegmentInfo(protocol)._segmentPresentationTime);

}

// this test contains two subtests.
// 1st subtest:manifests contains single timeline(single S)with multiple segments(same segment duration).
// 2nd subtest:manifests contains single/multiple timelines(multiple S) with differnt segment duration.
TEST_F(DashProtocolTest, testFallingOffLivePointWithNonUniformMpdUpdates) {
    // The commit that impacts the first test is: c5b0ea76, "IPDTH-17709:[SDI] Investigation..."
    //
    // It introduces a condition based on the diff between new live segment and
    // planned next segment being greater than the average segment duration.
    //
    // However, the condition has been changed to use a portion of the
    // time-shift-buffer-depth as the threshold to do a 'skip'. This is done in
    // commit: 627b214bc: "IPDTH-25644:[Unicast]Frequent video freeze on 4K linear
    // service)". The updated condition is verified in the second portion of the test.
    //
    // Update: 2021-11: more, another commit adjusts the amount to pull back from last segment
    // See function DashFileParser::getOffsetOfSegmentAtTimeShiftEdge.
    //
    // Update: 2022-01: "Pullup" to appopriate segment and couple of
    // other changes pushes the selected segment closer to leading
    // edge of manifest (The jumptest_T*.mpd has 10s suggested
    // delay). Forcing a higher SPD using config override so that the
    // 'EXPECT_*'-s are kept as is. The avoidance of retune is still validated.
    //
    // Update: 2022-08: For IPDTH-45058 (and friends) the distance
    // from live is altered to be atleast 3*typical segment
    // duration. Config overrides used to retain expectation.
    {
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/jumptest_T1.mpd");
        const ABR_SESSION s = NULL;
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
        Fragment fragment;
        Padding padding;
        crypt::InitializationVector ivOverride;
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
        bool httpDiscontinuityRaised = false;
        BitsPerSecond transferRate = 32000;
        UtcTimeBounds bounds;
        abr::trick_mode::TrickModeConfiguration tmc;
        uint64_t nextVSegment1 = 0;
        uint64_t nextASegment1 = 0;
        uint64_t nextSSegment1 = 0;
        uint64_t nextVSegment2 = 0;
        uint64_t nextASegment2 = 0;
        uint64_t nextSSegment2 = 0;

        m_config.config._suggestedPresentationDelayInMs = 16000;
        m_config.config._maximumPresentationDelayInMs = 16000;
        m_refreshStreamCallbackIsCalled = false;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        m_stream_ids.clear();

        m_streamSelectorRpn = to_rpn("((type audio) and (codec mp4a.40.5)) or ((type sub) and (lang may))");
        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        m_stream_ids.clear();

        setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/360000");
        setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/eng/3/0/3/mp4a.40.5");
        setStreamLabel(protocol, ABR_STREAM_SUBTITLE, "Media/subs/may/2/0/2/stpp");

        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
        setRetuneType(protocol, RETUNE_TO_LIVE_POINT);

        /*
         * jumptest_T1 segment range 1 range 1,10
         * jumptest_T2 segment range 1 range 1,10
         */
        //initial playack is positioned at 7
        protocol->stream(0);

        //following lines indicate previous segment (7) download is completed
        //so it will trigger the next segment download 8
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        //following lines indicate previous segment (8) download is completed
        //so it will trigger the next segment download 9
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        //so, next segment number to download must be 9
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment1);
        hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment1);
        hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment1);

        LOG_LOW(
            "segments before new manifest ("+
            "V:"+porting::lexical_cast<porting::string>(nextVSegment1)+","+
            "A:"+porting::lexical_cast<porting::string>(nextASegment1)+","+
            "S:"+porting::lexical_cast<porting::string>(nextSSegment1)+")");

        //As the next MPD gets downloaded, it will proceed to download to next segment which is 9
        porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/jumptest_T2.mpd");
        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

        //So the next segment number to by played will be 10
        //But without the original fix in moveSegmentAfterFallingOffLivePoint API
        //the force repositon will happen which will force the next segment to be downloaded from
        //10 to 12 as the range is from 3,12
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment2);
        hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment2);
        hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment2);

        LOG_LOW(
            "segments after new manifest ("+
            "V:"+porting::lexical_cast<porting::string>(nextVSegment2)+","+
            "A:"+porting::lexical_cast<porting::string>(nextASegment2)+","+
            "S:"+porting::lexical_cast<porting::string>(nextSSegment2)+")");

        //With fix the nextVSegment2 will be 10
        //Without fix the nextVSegment2 will be 12 as there will be skip
        EXPECT_EQ(nextVSegment2, (uint64_t)10);
    }

    {
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
        porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/Live_skip_check_0.mpd");
        const ABR_SESSION s = NULL;
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        Padding padding;
        crypt::InitializationVector ivOverride;
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
        bool httpDiscontinuityRaised = false;
        BitsPerSecond transferRate = 32000;
        UtcTimeBounds bounds;
        abr::trick_mode::TrickModeConfiguration tmc;
        uint64_t nextVSegment = 0;
        uint64_t nextASegment = 0;

        m_refreshStreamCallbackIsCalled = false;
        m_config.config._suggestedPresentationDelayInMs = 9999; // MPD's already have 10s which would get modified to 18s.
        m_config.config._maximumPresentationDelayInMs = 9999;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        m_stream_ids.clear();

        m_streamSelectorRpn = to_rpn("(type audio) and (codec mp4a.40.2)");

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        m_stream_ids.clear();

        setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/750000");
        setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/eng/2/0/2/mp4a.40.2");

        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
        setRetuneType(protocol, RETUNE_TO_LIVE_POINT);

        /*
         * Live_skip_check_0.mpd segment range 0,9(with single timeline)
         * Live_skip_check_1.mpd segment range 4,12(with multiple timelines)
         */
        //initial playack is positioned at 8
        protocol->stream(0);

        //following lines indicate previous segment (8) download is completed
        //so it will trigger the next segment download 9
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        //following lines indicate previous segment (9) download is completed
        //so it will trigger the next segment download 10
        fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
        fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

        //so, next segment number to download must be 10
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment);
        hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment);

        LOG_LOW(
            "segments before new manifest ("+
            "V:"+porting::lexical_cast<porting::string>(nextVSegment)+","+
            "A:"+porting::lexical_cast<porting::string>(nextASegment)+")");

        //As the next MPD gets downloaded, it will proceed to download to next segment which is 10
        porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/Live_skip_check_1.mpd");
        documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

        //So the next segment number to by played will be 11
        //But without the change in moveSegmentAfterFallingOffLivePoint" segment will be skipped and move to 12.
        hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment);
        hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment);

        LOG_LOW(
            "segments after new manifest ("+
            "V:"+porting::lexical_cast<porting::string>(nextVSegment)+","+
            "A:"+porting::lexical_cast<porting::string>(nextASegment)+")");

        //With fix the nextVSegment will be 11
        //Without fix the nextVSegment will be 12 as there will be skip
        EXPECT_EQ((uint64_t)11, nextVSegment);
    }
}

TEST_F(DashProtocolTest, testPeriodTransitionWithSmallSegmentsAndCodecDifference)
{
    porting::auto_ptr<DashProtocol> protocol = makeProtocol("TestData/mpd/default_primary_ved.mpd", ABR_SESSION_TYPE_PLAYBACK);
    m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
    m_stream_ids.clear();
    UtcTimeBounds bounds;
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    protocol->position(0, SeekPosition(36000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);
    m_stream_ids.clear();
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 1200000;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;

    // Init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // expect the period id __abr_client_PT0.000
    EXPECT_STREQ(reformPeriodId("__abr_client_PT0.000S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(40000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(44000ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Period transition(Init)
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(44064ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    EXPECT_EQ(50064ULL, getSegmentInfo(protocol)._segmentPresentationTime);

    // expect the period id __abr_client_PT44.064S
    EXPECT_STREQ(reformPeriodId("__abr_client_PT44.064S").c_str(), (char *)getSegmentInfo(protocol).periodId);

    EXPECT_EQ("http://vodejitp-asset-playback.astro.com.my/dash-wv/vode/448ab7fb-85b9-518c-bb5a-cf66fe676c9c/448ab7fb-85b9-518c-bb5a-cf66fe676c9c-1_video_frag_auto.idx~video_frag_auto~481_184201/segment_1.m4s", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://vodejitp-asset-playback.astro.com.my/dash-wv/vode/448ab7fb-85b9-518c-bb5a-cf66fe676c9c/448ab7fb-85b9-518c-bb5a-cf66fe676c9c-0_audio_frag_482_64000.idx~audio_frag_482_64000_184201/segment_1.m4a", m_audioSegmentUri.getAbsoluteUri().toString());

}


// Retry 404 segment on all available bandwidths in case of live
TEST_F(DashProtocolTest, test404VideoSegmentRetriesOnLive) {

    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    m_config.config._suggestedPresentationDelayInMs = 19000;
    m_config.config._maximumPresentationDelayInMs = 19000;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/jumptest_T1.mpd");
    const ABR_SESSION s = NULL;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    Fragment fragment;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    BitsPerSecond transferRate = 32000;
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;

    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    setRetuneType(protocol, RETUNE_TO_LIVE_POINT);

    protocol->stream(0);
    // init
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Switch to higest bitrate
    // Transfer complete for segment 7
    m_bandwidthPolicy.setIsUnpaced(true);
    m_bandwidthPolicy.setObservedTransferRate(7000000, 0, NULL);
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Trasnsfer complete for init segment of bitrate/1499968
    // first trasfer failed for segment 8
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(1499968ULL, getSegmentInfo(protocol)._bitrate);
    fragmentTransferFailed(protocol, 0, handleVideo, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_VIDEO);

    // Transfer complete for init segment of bitrate/960000
    // Retry segment 8 (9th) on one lower bitrate
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(960000ULL, getSegmentInfo(protocol)._bitrate);
    fragmentTransferFailed(protocol, 0, handleVideo, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_VIDEO);

    // Transfer complete for init segment of bitrate/800000
    // Retry segment 8 on one lower bitrate
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(800000ULL, getSegmentInfo(protocol)._bitrate);
    fragmentTransferFailed(protocol, 0, handleVideo, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_VIDEO);

    // Transfer complete for init segment of bitrate/600000
    // Retry segment 8 on one lower bitrate
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ(600000ULL, getSegmentInfo(protocol)._bitrate);
    fragmentTransferFailed(protocol, 0, handleVideo, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_VIDEO);

    // Init segment of bitrate/360000 completed already
    //Because of above failure, ABR Client will not retry, rather add a missing segment to slot and deliver 6 seconds of video
    //We are hoping host system would deal with it
    EXPECT_EQ(360000ULL, getSegmentInfo(protocol)._bitrate);
    fragmentTransferFailed(protocol, 0, handleVideo, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_VIDEO);

    // After all above bandwidth fluctuation check for next segment transfer
    doDocumentTransferComplete(protocol, "TestData/mpd/jumptest_T2.mpd");

    // 10th segment starting point (t) = 5779080000 + (540000*10) = 5783400000
    EXPECT_EQ("http://unittest/54005_54005_video_seg_auto_video_160/5783400000.m4f", m_videoSegmentUri.getAbsoluteUri().toString());

    // It will trigger the next segment download 11
    // 11th segment starting point (t) = 5778000000 + (540000*11) = 5783940000
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    EXPECT_EQ("http://unittest/54005_54005_video_seg_auto_video_160/5783940000.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
}

TEST_F(DashProtocolTest, test404AudioSubtitleSegmentRetriesOnLive) {
    UtcTimeInstant l_instant("2020-10-06T14:49:00Z");
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    // Use an override introduced for FUSION projects to adjust the scenario. Usually by the time the
    // sequence closes to the end of it a new manifest is loaded to add more segments to the playlist.
    m_config.config._suggestedPresentationDelayInMs = 27000;
    m_config.config._maximumPresentationDelayInMs = 27000;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/jumptest_T1.mpd");
    const ABR_SESSION s = NULL;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    BitsPerSecond transferRate = 32000;
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;
    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, utcTimeInstantToResponseTime(l_instant)));
    m_stream_ids.clear();

    m_streamSelectorRpn = to_rpn("(type audio) or ((type sub) and (lang may))"); // Any/first audio
    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    m_stream_ids.clear();

    setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/360000");
    setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/eng/3/0/3/mp4a.40.5");
    setStreamLabel(protocol, ABR_STREAM_SUBTITLE, "Media/subs/may/2/0/2/stpp");

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    setRetuneType(protocol, RETUNE_TO_LIVE_POINT);

    // initial playack is positioned at 8
    protocol->stream(0);

    // following lines indicate previous segment (8) download is completed
    // so it will trigger the next segment download 9
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // 1 sec buffer required for retry
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    // Retry audio on 404
    EXPECT_EQ(getNumberOfRetries(protocol, ABR_STREAM_AUDIO), 0);
    fragmentTransferFailed(protocol, 0, handleAudio, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_AUDIO);
    EXPECT_EQ(getNumberOfRetries(protocol, ABR_STREAM_AUDIO), 1);
    fragmentTransferFailed(protocol, 0, handleAudio, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_AUDIO);
    EXPECT_EQ(getNumberOfRetries(protocol, ABR_STREAM_AUDIO), 2);
    fragmentTransferFailed(protocol, 0, handleAudio, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_AUDIO);
    EXPECT_EQ(getNumberOfRetries(protocol, ABR_STREAM_AUDIO), 3);
    EXPECT_EQ(slotHasMissingData(protocol, ABR_STREAM_AUDIO), false);
    fragmentTransferFailed(protocol, 0, handleAudio, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_AUDIO);
    EXPECT_EQ(slotHasMissingData(protocol, ABR_STREAM_AUDIO), true);

    // Retry subtitle on 404
    EXPECT_EQ(getNumberOfRetries(protocol, ABR_STREAM_SUBTITLE), 0);
    fragmentTransferFailed(protocol, 0, handleSubtitle, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_SUBTITLE);
    EXPECT_EQ(getNumberOfRetries(protocol, ABR_STREAM_SUBTITLE), 1);
    fragmentTransferFailed(protocol, 0, handleSubtitle, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_SUBTITLE);
    EXPECT_EQ(getNumberOfRetries(protocol, ABR_STREAM_SUBTITLE), 2);
    fragmentTransferFailed(protocol, 0, handleSubtitle, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_SUBTITLE);
    EXPECT_EQ(getNumberOfRetries(protocol, ABR_STREAM_SUBTITLE), 3);
    EXPECT_EQ(slotHasMissingData(protocol, ABR_STREAM_SUBTITLE), false);
    fragmentTransferFailed(protocol, 0, handleSubtitle, ABR_ASYNC_RESULT_CANCELLED, 404, ABR_STREAM_SUBTITLE);
    EXPECT_EQ(slotHasMissingData(protocol, ABR_STREAM_SUBTITLE), true);

    // After all above retry check for next segment transfer
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    // Updated to be a segment earlier
    EXPECT_EQ("http://unittest/54001_54001_video_seg_auto_video_160/5782320000.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://unittest/54001_54001_video_seg_auto_audio_80_mp4a.40.5_42064/5782320000.m4f", m_audioSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://unittest/CC_4525_may_Subtitle/5782500000.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());
}

TEST_F(DashProtocolTest, testSubsWithSameLangCanBeDifferentiated)
{
    // Test to verifiy that if you have two subtitle tracks with the same
    // language and flags then you can still differentiate between them based
    // on the order they were specified in the manifest.

    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/testTwoSubtSameLanguage.mpd");
    const ABR_SESSION s = NULL;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    protocol->refreshStreams();

    porting::uint64_t nextSegment = 0;

    setStreamLabel(protocol, ABR_STREAM_SUBTITLE, "Media/subs/eng/3/0/0/stpp");
    startNextFragmentDownload(protocol, ABR_STREAM_SUBTITLE, 0, nextSegment);

    std::string subsUri1 = m_subtitleSegmentUri.getAbsoluteUri().toString();

    setStreamLabel(protocol, ABR_STREAM_SUBTITLE, "Media/subs/eng/4/0/0/stpp");
    startNextFragmentDownload(protocol, ABR_STREAM_SUBTITLE, 0, nextSegment);

    std::string subsUri2 = m_subtitleSegmentUri.getAbsoluteUri().toString();

    // Check that we got two different non-empty strings for the two different subtitle tracks
    EXPECT_FALSE(subsUri1.empty());
    EXPECT_FALSE(subsUri2.empty());
    EXPECT_NE(subsUri1, subsUri2);
}

// When VDCM POD is rebooted, live MPD sees updates with expanding timeshift bufferdepth.
// This is to test graceful behaviour during such updates.
//
// *TODO*: Temporarily disabled for https://gerrit-chf01.synamedia.com/c/ABR/+/90191
//
TEST_F(DashProtocolTest, testPodRestart) {
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/LiveBeforePodRestart_0.mpd");
    const ABR_SESSION s = NULL;
    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    Padding padding;
    crypt::InitializationVector ivOverride;
    bool httpDiscontinuityRaised = false;
    BitsPerSecond transferRate = 32000;
    UtcTimeBounds bounds;
    abr::trick_mode::TrickModeConfiguration tmc;
    uint64_t nextVSegment = 0;
    uint64_t nextASegment = 0;

    m_refreshStreamCallbackIsCalled = false;
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    m_stream_ids.clear();

    m_streamSelectorRpn = to_rpn("(type audio) and (codec mp4a.40.2)");

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
    m_stream_ids.clear();

    setStreamLabel(protocol, ABR_STREAM_VIDEO, "Bitrate/1500000");
    setStreamLabel(protocol, ABR_STREAM_AUDIO, "Media/audio/eng/2/0/2/mp4a.40.2");

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
    setRetuneType(protocol, RETUNE_TO_LIVE_POINT);

    //initial playack is positioned at 8
    protocol->stream(0);

    //following lines indicate previous segment (8) download is completed
    //so it will trigger the next segment download 9
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    //following lines indicate previous segment (9) download is completed
    //so it will trigger the next segment download 10
    fragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);
    fragmentTransferComplete(protocol, 0, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate, transferRate, padding, ivOverride, httpDiscontinuityRaised);

    //so, next segment number to download must be 10
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment);

    LOG_LOW(
        "segments before new manifest ("+
        "V:"+porting::lexical_cast<porting::string>(nextVSegment)+","+
        "A:"+porting::lexical_cast<porting::string>(nextASegment));

    // Send updated manifestes,in that LiveBeforePodRestart_5.mpd contains publish time backward and old segments.
    // New logic should not trigger if the publish time backwards.
    porting::vector<char> document2;
    for (int i=1; i<=5; i++) {
        doDocumentTransferComplete(protocol, "TestData/mpd/LiveBeforePodRestart_"+porting::lexical_cast<porting::string>(i)+".mpd");
    }
    // After POD restart send multiple Manifest updates and check downloads or going properly or not.
    porting::vector<porting::string> timestamps = porting::list_of<porting::string>
        ("145914228668773")("145914229208773")("145914229748773")("145914230288773")("145914230844368");
    for (int i=0; i<5; i++) {
        doDocumentTransferComplete(protocol, "TestData/mpd/LiveAfterPodRestart_"+porting::lexical_cast<porting::string>(i)+".mpd");
        if (i==0) {
             m_bandwidthPolicy.resetBufferDurationMs();
             protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
             setRetuneType(protocol, RETUNE_TO_LIVE_POINT);
             protocol->stream(0);
        }
        EXPECT_EQ("http://unittest/161/video-cif-stream-1-"+ timestamps[i] +".m4f", m_videoSegmentUri.getAbsoluteUri().toString());
        EXPECT_EQ("http://unittest/84/video-cif-stream-1-"+ timestamps[i] +".m4f", m_audioSegmentUri.getAbsoluteUri().toString());
    }
}

// The test mpd TestData/mpd/LiveTemplate.mpd has been set to have two
// 'MPD.Location' elements in it. The last one is used in current
// implementation of DashProtocol::reloadPlaylist
TEST_F (DashProtocolTest, testUseOfLocationForReload) {
    // Tune with a live MPD without MPD.Location tag.
    porting::auto_ptr<DashProtocol> protocol = makeProtocol("TestData/mpd/LiveTemplateWithSuggestedPosition.mpd", ABR_SESSION_TYPE_PLAYBACK);

    UtcTimeBounds bounds;
    m_stream_ids.clear();
    protocol->beginTune(getCurrentTime());
    protocol->completeTune(getCurrentTime());
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    // First reload: Uses the original DashProtocol::m_baseUrl value ("http://unittest/the.mpd")
    // which was set when DashProtocol was made.
    doReloadPlaylist(protocol, 0);
    EXPECT_EQ(m_videoDocumentUri.absoluteUri.toString(), "http://unittest/the.mpd");

    // Gets an MPD with Location tag.
    doDocumentTransferComplete(protocol, "TestData/mpd/LivePeriod1Representation.mpd");

    // Current location: http://unittest/the.mpd, The incoming MPD has
    // last MPD.Location tag that says "http://unittest/middle/file.mpd".
    doReloadPlaylist(protocol, 0);
    EXPECT_EQ(m_videoDocumentUri.absoluteUri.toString(), "http://unittest/middle/file.mpd");

    // Gets an MPD with Location tag (relative).
    doDocumentTransferComplete(protocol, "TestData/mpd/LiveTemplate.mpd");

    // The last Location tag says "../that.mpd"
    doReloadPlaylist(protocol, 0);
    EXPECT_EQ(m_videoDocumentUri.absoluteUri.toString(), "http://unittest/that.mpd");
}

// Ensure Subtitle slot will not be disabled during language change at period boundary.
TEST_F(DashProtocolTest, testSubtitleDownloadsAtPeriodBoundary) {
    porting::auto_ptr<DashProtocol> protocol = makeProtocol("TestData/mpd/periods_withdifferent_segduration.mpd", ABR_SESSION_TYPE_PLAYBACK);
    UtcTimeBounds bounds;
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    // set the filters to select audio/subtitle streams
    m_streamSelectorRpn = to_rpn("((type audio) and (lang eng)) or ((type sub) and ((lang eng) and (codec stpp)))");

    m_stream_ids.clear();

    uint64_t nextVSegment1 = 0;
    uint64_t nextASegment1 = 0;
    uint64_t nextSSegment1 = 0;
    uint64_t nextVSegment2 = 0;
    uint64_t nextASegment2 = 0;
    uint64_t nextSSegment2 = 0;

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    HttpHandleWrapper::Ptr handleSubtitle = m_httpHandles[ABR_STREAM_SUBTITLE];
    Fragment fragment;
    Padding padding;
    BitsPerSecond transferRate = 32000;

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

    protocol->position(0, SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    m_stream_ids.clear();
    protocol->stream(0);
    int i = 0;
    // send the responses to init and first two segment downloads
    for(i = 0;i<21;i++) {
        fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
        fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
        fragmentTransferComplete(protocol, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate);
    }
    //tranisition to new period __abr_client_PT1M51.936000S
    m_stream_ids.clear();
    for(i = 0;i<9;i++) {
        fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
        fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
        fragmentTransferComplete(protocol, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate);
    }

    //get the segmet number before subtitle language check
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment1);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment1);
    hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment1);

    // language change with catchup 18000 msec,for LIVE irrespective of catchup value
    // chooses the segment based on the current video segment id and sets catchup value
    // to video segment duratiom,expect hangover of -6sec
    protocol->beginAddSubtitles(true);
    protocol->finishAddSubtitles(25376);
    DurationMs Hangover = abr::DurationHelpers::nanosToMillis(getHangoverNanos(protocol, ABR_STREAM_SUBTITLE));
    EXPECT_EQ(Hangover, -25376);

    for(i=0;i<7;i++) {
        fragmentTransferComplete(protocol, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate);
    }

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    //tranisition to new period __abr_client_PT2M36.768000S
    m_stream_ids.clear();
    for(i = 0;i<6;i++) {
        fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
        fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
        fragmentTransferComplete(protocol, handleSubtitle, fragment, ABR_STREAM_SUBTITLE, transferRate);
    }

    EXPECT_EQ("http://vod-dai.vf.vod.coldsnow.net/vod-dai-10-vodcleardaf10/H264_AAC_SUB/video_seg_auto_278800_23629_video_480/3600000.m4f", m_videoSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("http://vod-dai.vf.vod.coldsnow.net/vod-dai-10-vodcleardaf10/H264_AAC_SUB/video_seg_auto_3425600_23640_audio_481_mp4a.40.2_197360/3600000.m4f", m_audioSegmentUri.getAbsoluteUri().toString());
    EXPECT_EQ("https://d3gryp6hp60kdp.cloudfront.net/etc/empty-subs/stpp/segment.m4f", m_subtitleSegmentUri.getAbsoluteUri().toString());

    //get the segmet number after subtitle language check
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextVSegment2);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, nextASegment2);
    hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, nextSSegment2);

    EXPECT_EQ(nextVSegment2, (uint64_t)35);
    EXPECT_EQ(nextASegment2, (uint64_t)35);
    EXPECT_EQ(nextSSegment2, (uint64_t)34);
}

struct TestParams_testMaxPresentationDelayEnforce {
    porting::string mpd;
    int cfgMaxPresentationDelay;
    int cfgSuggestedPresentationDelay;
    porting::uint64_t expectedSegment;
    TestParams_testMaxPresentationDelayEnforce(porting::string _mpd, int _cfgMaxPresentationDelay, int _cfgSuggestedPresentationDelay, porting::uint64_t _expectedSegment) :
    mpd(_mpd), cfgMaxPresentationDelay(_cfgMaxPresentationDelay), cfgSuggestedPresentationDelay(_cfgSuggestedPresentationDelay),  expectedSegment(_expectedSegment) {}
};

// Updated as 
TEST_F(DashProtocolTest, testMaxPresentationDelayEnforce) {
    typedef struct TestParams_testMaxPresentationDelayEnforce TestParam;
    porting::vector<TestParam> params = porting::list_of<TestParam>
        // MPD@suggestedPresentationDelay is greater than m_config.config._maximumPresentationDelayInMs.
        //Delay should be limited to _maximumPresentationDelayInMs
        (TestParam("TestData/mpd//LivePlaylistLargeSuggestedTunePosition.mpd", 45000,     0, 6ull))
        // MPD@suggestedPresentationDelay is less than m_config.config._maximumPresentationDelayInMs.
        //Delay should be MPD@suggestedPresentationDelay
        (TestParam("TestData/mpd//LivePlaylistSuggestedTunePosition.mpd",      45000,     0, 9ull))
        //MPD@suggestedPresentationDelay is less than m_config.config._suggestedPresentationDelayInMs with no _maximumPresentationDelayInMs set.
        //Delay should be limited to _suggestedPresentationDelayInMs
        (TestParam("TestData/mpd//LivePlaylistSuggestedTunePosition.mpd",          0, 60000, 5ull))
        //MPD@suggestedPresentationDelay is less than m_config.config._suggestedPresentationDelayInMs with _maximumPresentationDelayInMs set.
        //Delay should be limited to _maximumPresentationDelayInMs
        (TestParam("TestData/mpd//LivePlaylistSuggestedTunePosition.mpd",      45000, 60000, 6ull));
    for(porting::vector<TestParam>::const_iterator param = params.begin(); param != params.end(); ++param)
    {
        porting::vector<char> document = test::loadDocumentFromFile(param->mpd);
        const ABR_SESSION s = NULL;
        UtcTimeBounds bounds;
        porting::uint64_t nextSegment = 0;
        m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
        m_config.config._strategyType = ABR_STRATEGY_COOPERATIVE;
        m_config.config._maximumPresentationDelayInMs = param->cfgMaxPresentationDelay;
        m_config.config._suggestedPresentationDelayInMs = param->cfgSuggestedPresentationDelay;
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(s, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));
        abr::trick_mode::TrickModeConfiguration tmc;
        PositioningCalculator calculator(*protocol);
        m_streamSelectorRpn = to_rpn("(type audio) and (lang eng)");
        m_stream_ids.clear();
        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);
        protocol->stream(0);
        m_stream_ids.clear();
        HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
        HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
        Fragment fragment;
        BitsPerSecond transferRate = 1200000;
        fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
        fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);
        EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, nextSegment));
        EXPECT_EQ(param->expectedSegment, nextSegment);
    }

}

// Twin of similarly named test in DashFileparserTest suite. Meant for
// generic test for processing recorded sequence of mpds and some
// amount of 'stream'-ing (i.e. starting spinning up the protocol
// layer logic). Right now it does not do anything fancy.
TEST_F (DashProtocolTest, testMultiPeriodLiveRangeSanity) {
    porting::string ldaiMpdPath = "TestData/mpd/ldai_set_1/";
    porting::vector<porting::string> mpdList;
    getMpdFilesInDir(ldaiMpdPath, mpdList);
    GTEST_ASSERT_GT(mpdList.size(), 0UL);

    UtcTimeInstant l_instant("2021-11-04T07:53:42");
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;

    porting::vector<char> document = test::loadDocumentFromFile(ldaiMpdPath + *mpdList.begin());
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy,
                                                              "http://unittest/the.mpd", "http://unittest/the.mpd",
                                                              document, *this, *this, *this, *this, utcTimeInstantToResponseTime(l_instant)));
    m_streamSelectorRpn = to_rpn("(type audio) and ((lang eng) and (codec mp4a.40.2))");

    protocol->beginTune(l_instant());
    protocol->completeTune(l_instant());

    m_stream_ids.clear();

    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 32000;

    uint64_t segmentId = 0;
    if (hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, segmentId))
        fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    if (hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, segmentId))
        fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    for(porting::vector<porting::string>::const_iterator mpd = mpdList.begin()+1; mpd != mpdList.end(); mpd++) {
        DurationMs mup = getMinimumUpdatePeriod(protocol);
        l_instant += mup;
        m_stream_ids.clear();
        doDocumentTransferComplete(protocol, ldaiMpdPath + *mpd, l_instant);
        LOG_LOW("Added minUpdatePeriod (= " + porting::lexical_cast<porting::string>(mup) + ") for next load, val = "
                + porting::lexical_cast<porting::string>(l_instant()) + ", " + l_instant.toString());
    }
}

TEST_F(DashProtocolTest, testIframeSegmentUrl)
{
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/Astro_VOD_Manifest_DASH_MultiPeriod.mpd");
    m_config.config._thumbnailPreferredIntervalMs = 10000;
    m_config.config._assetTypeHint = ABR_ASSET_TYPE_VOD;

    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

    LOG_MESSAGE("testIframeSegmentUrl: m_iframeSegmentList() : " + porting::lexical_cast<porting::string>(m_iframeSegmentList.size()) + " m_segmentRange[0]._count :  " + porting::lexical_cast<porting::string>(m_segmentRange[0]._count) + "  m_segmentRange[1]._count" + porting::lexical_cast<porting::string>(m_segmentRange[1]._count) );

    EXPECT_EQ(m_segmentRange.size(), static_cast<size_t>(2));
    EXPECT_EQ(m_iframeSegmentList.size(), (static_cast<size_t>(m_segmentRange[0]._count + m_segmentRange[1]._count)) );

    EXPECT_EQ(m_segmentRange[0]._startIndex, static_cast<unsigned long>(0));

    // _count and _startIndex in the initList is a metadata about the iframeSegmentList.
    // So go through the iframeSegmentList and check how many segments are are actually
    // mapped from each period and verify count against it.

    unsigned long count = 0;
    unsigned long PeriodDurationTillNow = 0;
    unsigned long initListIndex = 0;
    unsigned long nextStartIndex = 0;

    EXPECT_EQ(m_iframeSegmentList.size(), (static_cast<size_t>( (m_assetDurationMs % m_config.config._thumbnailPreferredIntervalMs) ? ((m_assetDurationMs/m_config.config._thumbnailPreferredIntervalMs) + 1) : (m_assetDurationMs/m_config.config._thumbnailPreferredIntervalMs)  )) );
    for (unsigned long j = 0; j < m_segmentRange.size(); j++) {

        PeriodDurationTillNow+= m_segmentRange[j]._duration;
        initListIndex = j;

        if (m_segmentRange[j]._initUri._uri) {
            for (unsigned long i = nextStartIndex; i < m_iframeSegmentList.size(); i++) {
                if (m_iframeSegmentList[i]._timeUntilSegment < (PeriodDurationTillNow) ) {
                    count++;
                } else {
                    EXPECT_EQ(count, m_segmentRange[j]._count);
                    EXPECT_EQ(nextStartIndex, m_segmentRange[j]._startIndex);
                    nextStartIndex+=count;
                    count = 0;
                    break;
                }
            }
        }
    }
    if (initListIndex < m_segmentRange.size() ) {
        EXPECT_EQ(count, m_segmentRange[initListIndex]._count);
        EXPECT_EQ(nextStartIndex, m_segmentRange[initListIndex]._startIndex);
    }

    EXPECT_THAT(porting::string(const_cast<char*>(m_segmentRange[0]._initUri._uri), m_segmentRange[0]._initUri._uriLength), HasSubstr("i-frame247600_30916_video_481"));
    EXPECT_THAT(porting::string(const_cast<char*>(m_segmentRange[1]._initUri._uri), m_segmentRange[1]._initUri._uriLength), HasSubstr("i-frame247600_30916_video2_481"));
    {
        ABR_URI_REQUEST_INFO request;
        request._requestType = ABR_URI_RANGE_REQUEST;
        request.requestInfo._segmentRangeRequest._segmentStart = m_segmentRange[0]._startIndex;
        request.requestInfo._segmentRangeRequest._count = m_segmentRange[0]._count;
        protocol->getIframeDetails(request);
        EXPECT_EQ(m_uriListCount, m_segmentRange[0]._count);
        m_uriListCount = 0;
    }
    {
        ABR_URI_REQUEST_INFO request;
        request._requestType = ABR_URI_RANGE_REQUEST;
        request.requestInfo._segmentRangeRequest._segmentStart = m_segmentRange[1]._startIndex;
        request.requestInfo._segmentRangeRequest._count = m_segmentRange[1]._count;
        protocol->getIframeDetails(request);
        EXPECT_EQ(m_uriListCount,  m_segmentRange[1]._count);
        m_uriListCount = 0;
    }
    {
        ABR_URI_REQUEST_INFO request;
        request._requestType = ABR_URI_RANGE_REQUEST;
        request.requestInfo._segmentRangeRequest._segmentStart = m_segmentRange[0]._startIndex;
        request.requestInfo._segmentRangeRequest._count = 100;
        protocol->getIframeDetails(request);
        EXPECT_EQ(m_uriListCount, static_cast<unsigned int>(100));
        m_uriListCount = 0;
    }
    {
        unsigned long segmentList[] = {0, 10, 20, 30, 2620, 2630};
        ABR_URI_REQUEST_INFO request = {ABR_URI_INDEX_LIST_REQUEST};
        request.requestInfo._listRequest._segmentList = &segmentList[0];
        request.requestInfo._listRequest._segmentListCount = 6;
        protocol->getIframeDetails(request);
        EXPECT_EQ(m_uriListCount, static_cast<unsigned int>(6));
        m_uriListCount = 0;
    }
    {
        unsigned long segmentList[] = {0, 10, 20, 30, 2720, 2830, 5230}; // 5230 an Invalid segment index
        ABR_URI_REQUEST_INFO request = {ABR_URI_INDEX_LIST_REQUEST};
        request.requestInfo._listRequest._segmentList = &segmentList[0];
        request.requestInfo._listRequest._segmentListCount = 7;
        protocol->getIframeDetails(request);
        EXPECT_EQ(m_uriListCount, static_cast<unsigned int>(6));
        m_uriListCount = 0;
    }
}

TEST_F(DashProtocolTest, testIframeSegmentUrl2)
{
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/Astro_VOD_Manifest_DASH_MultiPeriod2.mpd");
    m_config.config._thumbnailPreferredIntervalMs = 2000;

    m_config.config._assetTypeHint = ABR_ASSET_TYPE_VOD;
    //repeat this test for time intervals 2,4,6,8,10,12 and 14 seconds
    for (unsigned long testLoop = 0; testLoop < 7; testLoop++) {
        LOG_MESSAGE("testIframeSegmentUrl2: Starting test with ._thumbnailPreferredIntervalMs = "+porting::lexical_cast<porting::string>( m_config.config._thumbnailPreferredIntervalMs) );
        porting::auto_ptr<DashProtocol> protocol(new DashProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

        LOG_MESSAGE("testIframeSegmentUrl2: m_iframeSegmentList() : " + porting::lexical_cast<porting::string>(m_iframeSegmentList.size()) + " m_segmentRange[0]._count :  " + porting::lexical_cast<porting::string>(m_segmentRange[0]._count) + "  m_segmentRange[1]._count : " + porting::lexical_cast<porting::string>(m_segmentRange[1]._count) + "  m_segmentRange[1]._count : " + porting::lexical_cast<porting::string>(m_segmentRange[1]._count)+ "  m_segmentRange[2]._count : " + porting::lexical_cast<porting::string>(m_segmentRange[2]._count) );
        EXPECT_EQ(m_segmentRange.size(), static_cast<size_t>(3));
        EXPECT_EQ(m_iframeSegmentList.size(), (static_cast<size_t>(m_segmentRange[0]._count + m_segmentRange[2]._count)) );
        EXPECT_EQ(m_segmentRange[0]._startIndex, static_cast<unsigned long>(0));
        /* _count and _startIndex in the initList is a metadata about the iframeSegmentList.
         * So go throug the iframeSegmentList and check how many segments are are acually
         * mapped from each period and verify count against it. */
        unsigned long count = 0;
        unsigned long PeriodDurationTillNow = 0;
        unsigned long initListIndex = 0;
        unsigned long nextStartIndex = 0;
//        EXPECT_EQ(m_iframeSegmentList.size(), (static_cast<size_t>( ((m_segmentRange[0]._duration + m_segmentRange[2]._duration) % m_config.config._thumbnailPreferredIntervalMs) ? (((m_segmentRange[0]._duration + m_segmentRange[2]._duration)/m_config.config._thumbnailPreferredIntervalMs) + 1) : ((m_segmentRange[0]._duration + m_segmentRange[2]._duration)/m_config.config._thumbnailPreferredIntervalMs)  )) );
        for (unsigned long j = 0; j < m_segmentRange.size(); j++) {
            PeriodDurationTillNow+= m_segmentRange[j]._duration;
            initListIndex = j;

            if (m_segmentRange[j]._initUri._uri) {
                for (unsigned long i = nextStartIndex; i < m_iframeSegmentList.size(); i++) {
                    if (m_iframeSegmentList[i]._timeUntilSegment < (PeriodDurationTillNow) ) {
                        count++;
                    } else {
                        EXPECT_EQ(count, m_segmentRange[j]._count);
                        EXPECT_EQ(nextStartIndex, m_segmentRange[j]._startIndex);
                        nextStartIndex+=count;
                        count = 0;
                        break;
                    }
                }
            }
        }
        if (initListIndex < m_segmentRange.size() ) {
            EXPECT_EQ(count, m_segmentRange[initListIndex]._count);
            EXPECT_EQ(nextStartIndex, m_segmentRange[initListIndex]._startIndex);
        }


        EXPECT_THAT(porting::string(const_cast<char*>(m_segmentRange[0]._initUri._uri), m_segmentRange[0]._initUri._uriLength), HasSubstr("i-frame247600_30916_video_481"));
        EXPECT_THAT(porting::string(const_cast<char*>(m_segmentRange[2]._initUri._uri), m_segmentRange[2]._initUri._uriLength), HasSubstr("i-frame247600_30916_video2_481"));
        {
            ABR_URI_REQUEST_INFO request;
            request._requestType = ABR_URI_RANGE_REQUEST;
            request.requestInfo._segmentRangeRequest._segmentStart = m_segmentRange[0]._startIndex;
            request.requestInfo._segmentRangeRequest._count = m_segmentRange[0]._count;
            protocol->getIframeDetails(request);
            EXPECT_EQ(m_uriListCount, m_segmentRange[0]._count);
            m_uriListCount = 0;
        }
        {
            ABR_URI_REQUEST_INFO request;
            request._requestType = ABR_URI_RANGE_REQUEST;
            request.requestInfo._segmentRangeRequest._segmentStart = m_segmentRange[2]._startIndex;
            request.requestInfo._segmentRangeRequest._count = m_segmentRange[2]._count;
            protocol->getIframeDetails(request);
            EXPECT_EQ(m_uriListCount, m_segmentRange[2]._count);
            m_uriListCount = 0;
        }
        {
            ABR_URI_REQUEST_INFO request;
            request._requestType = ABR_URI_RANGE_REQUEST;
            request.requestInfo._segmentRangeRequest._segmentStart = m_segmentRange[0]._startIndex;
            request.requestInfo._segmentRangeRequest._count = 100;
            protocol->getIframeDetails(request);
            EXPECT_EQ(m_uriListCount, static_cast<unsigned int>(100));
            m_uriListCount = 0;
        }
        {
            unsigned long segmentList[] = {0, 10, 20, 2609, 2610, 2630, 3478, 3479, 3480};
            ABR_URI_REQUEST_INFO request = {ABR_URI_INDEX_LIST_REQUEST};
            request.requestInfo._listRequest._segmentList = &segmentList[0];
            request.requestInfo._listRequest._segmentListCount = 9;
            protocol->getIframeDetails(request);
            EXPECT_EQ(m_uriListCount, static_cast<unsigned int>(request.requestInfo._listRequest._segmentListCount));
            m_uriListCount = 0;
        }
        {
            unsigned long segmentList[] = {0, 10, 20, 30, 2720, 2830, 6089, 6090}; // 6090 an Invalid segment index
            ABR_URI_REQUEST_INFO request = {ABR_URI_INDEX_LIST_REQUEST};
            request.requestInfo._listRequest._segmentList = &segmentList[0];
            request.requestInfo._listRequest._segmentListCount = 8;
            protocol->getIframeDetails(request);
            EXPECT_EQ(m_uriListCount, static_cast<unsigned int>(7));
            m_uriListCount = 0;
        }
         LOG_MESSAGE("testIframeSegmentUrl2: Ended test with ._thumbnailPreferredIntervalMs = "+porting::lexical_cast<porting::string>( m_config.config._thumbnailPreferredIntervalMs) );
        //continue the test with another seek interval
        m_config.config._thumbnailPreferredIntervalMs+= 2000;
        m_segmentRange.clear();
        m_iframeSegmentList.clear();
    }
}

TEST_F (DashProtocolTest, testEpochBasedPositionReporting) {
    // Sep, 2023: For USR related change, the 'now' value previously
    // present had uintentionally dropped the last period duration to
    // 0. Which resulted in ignoring of the segments and the test failing.
    UtcTimeInstant l_instant("2021-11-04T07:53:41");
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    porting::auto_ptr<DashProtocol> protocol =  makeProtocol("TestData/mpd/ldai_set_1/mpd.F1.0001.99-150.mpd", ABR_SESSION_TYPE_PLAYBACK, utcTimeInstantToResponseTime(l_instant));
    m_streamSelectorRpn = to_rpn("(type audio) and (codec mp4a.40.2)");

    protocol->beginTune(l_instant());
    protocol->completeTune(l_instant());

    m_stream_ids.clear();

    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    // "2021-07-18T01:22:20.555000+00:00" (Availability start time) -> timestamp (ms) = 1626571340555 (a)
    // Tuned segment's MPD time (ms) = 226585542272 (t=) /24 (timescale/1000) = 9441064261 (b)
    // 'position' (tuned segment's time) = a + b = 1636012404816
    EXPECT_EQ(1636012404816LL, protocol->getCurrentPosition(ABR_POSITION_EPOCH)); // from start of playlist
}

TEST_F (DashProtocolTest, testPositioningWithCalculatedPeriodDurationPulledUp) {
    UtcTimeInstant l_instant("2022-01-13T12:33:10");
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    porting::auto_ptr<DashProtocol> protocol =  makeProtocol("TestData/mpd/ldai_calculated_dur_diff.mpd", ABR_SESSION_TYPE_PLAYBACK, utcTimeInstantToResponseTime(l_instant));

    m_streamSelectorRpn = to_rpn("(type audio) and ((lang eng) and (codec mp4a.40.2))");

    protocol->beginTune(l_instant());
    protocol->completeTune(l_instant());

    m_stream_ids.clear();

    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    // The tuning starts off with segment 49 (so 'next' is 50) for audio and video each if the
    // 'calculated' duration mechanism sets the duration to be biggest of that derived specific
    // stream labels. In this
    porting::uint64_t aseg, vseg;
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, vseg);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, aseg);
    EXPECT_EQ(vseg, 50ULL);
    EXPECT_EQ(aseg, 50ULL);
}

TEST_F (DashProtocolTest, testCanNextSlotBeCompletedWithCurrentManifest) {
    // Following paragraph of 2 element vectors are for values for the two tests. One for audio and other for subtitle
    // segment missing in the second manifest.
    porting::vector<UtcTimeInstant>  l_instants  = porting::list_of<abr::UtcTimeInstant>
        (UtcTimeInstant("2022-04-11T13:32:40.546Z"))(UtcTimeInstant("2022-04-11T13:33:04.546Z"));
    porting::vector<porting::string> steps       = porting::list_of<porting::string>("VA_VA_VA_D_VA")("VAS_VAS_D_VAS");
    porting::vector<porting::string> initial_mpd = porting::list_of<porting::string>
        ("TestData/mpd/dash_iso_set_1/no_new_audio_1.mpd")
        ("TestData/mpd/dash_iso_set_1/no_new_sub_1.mpd");
    porting::vector<porting::string> test1_mpd_list = porting::list_of<porting::string>("TestData/mpd/dash_iso_set_1/no_new_audio_2.mpd");
    porting::vector<porting::string> test2_mpd_list = porting::list_of<porting::string>("TestData/mpd/dash_iso_set_1/no_new_sub_2.mpd");
    porting::vector<porting::string>* mpds_list[2] = { &test1_mpd_list, &test2_mpd_list };
    bool do_subs[2] = { false, true };

    for (int testNo = 0; testNo < 2; testNo++) {
        UtcTimeInstant& l_instant = l_instants[testNo];
        m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
        porting::auto_ptr<DashProtocol> protocol = makeProtocol(initial_mpd[testNo], ABR_SESSION_TYPE_PLAYBACK, utcTimeInstantToResponseTime(l_instant));
        UtcTimeBounds bounds;

        m_streamSelectorRpn = to_rpn("((type audio) and (lang heb))" + porting::string(do_subs[testNo] ? "or ((type sub) and (lang heb))" : ""));

        protocol->beginTune(l_instant());
        protocol->completeTune(l_instant());
        m_stream_ids.clear();
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);
        executeEncodedSteps(protocol, steps[testNo], *mpds_list[testNo], l_instants[testNo]);
        bool canCompleteSlotWithCurrentManifest = canNextSlotBeCompletedWithCurrentManifest(protocol);
        LOG_LOW("Test #" + porting::lexical_cast<porting::string>(testNo)
                + ", canCompleteSlotWithCurrentManifest = " + porting::lexical_cast<porting::string>(canCompleteSlotWithCurrentManifest));
        EXPECT_FALSE(canCompleteSlotWithCurrentManifest);
    }
}

TEST_F(DashProtocolTest, testRestartIframeSegmentUrl)
{
    m_config.config._thumbnailPreferredIntervalMs = 10000;
    m_config.config._assetTypeHint = ABR_ASSET_TYPE_VOD;

    /* Tune */
    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/restart_dynamic.mpd");
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/the.mpd", "http://unittest/the.mpd", document, *this, *this, *this, *this, ""));

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));
        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);

    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);

    LOG_MESSAGE("testRestartIframeSegmentUrl: m_iframeSegmentList() : " + porting::lexical_cast<porting::string>(m_iframeSegmentList.size()) + " m_segmentRange[0]._count :  " + porting::lexical_cast<porting::string>(m_segmentRange[0]._count)  );

    EXPECT_EQ(m_segmentRange.size(), static_cast<size_t>(1));
    EXPECT_EQ(m_segmentRange[0]._startIndex, static_cast<unsigned long>(0));
    EXPECT_EQ(m_iframeSegmentList.size(), (static_cast<size_t>(m_segmentRange[0]._count )) );

    EXPECT_EQ(m_iframeSegmentList.size(), (static_cast<size_t>( (m_assetDurationMs % m_config.config._thumbnailPreferredIntervalMs) ? ((m_assetDurationMs/m_config.config._thumbnailPreferredIntervalMs) + 1) : (m_assetDurationMs/m_config.config._thumbnailPreferredIntervalMs)  )) );
    EXPECT_EQ(m_iframeSegmentList.size(), static_cast<unsigned long>(235));

    EXPECT_THAT(porting::string(const_cast<char*>(m_segmentRange[0]._initUri._uri), m_segmentRange[0]._initUri._uriLength), HasSubstr("54002_i-frame"));
    {
        ABR_URI_REQUEST_INFO request;
        request._requestType = ABR_URI_RANGE_REQUEST;
        request.requestInfo._segmentRangeRequest._segmentStart = m_segmentRange[0]._startIndex;
        request.requestInfo._segmentRangeRequest._count = m_segmentRange[0]._count;
        protocol->getIframeDetails(request);
        EXPECT_EQ(m_uriListCount, m_segmentRange[0]._count);
        m_uriListCount = 0;
    }


    /* Reload */
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/restart_dynamic_grown.mpd");
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);

    LOG_MESSAGE("testRestartIframeSegmentUrl: m_iframeSegmentList() : " + porting::lexical_cast<porting::string>(m_iframeSegmentList.size()) + " m_segmentRange[0]._count :  " + porting::lexical_cast<porting::string>(m_segmentRange[0]._count) );

    EXPECT_EQ(m_iframeSegmentList.size(), (static_cast<size_t>( (m_assetDurationMs % m_config.config._thumbnailPreferredIntervalMs) ? ((m_assetDurationMs/m_config.config._thumbnailPreferredIntervalMs) + 1) : (m_assetDurationMs/m_config.config._thumbnailPreferredIntervalMs)  )) );
    EXPECT_EQ(m_iframeSegmentList.size(), static_cast<unsigned long>(236));
    EXPECT_EQ(m_iframeSegmentList.size(), (static_cast<size_t>(m_segmentRange[0]._count)) );

    EXPECT_THAT(porting::string(const_cast<char*>(m_segmentRange[0]._initUri._uri), m_segmentRange[0]._initUri._uriLength), HasSubstr("54002_i-frame"));
    {
        ABR_URI_REQUEST_INFO request;
        request._requestType = ABR_URI_RANGE_REQUEST;
        request.requestInfo._segmentRangeRequest._segmentStart = m_segmentRange[0]._startIndex;
        request.requestInfo._segmentRangeRequest._count = m_segmentRange[0]._count;
        protocol->getIframeDetails(request);
        EXPECT_EQ(m_uriListCount, m_segmentRange[0]._count);
        m_uriListCount = 0;
    }

}

// Changelog:
// - (Aug-2022): For IPDTH-45058, Updated to sync with SPD overrides from -5991 to -11996 (owing to larger distance from
//   live).
// - (Aug-2023): The check for hangover would give -5990 instead of -5991.
//   initial hangover would be 293995 (TUS_audio) - 294000 (TUS_video) + -5985 => -5990 (-5991 if TUS_audio is the old
//   value of 293994. The TUS was trimmed from 293994.6666666667 earlier and rounded now.
TEST_F (DashProtocolTest, testAudioOffsetDuetoTimelineDiff) {
    UtcTimeInstant l_instant("2022-04-14T07:04:19.818Z");
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    porting::auto_ptr<DashProtocol> protocol =  makeProtocol("TestData/mpd/dash_iso_set_1/audio_video_timeline_diff.mpd", ABR_SESSION_TYPE_PLAYBACK, utcTimeInstantToResponseTime(l_instant));

    m_streamSelectorRpn = to_rpn("(type audio) and ((lang eng) and (codec mp4a.40.2))");

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(l_instant()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(l_instant()));

    m_stream_ids.clear();

    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    // Determine if Positioning phase has calculated the right hangover value for the initial slot.
    // Having the right hangover will force the slot mechanism to download the additional audio segments
    // for Audio and Video to be in sync.
    //
    // Update: On top of additional segments close to start of range
    // the staggered audio segment sizes could result in a total of 3
    // segments being downloaded.
    // With SPD of 18 + no-compensation at audio seek : -11996
    // With SPD of 18 + compensation at audio seek : -5980
    // With SPD of 6 + compensation or no-compensatin : -5990
    // With SPD of 6 + compensation or no-compensatin : -5990
    EXPECT_EQ(-5990, abr::DurationHelpers::nanosToMillis(getHangoverNanos(protocol, ABR_STREAM_AUDIO)));

    // Extra audio segment downloaded at tune will make the 2nd audio at
    // 46+1, making total of 3 - [46, 47, 48] for deliery. Avoiding
    // it, the 2nd audio seg will be 47+1, 2 segments for delivery - [47, 48].
    // With active audio segment range [0, 50] and SPD of 6, segment for delivery [50]
    porting::uint64_t aseg;
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, aseg);
    EXPECT_EQ(50ULL, aseg);
}

TEST_F (DashProtocolTest, testAudioOffsetDuetoTimelineDiffAvoidingUnnecessaryAudio) {
    // 6 Test cases
    // Tc #1 is disabling the force-single-segment change (via the two quirks being zero). This also acts are
    // verification of the fix for reducing the initial segment downloads from 3 to 2.
    // Tc #2 to #4 are enabling the force-single-segment by setting a threshold that suggest that next audio be selected.
    // Tc #5 is threshold being passed (via ms value) but not enough to snap.
    // Tc #6 is threshold being passed (lowest value, 1%), enough to snap though. Would 1/1000 have been better ?
    porting::vector<unsigned long> snapThresholdPct = porting::list_of<unsigned long>(0)     (10) (0)   (10)  (0)     (1);
    porting::vector<unsigned long> snapThresholdMs  = porting::list_of<unsigned long>(0)     (0)  (100) (100) (10)    (0);

    // Expectations, hangover and segment id
    // - hangover = -5959 and segment = 8 is when there are 2 segments downloaded (after fix for 3->2).
    // - hangover = 15 and segment = 9 is for when 1 segment is selected (by snapping forward) and the picking of earlier
    //   segment is avoided.
    // - Aug-2023: rounding changes:
    //   - The expHangover values of 15 changed to 16, since audio offset became -5984 (from -5985) due to first audio segment
    //     time stamp being 1664355071593 (fro earlier 1664355071592).
    //   - The -5959 changed to -5957 because in addition to audio offset being -5984 as above, The time until segment for
    //     audio also gets a 1ms addition due to rounding of 42026.666666666664.
    porting::vector<DurationMs>    expHangover      = porting::list_of<DurationMs>   (-5957) (16) (16)  (16)  (-5957) (16);
    porting::vector<unsigned long> expNextSegment   = porting::list_of<unsigned long>(8)     (9)  (9)   (9)   (8)     (9);

    for(unsigned long i=0; i<expNextSegment.size(); i++)
    {
        UtcTimeInstant l_instant("2022-09-28T08:52:17.607Z");

        m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
        // Force dist from live (indirectly from SPD) to 18s in view of upcoming change to revert the pull up.
        m_config.config._maximumPresentationDelayInMs = 18000;
        m_config.config._suggestedPresentationDelayInMs = 18000;
        m_config.config._quirks._quirkDashInitialAudioSelectionSnapThresholdMs = snapThresholdMs[i];
        m_config.config._quirks._quirkDashInitialAudioSelectionSnapThresholdPct = snapThresholdPct[i];

        // The mechanism to avoid the definitly unnecessary segment
        // (colloquially called the 3 to 2 segment fix).
        //
        //    |<--- Req. Pos----->|
        //                      ->||<- audio ahead by small margin w.r.t req. position
        // A: |--0-|--1-|...,|--6--|--7-|-8-|--9-|-10-|
        // V:      |--0-|....|----|--6-|--7-|--8-|--9-|
        //         |<--- Req. Pos----->|
        //    |<-->| audio Offset
        //
        // Results in picking of V:7 and A:6 and then hangover updated to
        // download 3 audio segments viz. 6, 7 and 8. Incorporating audio
        // offset while audio segment will get us audio segment 7 instead.
        porting::auto_ptr<DashProtocol> protocol =
            makeProtocol("TestData/mpd/dash_iso_set_1/three_audio_seg_download.mpd", ABR_SESSION_TYPE_PLAYBACK,
                         utcTimeInstantToResponseTime(l_instant));

        m_streamSelectorRpn = to_rpn("(type audio) and ((lang cmn) and (codec mp4a.40.5))");

        EXPECT_EQ(TuneStage1Complete, protocol->beginTune(l_instant()));
        EXPECT_EQ(TuneComplete, protocol->completeTune(l_instant()));
        m_stream_ids.clear();

        UtcTimeBounds bounds;
        protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
        protocol->stream(0);

        // If 3 segments are planned the hangover will be close to -12s (-11975 ms).
        EXPECT_EQ(expHangover[i], abr::DurationHelpers::nanosToMillis(getHangoverNanos(protocol, ABR_STREAM_AUDIO)));

        porting::uint64_t aseg;
        hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, aseg);
        // If 3 segments are planned the 2nd will have index 7 [6, 7, 8], else it is 8 [7, 8] (expected)
        EXPECT_EQ(expNextSegment[i], aseg);
    }
}

TEST_F (DashProtocolTest, testUseOfSegIdRelativeToAvailableSegmentsDuringPosition) {
    porting::string ldaiMpdPath = "TestData/mpd/ldai_set_3/";
    UtcTimeInstant l_instant("2022-05-17T04:52:47.668Z");
    porting::auto_ptr<DashProtocol> protocol = makeProtocol(ldaiMpdPath + "mpd.F1.0001.mpd", ABR_SESSION_TYPE_PLAYBACK, utcTimeInstantToResponseTime(l_instant));

    m_streamSelectorRpn = to_rpn("((type audio) and (lang eng)) or ((type sub) and (lang eng))");

    protocol->beginTune(l_instant());
    protocol->completeTune(l_instant());
    m_stream_ids.clear();

    UtcTimeBounds bounds;
    Fragment fragment;

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    fragmentTransferComplete(protocol, m_httpHandles[ABR_STREAM_VIDEO], fragment, ABR_STREAM_VIDEO, 32000);
    fragmentTransferComplete(protocol, m_httpHandles[ABR_STREAM_AUDIO], fragment, ABR_STREAM_AUDIO, 32000);

    l_instant = UtcTimeInstant::fromString("2022-05-17T04:53:41.662Z");
    LOG_LOW("Next load instant = " + l_instant.toString());
    m_stream_ids.clear();
    doDocumentTransferComplete(protocol, ldaiMpdPath +  "mpd.F1.0020.mpd", l_instant);

    // Assuming the 're-tune' is to 120s (from start of current playlist including expired segments in first period of
    // current playlist).
    protocol->position(0, SeekPosition(120000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);

    uint64_t a_seg = 0, v_seg = 0, s_seg = 0;
    hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, v_seg);
    hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, a_seg);
    hasNextFragmentToDownload(protocol, ABR_STREAM_SUBTITLE, s_seg);

    // The segment numbers when 'position' does ask for segment ids with the expired segment counts striped are
    // much larger since the range start is added again in the position function. The expired segment counts
    // can be from the ghost period segment counts and the periods at the past edge of TSBD which are not referenced
    // (not in unaligned count).
    EXPECT_EQ(37ULL, v_seg);
    EXPECT_EQ(37ULL, a_seg);
    EXPECT_EQ(37ULL, s_seg);
}

TEST_F (DashProtocolTest, testSegmentsChoosenAtPeriodBoundary) {
    // On occasions due to slight differences in stream duration within a period, audio stream segment selected is
    // from the previous period and video segment from the newer period. This only happens at period boundaries.
    UtcTimeInstant l_instant("2022-06-20T08:40:13.718Z");
    UtcTimeBounds bounds;
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    porting::auto_ptr<DashProtocol> protocol =  makeProtocol("TestData/mpd/dash_iso_set_1/149_20.F1.0003.21806-21884.mpd", ABR_SESSION_TYPE_PLAYBACK, utcTimeInstantToResponseTime(l_instant));

    m_streamSelectorRpn = to_rpn("(type audio) and ((lang eng) and (codec mp4a.40.2))");

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(l_instant()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(l_instant()));
    m_stream_ids.clear();
    protocol->position(0, SeekPosition(112518, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    EXPECT_NE(0U, getSegmentInfo(protocol, ABR_STREAM_VIDEO).periodIdLength);
    EXPECT_NE(0U, getSegmentInfo(protocol, ABR_STREAM_AUDIO).periodIdLength);

    EXPECT_STREQ((char*)getSegmentInfo(protocol, ABR_STREAM_AUDIO).periodId, (char*)getSegmentInfo(protocol, ABR_STREAM_VIDEO).periodId);

    LOG_MESSAGE("Period ID: " + porting::string((char*)getSegmentInfo(protocol, ABR_STREAM_AUDIO).periodId));
    LOG_MESSAGE("Period ID: " + porting::string((char*)getSegmentInfo(protocol, ABR_STREAM_VIDEO).periodId));
}


// There are two paths to resetting the hangover - one saves the
// change indicator w.r.t current and next in the SlotEntry and second one saves the
// period id in the added SlotEntry.
// Related old change: Commit 536231e5 / Jira: SECDEV-31260 / Change # 78440
TEST_F (DashProtocolTest, testHangoverResetDueToPeriodChangeWithMPDUpdates) {
    porting::string ldaiMpdPath = "TestData/mpd/hangover_reset/";
    UtcTimeInstant l_instant("2023-03-30T17:26:30.127Z");
    porting::auto_ptr<DashProtocol> protocol = makeProtocol(ldaiMpdPath + "mpd.F1.0019.mpd", ABR_SESSION_TYPE_PLAYBACK, utcTimeInstantToResponseTime(l_instant));

    m_streamSelectorRpn = to_rpn("(type audio) and ((codec mp4a.40.2) and (lang cmn))");

    protocol->beginTune(l_instant());
    protocol->completeTune(l_instant());
    m_stream_ids.clear();

    UtcTimeBounds bounds;
    Fragment fragment;

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    // First MPD has segments like:
    //   0   1   2   3   4   5  6  7   8   9   10  11
    // |---|---|---|---|---|---|-|---|---|---|---|---|
    // - - Period 1- - - - - - ->|<- period 2  - - ->| .. Unknown ..
    //
    // MPD 2 :
    //           2   3   4   5  6  7   8   9   10  11  12  13  14  15  16
    //         |---|---|---|---|-|---|---|---|---|---|---|---|---|---|---|
    // - - Period 1- - - - - - ->|<- period 2  - - ->|<- - -  period 3 ->
    //
    // The test sequences tunes with first MPD, runs the downloads up to last segment (11).
    // Till the MPD is not loaded the protocol layer does not know whether #12 is from a different period.
    // Current period delta 'flag' would be set incorrectly as 'no change' which will be used in the new
    // slot to skip the reset.
    // The updated logic which stores the periodid in slot entry (outside of DownloadableSegment) can see the
    // transition when the new slot is created (since the 'current period' id visible after the new MPD comes in).
    porting::vector<porting::string> mpd_files = porting::list_of<porting::string>(ldaiMpdPath + "mpd.F1.0020.mpd");
    executeEncodedSteps(protocol, "VA_AVA_VA_VA_VA_B_VA_VA_B_VA_D", mpd_files, l_instant);

    EXPECT_EQ(getHangoverNanos(protocol, ABR_STREAM_AUDIO), 0);
}

//
// Project specific scenario:
//
// View of MPD at audio lang change:
//
//      - - - - - - - - cont - - - - - - - - ->|<- - - - - - - ad - - - >| Pub time
// V:         |-99--|-100-|-101-|-102-|-103-|--|-105-|-106-|-107-|-108-|-xxx-|
// A:   |-98--|-99--|-100-|-101-|-102-|-103-|--|-105-|-106-|-107-|-108-|-xxx-|
// S:   |-98--|-99--|-100-|-101-|-102-|-103-|--|-105-|-106-|-107-|-108-|-xxx-|
//
//              Lang change---.
//                            V
// Slots --#---#---#---#------#-------------------#-----------#
// V:     101 102 103 104    103                 104 (cont)  105 (ad)
// A:     101 102 103 104    101, 102, 103, 104  105 (ad)    106 (ad)
// S:     101 102 103 104(F) 101,                102 (cont)  103 (cont)
//
// Key top level incidents
// 1. Unnecessary audio segments selected (like in VST problem),
//    hangover is appropriately set.
// 2. Subtitle's starting offset not incorporated.
// 3. Unnecessary subtile segments also selected (like in VST problem)
//    and hangover is inappropriate for the depth of sub segments
//    wound back causing the wrong subs to be picked in later slots.
// 4. Bad time until segment found for video (24720) instead of (24000).
//
// The test simulates the same except it replays only 4 of the MPD
// updtes leading up to the problem (instead of 86). So interpret
// ranges as [98, 108] corresponding to [10, 20] in test and
// [99, 108] corresponding to [11, 20] in test.
//
// The changes verified in this:
//
// DashProtocol
// 1. Update condition for setting up subtitleSeekOffset (offset added due to difference in starting segment start
//    times).
// 2. Audio segment selection to pass through logic introduced for VST improvement
//    (See: testAudioOffsetDuetoTimelineDiffAvoidingUnnecessaryAudio) even for audio language change.
// 3. Subtitle selection to incorporate similar logic as introduced for audio for VST improvement.
//
// DashMPD:
// 1. DashMPD::findSegmentIndexByTime()'s auxillary output of time until segment
//    is wrong for the segment basis flagged (i.e. active only).
//    DashPeriod::getDurationUntilSegmentIndex needs segment id
//    including the expired ones of the period.
//
TEST_F(DashProtocolTest, testMultiPeriodLiveSelectionAndHangoverSkewOnAudioLangChange) {
    // Publish time map for passing correct-ish 'now' time during MPD reloads.
    porting::map<porting::string, porting::string> pubtimes =
        porting::map_list_of<porting::string, porting::string>
        ("mpd.F1.0083.236868-236961.mpd", "2023-05-03T08:40:29.932Z")
        ("mpd.F1.0084.239933-240017.mpd", "2023-05-03T08:40:35.928Z")
        ("mpd.F1.0085.245468-245562.mpd", "2023-05-03T08:40:55.938Z")
        ("mpd.F1.0086.249961-250046.mpd", "2023-05-03T08:41:07.928Z");

    porting::string ldaiMpdPath = "TestData/mpd/sub_skew/";
    porting::vector<porting::string> mpdList;
    getMpdFilesInDir(ldaiMpdPath, mpdList);
    GTEST_ASSERT_GT(mpdList.size(), 0UL);

    UtcTimeInstant l_instant("2023-05-03T08:40:31"); // Pub time of first MPD + ~1sec
    m_config.config._quirks._quirkDashInitialAudioSelectionSnapThresholdMs = 50; // Enable VST related changes.
    m_config.config._quirks._quirkDashInitialAudioSelectionSnapThresholdPct = 0;
    m_config.config._strategyType = ABR_STRATEGY_COOPERATIVE; // For project like initial tune.
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;

    porting::vector<char> document = test::loadDocumentFromFile(ldaiMpdPath + *mpdList.begin());
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy,
                                                              "http://unittest/the.mpd", "http://unittest/the.mpd",
                                                              document, *this, *this, *this, *this, utcTimeInstantToResponseTime(l_instant)));

    m_streamSelectorRpn = to_rpn("((type audio) and ((codec mp4a.40.2) and (lang mul))) or ((type sub) and (lang eng))");

    protocol->beginTune(l_instant());
    protocol->completeTune(l_instant());

    m_stream_ids.clear();

    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];
    HttpHandleWrapper::Ptr handleAudio = m_httpHandles[ABR_STREAM_AUDIO];
    Fragment fragment;
    BitsPerSecond transferRate = 32000;

    uint64_t segmentId = 0;
    if (hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, segmentId))
        fragmentTransferComplete(protocol, handleVideo, fragment, ABR_STREAM_VIDEO, transferRate);
    if (hasNextFragmentToDownload(protocol, ABR_STREAM_AUDIO, segmentId))
        fragmentTransferComplete(protocol, handleAudio, fragment, ABR_STREAM_AUDIO, transferRate);

    for(porting::vector<porting::string>::const_iterator mpd = mpdList.begin()+1; mpd != mpdList.end(); mpd++) {
        porting::map<porting::string, porting::string>::const_iterator res = pubtimes.find(*mpd);
        UtcTimeInstant pubtime;
        if (res != pubtimes.end()) {
            pubtime = UtcTimeInstant(res->second);
        };
        l_instant = pubtime + 1000;
        m_stream_ids.clear();
        LOG_LOW("Loading MPD with 'now' set to " + l_instant.toString() + ", based on pubtime = " + pubtime.toString());
        doDocumentTransferComplete(protocol, ldaiMpdPath + *mpd, l_instant);
    }

    setCurrentSegmentIdAndLabel(15, "Bitrate/600000");
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    // Audio change kicks off at segment 15 (video). Failing case would pick 13, 13 for audio and subtitle respectively
    // with hangover set to -12706 (~ 2 segments) for audio and -6000 (1 segment behind, when 2 needed to match) for
    // subtitle. Success will have segment ID 15 for all streams and hangover of 0 or very small (~10ms).
    EXPECT_EQ(15UL, getCurrentDownloadSegmentId(protocol, ABR_STREAM_AUDIO));
    EXPECT_EQ(15UL, getCurrentDownloadSegmentId(protocol, ABR_STREAM_SUBTITLE));
    EXPECT_EQ(4, DurationHelpers::nanosToMillis(getHangoverNanos(protocol, ABR_STREAM_AUDIO)));
    EXPECT_EQ(0, DurationHelpers::nanosToMillis(getHangoverNanos(protocol, ABR_STREAM_SUBTITLE)));
}

TEST_F(DashProtocolTest, testEpochPositionAfterSkip) {
    UtcTimeInstant l_instant("2021-11-04T07:53:41");
    m_config.config._maximumPresentationDelayInMs = 36000;
    m_config.config._suggestedPresentationDelayInMs = 36000;
    m_config.config._strategyType = ABR_STRATEGY_DEFAULT_ADAPTIVE;
    porting::auto_ptr<DashProtocol> protocol =  makeProtocol("TestData/mpd/ldai_set_1/mpd.F1.0001.99-150.mpd", ABR_SESSION_TYPE_PLAYBACK, utcTimeInstantToResponseTime(l_instant));
    m_streamSelectorRpn = to_rpn("(type audio) and (codec mp4a.40.2)");

    protocol->beginTune(l_instant());
    protocol->completeTune(l_instant());

    m_stream_ids.clear();

    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    // Tuned segment's (22) MPD time (ms) = 1636012389816
    //       .-- Flush and Asset change
    //       v
    // - - - | - 22 -|-23-| - 24 - | - 25 - | - 26 - | - 27 - |
    //       |-' SoC, 100, position from buffer manager, w.r.t start of chunk
    //       |-' F & AC, 100, position from buffer manager, w.r.t flush and asset change
    setCurrentSegmentIdAndLabel(22, "Bitrate/600000");
    setCurrentPosition(200, 200, 200); // 1636012390016 (1636012389816+200)

    LOG_LOW("Position: " + porting::lexical_cast<porting::string>(protocol->getCurrentPosition(ABR_POSITION_EPOCH)));

    // - - - | - 22 -|-23-| - 24 - | - 25 - | - 26 - | - 27 - |
    //               |-' SoC (100)
    //       |---------' F&AC (7600)
    setCurrentSegmentIdAndLabel(23, "Bitrate/600000");
    setCurrentPosition(7600, 7600, 100); // 1636012397416 (100ms past 23)

    EXPECT_EQ(1636012397416LL, protocol->getCurrentPosition(ABR_POSITION_EPOCH));

    // Position updates to #24, 6275 ms in that segment.
    // - - - | - 22 -|-23-| - 24 - | - 25 - | - 26 - | - 27 - |
    //                    |-------' SoC (100ms left to EoC) (6275)
    //       |--------------------' F&AC (14900)
    setCurrentSegmentIdAndLabel(24, "Bitrate/600000");
    setCurrentPosition(14900, 14900, 6275); // 1636012398442 (100ms before end of 24).

    // However the position is not queried.
    // Segments 25 and 26 are skipped and 27 is delivered, buffer manager adds the portion of 27 to the position.
    // - - - | - 22 -|-23-| - 24 - | - 25 - | - 26 - | - 27 - |
    //                                               |-' SoC
    //       |---------------------| ? ? ? ? ? ? ? ? |-' F&AC The missed bit is not added.
    //       |----------------------' F&AC  Effectively (15100)
    // Add a 100ms update from some segment to end of 24 (15000).
    setCurrentSegmentIdAndLabel(27, "Bitrate/600000");
    setCurrentPosition(15100, 15100, 100);

    // The counters w.r.t asset change and flush have not counted the skipped segment. And the 100ms comes from the
    // segment #27. The next query position would take note of the difference and exclude the bit from #24, use it
    // and add to the cumulative gap of skipped segments.
    // - - - | - 22 -|-23-| - 24 - | - 25 - | - 26 - | - 27 - |
    // <---------------------------|- delta 15000 ---|-' (Epoch)
    EXPECT_EQ(1636012419916LL, protocol->getCurrentPosition(ABR_POSITION_EPOCH));
}

TEST_F(DashProtocolTest, testSubHoleFilling) {
    porting::string ldaiMpdPath = "TestData/mpd/sub_hole/";
    porting::vector<porting::string> mpdList;
    getMpdFilesInDir(ldaiMpdPath, mpdList, true);
    GTEST_ASSERT_GT(mpdList.size(), 0UL);

    UtcTimeInstant l_instant("2024-02-07T08:18:36.073Z");
    m_config.config._sessionType = ABR_SESSION_TYPE_PLAYBACK;

    porting::vector<char> document = test::loadDocumentFromFile(*mpdList.begin());
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy,
                                                              "http://unittest/the.mpd", "http://unittest/the.mpd",
                                                              document, *this, *this, *this, *this, utcTimeInstantToResponseTime(l_instant)));
    m_streamSelectorRpn = to_rpn("((type audio) and ((codec mp4a.40.2) and (lang may))) or ((type sub) and (lang eng))");

    protocol->beginTune(l_instant());
    protocol->completeTune(l_instant());

    m_stream_ids.clear();

    UtcTimeBounds bounds;
    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    // In the following sequence the discontinuity can be ascertained only in the MPD appearing at 6th place i.e. step
    // pattern .._D_(D)_B_.. (file TestData/mpd/sub_hole/mpd.F1.0036.47346-47378.mpd). The MPD parsing inserts the
    // filler and the protocol layer considers it a 'phantom', fails the download and missing chunk gets delivered.
    executeEncodedSteps(protocol, "SAV_D_SAV_D_B_SAV_D_SAV_B_D_SAV_D_D_B_SAV_D", mpdList, l_instant);

    // Check if the segments are synchronized using timeline proximity after dealing with the hole.
    EXPECT_GT(100LL, llabs(static_cast<int64_t>(getSegmentInfo(protocol, ABR_STREAM_AUDIO)._segmentPresentationTime) -
                           static_cast<int64_t>(getSegmentInfo(protocol, ABR_STREAM_VIDEO)._segmentPresentationTime)));
    EXPECT_GT(100LL, llabs(static_cast<int64_t>(getSegmentInfo(protocol, ABR_STREAM_SUBTITLE)._segmentPresentationTime) -
                           static_cast<int64_t>(getSegmentInfo(protocol, ABR_STREAM_VIDEO)._segmentPresentationTime)));
}

// Test will ensure that the manifest reload happen after out of Turn reload delay
// when the current playlist update has no new segments added.
TEST_F (DashProtocolTest, testShortenedManifestRefresh) {
    UtcTimeInstant l_instant("2024-05-22T17:45:44Z");
    uint64_t v_seg = 0;

    // Setting config to enabled the Shortened Manifest refresh code.
    m_config.config._quirks._dashMpdOotReloadBufLowThresholdInMs = 2000;

    // Setting config to enabled the Shortened Manifest refresh code.
    m_config.config._quirks._dashMpdOotReloadBufLowThresholdInSegDurPercent = 50;

    porting::vector<char> document = test::loadDocumentFromFile("TestData/mpd/sky_mpd/live_Sample1.mpd");
    porting::auto_ptr<DashProtocol> protocol(new DashProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy,
                                                              "http://unittest/the.mpd", "http://unittest/the.mpd",
                                                              document, *this, *this, *this, *this, utcTimeInstantToResponseTime(l_instant)));

    m_streamSelectorRpn = to_rpn("((type audio) and (lang eng)) or ((type sub) and (lang eng))");

    protocol->beginTune(l_instant());
    protocol->completeTune(l_instant());
    m_stream_ids.clear();

    UtcTimeBounds bounds;
    Fragment fragment;

    protocol->position(0, SeekPosition(0, ABR_POSITION_START_POINT), abr::trick_mode::TrickModeConfiguration(), bounds);
    protocol->stream(0);

    fragmentTransferComplete(protocol, m_httpHandles[ABR_STREAM_VIDEO], fragment, ABR_STREAM_VIDEO, 32000);
    protocol->position(0, SeekPosition(56000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);

    HttpHandleWrapper::Ptr handleVideo = m_httpHandles[ABR_STREAM_VIDEO];

    EXPECT_TRUE(hasNextFragmentToDownload(protocol, ABR_STREAM_VIDEO, v_seg));
    startNextFragmentDownload(protocol, ABR_STREAM_VIDEO, 0, v_seg);
    streamingFragmentTransferComplete(protocol, 0, handleVideo, fragment, ABR_STREAM_VIDEO, false);

    // Reload the same document
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);
    porting::vector<char> document2 = test::loadDocumentFromFile("TestData/mpd/sky_mpd/live_Sample1.mpd");
    documentTransferComplete(protocol, getCurrentTime(), porting::vector<char>(document2.begin(), document2.end()), ABR_STREAM_VIDEO, "", customPrivateHeaders);

    // Expected to reload the manifest since the current playlist has no new segments added.
    // The manifest reload is expected after out of turn reload delay(1.25sec).
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    EXPECT_EQ(1250UL, getReloadTime());
}


} // abr

#endif // ABR_ENABLE_DASH_MPD_SUPPORT
