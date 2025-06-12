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
COMPONENT_C_FILES += ABRBridgeCommon.cpp
COMPONENT_C_FILES += ABRBridgeFactory.cpp
COMPONENT_C_FILES += AbrLoggingManager.cpp
COMPONENT_C_FILES += AbrLoggingHelpers.cpp
COMPONENT_C_FILES += AccessUnitDispatcher.cpp
COMPONENT_C_FILES += AdaptiveTimeoutModel.cpp
COMPONENT_C_FILES += AdtsFinder.cpp
COMPONENT_C_FILES += AsyncBridgeBase.cpp
COMPONENT_C_FILES += AsyncToSyncChunkAdaptor.cpp
COMPONENT_C_FILES += AudioFrameHeaderParser.cpp
COMPONENT_C_FILES += AudioSegmentParser.cpp
COMPONENT_C_FILES += AudioSegmentSplitter.cpp
COMPONENT_C_FILES += BandwidthPolicy.cpp
COMPONENT_C_FILES += BandwidthPolicyState.cpp
COMPONENT_C_FILES += Base64String.cpp
COMPONENT_C_FILES += BitstreamCommon.cpp
COMPONENT_C_FILES += BufferDeliverer.cpp
COMPONENT_C_FILES += BufferLevelBase.cpp
COMPONENT_C_FILES += BufferLevelDuration.cpp
COMPONENT_C_FILES += BufferLevelPts.cpp
COMPONENT_C_FILES += BufferManager.cpp
COMPONENT_C_FILES += BufferRangeDuration.cpp
COMPONENT_C_FILES += BufferRangePts.cpp
COMPONENT_C_FILES += CallbackDebugger.cpp
COMPONENT_C_FILES += CallbackInstance.cpp
COMPONENT_C_FILES += Chunk.cpp
COMPONENT_C_FILES += ChunkCsmLicense.cpp
COMPONENT_C_FILES += ChunkFlushTrigger.cpp
COMPONENT_C_FILES += ChunkSendInfo.cpp
COMPONENT_C_FILES += ChunkTsDemux.cpp
COMPONENT_C_FILES += CommonSlot.cpp
COMPONENT_C_FILES += CompressUtil.cpp
COMPONENT_C_FILES += ContentActions.cpp
COMPONENT_C_FILES += ContentDirector.cpp
COMPONENT_C_FILES += ContentEventQueue.cpp
COMPONENT_C_FILES += ContentEventVisitor.cpp
COMPONENT_C_FILES += ContentReceiver.cpp
COMPONENT_C_FILES += ContentState.cpp
COMPONENT_C_FILES += ContentStateBase.cpp
COMPONENT_C_FILES += ContentStateCancelling.cpp
COMPONENT_C_FILES += ContentStateIdle.cpp
COMPONENT_C_FILES += ContentStatePositioning.cpp
COMPONENT_C_FILES += ContentStateReload.cpp
COMPONENT_C_FILES += ContentStateSeekableIdle.cpp
COMPONENT_C_FILES += ContentStateShutdown.cpp
COMPONENT_C_FILES += ContentStateStreaming.cpp
COMPONENT_C_FILES += ContentStateStopping.cpp
COMPONENT_C_FILES += ContentStateTuning.cpp
COMPONENT_C_FILES += ContiguousBuffer.cpp
COMPONENT_C_FILES += CopyTransferHandler.cpp
COMPONENT_C_FILES += DashAdaptationSet.cpp
COMPONENT_C_FILES += DashCommon.cpp
COMPONENT_C_FILES += DashDescriptor.cpp
COMPONENT_C_FILES += DashFileParser.cpp
COMPONENT_C_FILES += InitSegment.cpp
COMPONENT_C_FILES += DashEventStream.cpp
COMPONENT_C_FILES += DashEventStreamEvent.cpp
COMPONENT_C_FILES += DashMPD.cpp
COMPONENT_C_FILES += DashPeriod.cpp
COMPONENT_C_FILES += DashProtocol.cpp
COMPONENT_C_FILES += DashRepresentation.cpp
COMPONENT_C_FILES += DashSegmentInfo.cpp
COMPONENT_C_FILES += DashSegmentList.cpp
COMPONENT_C_FILES += DashSegmentTemplate.cpp
COMPONENT_C_FILES += DashSegmentBase.cpp
COMPONENT_C_FILES += DashSegmentDefault.cpp
COMPONENT_C_FILES += DateRangeParser.cpp
COMPONENT_C_FILES += DecryptionKey.cpp
COMPONENT_C_FILES += DelivererContextLoop.cpp
COMPONENT_C_FILES += DeliveryClock.cpp
COMPONENT_C_FILES += DeliveryMode.cpp
COMPONENT_C_FILES += DeliveryPosition.cpp
COMPONENT_C_FILES += DeliveryQueue.cpp
COMPONENT_C_FILES += DownloadableSegment.cpp
COMPONENT_C_FILES += EcmDetails.cpp
COMPONENT_C_FILES += EnableSupportedFormats.cpp
COMPONENT_C_FILES += ExtMediaStreamData.cpp
COMPONENT_C_FILES += FileParserBase.cpp
COMPONENT_C_FILES += FixedTimeoutModel.cpp
COMPONENT_C_FILES += FragmentTransferHandler.cpp
COMPONENT_C_FILES += H264PictureFinder.cpp
COMPONENT_C_FILES += HlsProtocol.cpp
COMPONENT_C_FILES += HttpAsyncHostInterface.cpp
COMPONENT_C_FILES += ID3TagParser.cpp
COMPONENT_C_FILES += IFrameSegmenter.cpp
COMPONENT_C_FILES += InitializationVector.cpp
COMPONENT_C_FILES += IsoBmffBox.cpp
COMPONENT_C_FILES += IsoBmffBoxDefs.cpp
COMPONENT_C_FILES += IsoBmffEncryptionDefs.cpp
COMPONENT_C_FILES += IsoBmffFragment.cpp
COMPONENT_C_FILES += IsoBmffSegmentParser.cpp
COMPONENT_C_FILES += IsoBmffSegmentSplitter.cpp
COMPONENT_C_FILES += LabelStreams.cpp
COMPONENT_C_FILES += M3u8ContentLoader.cpp
COMPONENT_C_FILES += M3u8DocumentScope.cpp
COMPONENT_C_FILES += M3u8ExtIFrameStreamInfRepresentation.cpp
COMPONENT_C_FILES += M3u8ExtMediaRepresentation.cpp
COMPONENT_C_FILES += M3u8ExtStreamInfRepresentation.cpp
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
COMPONENT_C_FILES += M3u8Timeline.cpp
COMPONENT_C_FILES += M3u8UriBuilder.cpp
COMPONENT_C_FILES += MemoryManagement.cpp
COMPONENT_C_FILES += PandaAlgorithm.cpp
COMPONENT_C_FILES += ParserRegister.cpp
COMPONENT_C_FILES += PCR.cpp
COMPONENT_C_FILES += PesFinder.cpp
COMPONENT_C_FILES += PlayReadyCencBackwardsCompatibility.cpp
COMPONENT_C_FILES += PMT.cpp
COMPONENT_C_FILES += PortableObjects.cpp
COMPONENT_C_FILES += PortableObjectsNoBoost.cpp
COMPONENT_C_FILES += PortableObjectsXML.cpp
COMPONENT_C_FILES += PortableObjectsXMLImplPugi.cpp
COMPONENT_C_FILES += PositioningCalculator.cpp
COMPONENT_C_FILES += PreprocessInfo.cpp
COMPONENT_C_FILES += PresentationTimeline.cpp
COMPONENT_C_FILES += ProtocolCommon.cpp
COMPONENT_C_FILES += ProtocolSelector.cpp
COMPONENT_C_FILES += RegisterParserBase.cpp
COMPONENT_C_FILES += ResponseHandler.cpp
COMPONENT_C_FILES += RoughDurationSegmenter.cpp
COMPONENT_C_FILES += ScatterCursor.cpp
COMPONENT_C_FILES += Segment.cpp
COMPONENT_C_FILES += SegmentCount.cpp
COMPONENT_C_FILES += SegmentData.cpp
COMPONENT_C_FILES += Segmenter.cpp
COMPONENT_C_FILES += SegmentParserBase.cpp
COMPONENT_C_FILES += SessionLogGuard.cpp
COMPONENT_C_FILES += SimpleTsDemux.cpp
COMPONENT_C_FILES += SoftwarePCR.cpp
COMPONENT_C_FILES += StandardMalloc.cpp
COMPONENT_C_FILES += StartCodeFinder.cpp
COMPONENT_C_FILES += StreamAnalysisData.cpp
COMPONENT_C_FILES += StreamDataStreamDetailConversion.cpp
COMPONENT_C_FILES += StreamStatistics.cpp
COMPONENT_C_FILES += StringOverlay.cpp
COMPONENT_C_FILES += SubChannel.cpp
COMPONENT_C_FILES += SubtitleSegmentParser.cpp
COMPONENT_C_FILES += SubtitleSegmentSplitter.cpp
COMPONENT_C_FILES += SyncContext.cpp
COMPONENT_C_FILES += SyncContextFactory.cpp
COMPONENT_C_FILES += SyncStoreSlot.cpp
COMPONENT_C_FILES += SystemCounter.cpp
COMPONENT_C_FILES += SystemCounterAlgorithm.cpp
COMPONENT_C_FILES += TextFileDetector.cpp
COMPONENT_C_FILES += TextParser.cpp
COMPONENT_C_FILES += TextScatterCursor.cpp
COMPONENT_C_FILES += TimeoutModel.cpp
COMPONENT_C_FILES += TransferHandler.cpp
COMPONENT_C_FILES += TSFlowController.cpp
COMPONENT_C_FILES += TSPacket.cpp
COMPONENT_C_FILES += TSPacketSC.cpp
COMPONENT_C_FILES += TSSegmentParser.cpp
COMPONENT_C_FILES += TsSegmentDispatcher.cpp
COMPONENT_C_FILES += UnpacedDeliverer.cpp
COMPONENT_C_FILES += Uri.cpp
COMPONENT_C_FILES += UriCombine.cpp
COMPONENT_C_FILES += UrlBuilder.cpp
COMPONENT_C_FILES += UserCallLogger.cpp
COMPONENT_C_FILES += UtcTimeInstant.cpp
COMPONENT_C_FILES += WebVTTSubtitleParser.cpp

# Add default unless EXCLUDE_DEFAULT_URL_BUILDER_FACTORY set to non-empty.
ifeq (,$(EXCLUDE_DEFAULT_URL_BUILDER_FACTORY))
COMPONENT_C_FILES += UrlBuilderFactory.cpp
endif

###################
# End of Makefile #
###################
