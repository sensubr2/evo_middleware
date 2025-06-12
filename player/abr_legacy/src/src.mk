#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
###############################################################################

COMPONENT_C_FILES := ABR.cpp
COMPONENT_C_FILES += ABRBridgeBase.cpp
COMPONENT_C_FILES += ABRBridgeFactory.cpp
COMPONENT_C_FILES += ABRBridgeNDS.cpp
COMPONENT_C_FILES += AbandonChunk.cpp
COMPONENT_C_FILES += AccessUnitDeliverer.cpp
COMPONENT_C_FILES += AdtsFinder.cpp
COMPONENT_C_FILES += AssetDetail.cpp
COMPONENT_C_FILES += AssetTimeline.cpp
COMPONENT_C_FILES += AssetTimelineResolver.cpp
COMPONENT_C_FILES += AudioFrameHeaderParser.cpp
COMPONENT_C_FILES += AudioSegmentParser.cpp
COMPONENT_C_FILES += AudioSegmentSplitter.cpp
COMPONENT_C_FILES += BandwidthPolicy.cpp
COMPONENT_C_FILES += BandwidthPolicyState.cpp
COMPONENT_C_FILES += BinaryPointerFileAssetDetail.cpp
COMPONENT_C_FILES += BinaryPointerFileParser.cpp
COMPONENT_C_FILES += BitstreamCommon.cpp
COMPONENT_C_FILES += BufferDeliverer.cpp
COMPONENT_C_FILES += BufferReceiver.cpp
COMPONENT_C_FILES += CallbackDebugger.cpp
COMPONENT_C_FILES += CallbackInstance.cpp
COMPONENT_C_FILES += Chunk.cpp
COMPONENT_C_FILES += ChunkDownloadInitialiser.cpp
COMPONENT_C_FILES += ChunkFlushTrigger.cpp
COMPONENT_C_FILES += ChunkSendInfo.cpp
COMPONENT_C_FILES += ChunkPreprocessor.cpp
COMPONENT_C_FILES += ChunkTsDemux.cpp
COMPONENT_C_FILES += ContentDownloader.cpp
COMPONENT_C_FILES += ContiguousBuffer.cpp
COMPONENT_C_FILES += DashAdaptationSet.cpp
COMPONENT_C_FILES += DashCommon.cpp
COMPONENT_C_FILES += DashFileAssetDetail.cpp
COMPONENT_C_FILES += DashFileParser.cpp
COMPONENT_C_FILES += DashInitSegment.cpp
COMPONENT_C_FILES += DashMPD.cpp
COMPONENT_C_FILES += DashPeriod.cpp
COMPONENT_C_FILES += DashRepresentation.cpp
COMPONENT_C_FILES += DashSegmentInfo.cpp
COMPONENT_C_FILES += DashSegmentList.cpp
COMPONENT_C_FILES += DashSegmentTemplate.cpp
COMPONENT_C_FILES += DecryptionKey.cpp
COMPONENT_C_FILES += DelivererContextLoop.cpp
COMPONENT_C_FILES += DeliveryClock.cpp
COMPONENT_C_FILES += DeliveryMode.cpp
COMPONENT_C_FILES += DeliveryQueue.cpp
COMPONENT_C_FILES += DownloadableSegment.cpp
COMPONENT_C_FILES += DownloadDeliverer.cpp
COMPONENT_C_FILES += DownloadProgress.cpp
COMPONENT_C_FILES += DownloadReceiver.cpp
COMPONENT_C_FILES += EcmDetails.cpp
COMPONENT_C_FILES += EnableSupportedFormats.cpp
COMPONENT_C_FILES += ExtMediaStreamData.cpp
COMPONENT_C_FILES += FileParserBase.cpp
COMPONENT_C_FILES += H264PictureFinder.cpp
COMPONENT_C_FILES += ID3TagParser.cpp
COMPONENT_C_FILES += IFrameSegmenter.cpp
COMPONENT_C_FILES += IFrameTrickModeFilter.cpp
COMPONENT_C_FILES += IndexManager.cpp
COMPONENT_C_FILES += InitializationVector.cpp
COMPONENT_C_FILES += InterruptibleSleep.cpp
COMPONENT_C_FILES += IsoBmffBox.cpp
COMPONENT_C_FILES += IsoBmffBoxDefs.cpp
COMPONENT_C_FILES += IsoBmffFileDeliverer.cpp
COMPONENT_C_FILES += IsoBmffFileSegmenter.cpp
COMPONENT_C_FILES += IsoBmffFragment.cpp
COMPONENT_C_FILES += IsoBmffSegmentParser.cpp
COMPONENT_C_FILES += LabelStreams.cpp
COMPONENT_C_FILES += M3u8Common.cpp
COMPONENT_C_FILES += M3u8ContentLoader.cpp
COMPONENT_C_FILES += M3u8DocumentScope.cpp
COMPONENT_C_FILES += M3u8ExtIFrameStreamInfRepresentation.cpp
COMPONENT_C_FILES += M3u8ExtMediaRepresentation.cpp
COMPONENT_C_FILES += M3u8ExtStreamInfRepresentation.cpp
COMPONENT_C_FILES += M3u8FileAssetDetail.cpp
COMPONENT_C_FILES += M3u8FileParser.cpp
COMPONENT_C_FILES += M3u8MediaSource.cpp
COMPONENT_C_FILES += M3u8MediaSourceSet.cpp
COMPONENT_C_FILES += M3u8MediaSourceUriTagData.cpp
COMPONENT_C_FILES += M3u8ParserErrorHandler.cpp
COMPONENT_C_FILES += M3u8PlaylistUriTagData.cpp
COMPONENT_C_FILES += M3u8Representation.cpp
COMPONENT_C_FILES += M3u8RepresentationSet.cpp
COMPONENT_C_FILES += M3u8Tag.cpp
COMPONENT_C_FILES += M3u8TagDetails.cpp
COMPONENT_C_FILES += M3u8UriBuilder.cpp
COMPONENT_C_FILES += MemoryManagement.cpp
COMPONENT_C_FILES += ParserRegister.cpp
COMPONENT_C_FILES += PCR.cpp
COMPONENT_C_FILES += PcrSegmenter.cpp
COMPONENT_C_FILES += PesFinder.cpp
COMPONENT_C_FILES += PMT.cpp
COMPONENT_C_FILES += PointerFileAssetDetail.cpp
COMPONENT_C_FILES += PointerFileParser.cpp
COMPONENT_C_FILES += PortableObjects.cpp
COMPONENT_C_FILES += PortableObjectsNoBoost.cpp
COMPONENT_C_FILES += PortableObjectsNoStl.cpp
COMPONENT_C_FILES += PortableObjectsXML.cpp
COMPONENT_C_FILES += PortableObjectsXMLImplPugi.cpp
COMPONENT_C_FILES += PositionResolutionData.cpp
COMPONENT_C_FILES += PreprocessInfo.cpp
COMPONENT_C_FILES += pugixml.cpp
COMPONENT_C_FILES += RegisterParserBase.cpp
COMPONENT_C_FILES += RoughDurationSegmenter.cpp
COMPONENT_C_FILES += ScatterCursor.cpp
COMPONENT_C_FILES += SeekRequest.cpp
COMPONENT_C_FILES += SeekResponse.cpp
COMPONENT_C_FILES += Segment.cpp
COMPONENT_C_FILES += SegmentCount.cpp
COMPONENT_C_FILES += SegmentDeliverer.cpp
COMPONENT_C_FILES += Segmenter.cpp
COMPONENT_C_FILES += SegmentIdAndOffsetMs.cpp
COMPONENT_C_FILES += SegmentParserBase.cpp
COMPONENT_C_FILES += SegmentRange.cpp
COMPONENT_C_FILES += SimpleTsDemux.cpp
COMPONENT_C_FILES += SmoothTrickModeFilter.cpp
COMPONENT_C_FILES += SoftwarePCR.cpp
COMPONENT_C_FILES += StandardMalloc.cpp
COMPONENT_C_FILES += StartCodeFinder.cpp
COMPONENT_C_FILES += StatusChangePublisher.cpp
COMPONENT_C_FILES += StreamAnalysisData.cpp
COMPONENT_C_FILES += StreamReferencePoint.cpp
COMPONENT_C_FILES += StreamStatistics.cpp
COMPONENT_C_FILES += StringOverlay.cpp
COMPONENT_C_FILES += SubChannel.cpp
COMPONENT_C_FILES += SubtitleSegmentParser.cpp
COMPONENT_C_FILES += SubtitleSegmentSplitter.cpp
COMPONENT_C_FILES += SyncContext.cpp
COMPONENT_C_FILES += SyncContextFactory.cpp
COMPONENT_C_FILES += SystemCounter.cpp
COMPONENT_C_FILES += TextParser.cpp
COMPONENT_C_FILES += TSFlowController.cpp
COMPONENT_C_FILES += TSPacket.cpp
COMPONENT_C_FILES += TSSegmentParser.cpp
COMPONENT_C_FILES += UnsegmentedChunk.cpp
COMPONENT_C_FILES += UnsegmentedChunkSegmenter.cpp
COMPONENT_C_FILES += Uri.cpp
COMPONENT_C_FILES += UrlBuilder.cpp
COMPONENT_C_FILES += UrlBuilderFactory.cpp
COMPONENT_C_FILES += UserCallLogger.cpp
COMPONENT_C_FILES += UtcTimeInstant.cpp
COMPONENT_C_FILES += WebVTTSubtitleParser.cpp
COMPONENT_C_FILES += DownloadM3u8FileParser.cpp


###################
# End of Makefile #
###################
