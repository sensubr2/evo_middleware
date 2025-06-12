 /*
 * Copyright (c) 2011: NDS Limited 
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

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "DownloadReceiver.h"
#include "AssetDetail.h"
#include "ChunkDownloadInitialiser.h"
#include "DownloadableSegment.h"
#include "LabelStreams.h"
#include "DownloadM3u8FileParser.h"
#include "FileParserBase.h"

using namespace legacy_abr;

DownloadReceiver::DownloadReceiver(
    DEPRECATED_ABR_SESSION session,
    BaseSystemCounter &systemCounter,
    ReceiverCallback &callback,
    BaseBandwidthPolicy &bandwidthPolicy,
    ContentDownloader &contentDownloader,
    BaseChunkPreprocessor &chunkPreprocessor,
    BaseDeliveryQueue &deliveryQueue,
    StreamStatistics &streamStatistics,
    deliverer::DeliveryClock &deliveryClock,
    const StreamReferencePoint &streamReferencePoint,
    DeliveryMode &deliveryMode,
    SyncContextFactory &flushContextFactory,
    SyncContextFactory &abandonContextFactory,
    const DEPRECATED_ABR_SESSION_CONFIG &config,
    InterruptibleSleepBase& sleeper,
    bool supportMultipleStreamDownloads,
    ChunkSegmenterProvider &segmenterProvider) : BufferReceiver(
        session,
        systemCounter,
        callback,
        bandwidthPolicy,
        contentDownloader,
        chunkPreprocessor,
        deliveryQueue,
        streamStatistics,
        deliveryClock,
        streamReferencePoint,
        deliveryMode,
        flushContextFactory,
        abandonContextFactory,
        config,
        sleeper,
        supportMultipleStreamDownloads,
        segmenterProvider) {
}

unsigned long DownloadReceiver::getSelectedBitrate() const {

    unsigned long bitrate = 0;
    
    // Get a copy of the subchannel details
    AssetDetailType::ReadAccess assetDetail(getAssetDetail());
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> subchanDetails = static_cast<const AssetDetailType::ResourceType &>(assetDetail)->getSubchannelDetails();
    
    // Invoke the refresh callback to give the host app a chance to indicate its preferred subchannel
    getReceiverCallback().refreshSubchannelsCallback(&subchanDetails[0], subchanDetails.size(), getDeliveryQueue().getEstimatedSegmentDuration());

    //Find the selected bitrate
    for(porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>::const_iterator iter = subchanDetails.begin(); iter != subchanDetails.end() && !bitrate; ++iter){
        if (iter->_canBeSelected) {
            bitrate = iter->_bitrate;
        }
    }

    return bitrate;
}



porting::shared_ptr<FileParserBase> DownloadReceiver::getFileParser(const porting::string &fileLocation, const porting::string &fileName,
                                                                  unsigned long livePointGuardMs, const short ptsBurstAdaptationMs) {
    if (BufferReceiver::getFileParser().get()) {
        m_nextSegment = BufferReceiver::getSegmentCount()->getNextSegmentNumber();
    } else {
        m_nextSegment = -1;
    }
     return porting::shared_ptr<FileParserBase>(static_cast<FileParserBase*>(new m3u8::DownloadM3u8FileParser(fileLocation, fileName,MANIFEST_M3U8, livePointGuardMs, ptsBurstAdaptationMs)));
 }

DEPRECATED_ABR_STATUS DownloadReceiver::readPointerFile(const porting::string &channelPath, const porting::string &ptrFile, const porting::string &binaryPtrFile, TuningResult &result) {

    // Do the usual readPointerFile shenanigans
    DEPRECATED_ABR_STATUS abrStatus = BufferReceiver::readPointerFile(channelPath, ptrFile, binaryPtrFile, result);

    if (abrStatus == DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) {

        // We need to determine if we are in start or resume mode, we can do this  
        // by querying the locality of the manifest file
        int localThreshold = 0;
        bool isLocal = true;
        int locality = getReceiverCallback().checkUrlProximity(ptrFile.c_str(), &localThreshold);
        if (locality > localThreshold) {
            // The manifest file is remote, fresh session
            isLocal = false;
        }
        if (abrStatus == DEPRECATED_ABR_STATUS_NOT_A_PROBLEM) {

            // Find the total number of chunks in the asset

            const unsigned long bitrate = getSelectedBitrate();
            const porting::string labelledBitrate = Label::fromBitrate(bitrate);
            
            // Initialise a download progress object
            porting::auto_ptr<legacy_abr::m3u8::DownloadProgress> downloadProgress(new legacy_abr::m3u8::DownloadProgress(BufferReceiver::getFileParser(),
                                                                                                            getSystemCounter().get(),
                                                                                                            labelledBitrate));

            trick_mode::TrickModeConfiguration defaultTrickModeConfiguration;
            seek(static_cast<int>(downloadProgress->getSeekPositionMs(getSubChannel().getLabelledBitrate(),m_nextSegment)), DEPRECATED_ABR_POSITION_START_POINT, true, defaultTrickModeConfiguration);
            
            // Use the delivery queue to pass it to the deliverer
            porting::shared_ptr<Chunk> chunk(new ChunkDownloadInitialiser(getCurrentSegment(),
                                                                        Chunk::DOWNLOAD_ONLY,
                                                                        downloadProgress));
            getChunkPreprocessor().acceptChunk(chunk);
        }
    }

    return abrStatus;
}

#endif

