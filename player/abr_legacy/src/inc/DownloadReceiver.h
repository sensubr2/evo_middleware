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
#ifndef BUFFERRECEIVERDOWNLOADER_H
#define BUFFERRECEIVERDOWNLOADER_H

#include "BufferReceiver.h"
#include "DownloadProgress.h"

namespace legacy_abr {

/**
 * DownloadReceiver is an extension of BufferReceiver that knows how to generate a DASH MPD
 * (via the fileParser) that is then passed to the DownloadDeliverer.
 *
 * It is the responsibility of the DownloadDeliverer to update the DASH MPD as it persists
 * segments locally via the host app
 */
class DownloadReceiver : public BufferReceiver {

public:

    /**
     * Constructor
     * @see{BufferReceiver::BufferReceiver} for parameters
     */
    DownloadReceiver(DEPRECATED_ABR_SESSION session,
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
        InterruptibleSleepBase &sleeper,
        bool supportMultipleStreamDownloads,
        ChunkSegmenterProvider &segmenterProvider);


protected:

    /**
     * @see{BufferReceiver::readPointerFile}.
     */
    virtual DEPRECATED_ABR_STATUS readPointerFile(const porting::string &channelPath, const porting::string &ptrFile, const porting::string &binaryPtrFile, TuningResult &result);

    /**
     * @see{BufferReceiver::getFileParser}.
     */
    porting::shared_ptr<FileParserBase> getFileParser(const porting::string &fileLocation, const porting::string &fileName,
                                                    unsigned long livePointGuardMs, const short ptsBurstAdaptationMs);

private:

    /**
     * Work out the currently selcted bitrate.
     * @return The selected bitrate
     */
    unsigned long getSelectedBitrate() const;

    /**
     * @brief m_nextSegment holds the last downloaded segment just in case the manifest
     * is reloaded due to a redirection
     */
    Primitive<int> m_nextSegment;
};

} // namespace abr

#endif

