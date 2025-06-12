#!/usr/bin/python
#
# Copyright (c) 2014: Cisco Systems Limited
#
# P R O P R I E T A R Y  &  C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with any
# other associated intellectual property rights are vested in NDS Limited and
# may not be used except in accordance with the terms of the licence that you
# have entered into with NDS Limited. Use of this material without an express
# licence from NDS Limited shall be an infringement of copyright and any other
# intellectual property rights that may be incorporated with this material.
#
# $Id: $
#

import abr
from abrconfig import getConfig
import sys

class AbrCallbacks(object):

    def __init__(self):
        self.callbacks = None
        self.observers = dict((e,[]) for e in dir(self) if not e.startswith("__") and callable(getattr(self,e,None)))
        if len(getattr(abr.ABR_HANDLE_DATA, '_argtypes_')) < 4:
            # @todo, support this?
            raise Exception ("abr.ABR_HANDLE_DATA has less than 4 arguments, compiling without ABR_USE_STREAM_FLAGS?")
        self.getDefaultCallbacks()

    def addObserver(self,observer,callback_name):
        list_of_observers = self.observers.get(callback_name,None)
        if list_of_observers is not None:
            if callable(getattr(observer,callback_name,None)):
                if getattr(observer,callback_name) not in list_of_observers:
                    list_of_observers.append(getattr(observer,callback_name))
            else:
                raise Exception ("%s has no callable %s  abr callback" % (observer,callback_name))
        else:
            raise Exception ("%s is not an abr callback" % callback_name)


    def removeObserver(self,observer,callback_name=None):
        if callback_name is not None:
            list_of_observers = self.observers.get(callback_name,[])
            if observer in list_of_observers: list_of_observers.remove(observer)
        else:
            for list_of_observers in self.observers.values():
                if observer in list_of_observers: list_of_observers.remove(observer)

    ##########################################
    #   NetworkCallBacks
    ##########################################
    def startOfAssetDownload(self,ABR_SESSION,ABR_ASSET_INFO_P):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION,ABR_ASSET_INFO_P)

    def endOfAssetDownload(self,ABR_SESSION):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION)

    def preProcessChunk(self,ABR_SESSION,ABR_CIRCULAR_BUFFER_ENTRY_P_chunk,ABR_PREPROCESS_INFO_P):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION,ABR_CIRCULAR_BUFFER_ENTRY_P_chunk,ABR_PREPROCESS_INFO_P)

    def preProcessAsync(self,ABR_SESSION,ABR_PREPROCESS_INFO_P,str_sourceData,str_intermediateBuffer,str_destinationBuffer,dataLength,ABR_PREPROCESS_RESULT_P):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION,ABR_PREPROCESS_INFO_P,str_sourceData,str_intermediateBuffer,str_destinationBuffer,dataLength,ABR_PREPROCESS_RESULT_P)

    def handleKeyUriChange(self,ABR_SESSION, str_uri):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION, str_uri)

    ##########################################
    #   DownloadCallbacks
    ##########################################

    def persistFullManifest(self,ABR_SESSION, str_data,dataLength, path):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        ret = None
        for observer in list_of_observers:
            ret = observer(ABR_SESSION, str_data,dataLength,path)
        return ret

    def persistFullSegment(self,ABR_SESSION,str_data,dataLength, ABR_CHUNK_INFO_P, ABR_SEGMENT_INFO_P, ABR_DOWNLOAD_PROGRESS_P):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        ret = None
        for observer in list_of_observers:
            ret = observer(ABR_SESSION,str_data,dataLength, ABR_CHUNK_INFO_P, ABR_SEGMENT_INFO_P, ABR_DOWNLOAD_PROGRESS_P)
        return ret

    def handleDelayStart(self,ABR_SESSION, ABR_CHUNK_INFO_P):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION, ABR_CHUNK_INFO_P)


    ##########################################

    def startOfContent(self,ABR_SESSION):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION)

    def endOfContent(self,ABR_SESSION):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION)

    def startOfChunk(self,ABR_SESSION , ABR_CHUNK_INFO_P):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION , ABR_CHUNK_INFO_P)

    def endOfChunk(self,ABR_SESSION):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION )

    def handleData(self,ABR_SESSION , str_data, dataLength, streamInfoFlags):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION , str_data, dataLength, streamInfoFlags )

    def renderData(self,ABR_SESSION , ABR_RENDER_TYPE):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION , ABR_RENDER_TYPE )

    def statusCatcher(self,ABR_SESSION , ABR_STATUS_code):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION , ABR_STATUS_code)

    def handleStatistics(self,ABR_SESSION, ABR_FEEDBACK_DETAIL_p):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION, ABR_FEEDBACK_DETAIL_p)

    def handleStreamingReady(self,ABR_SESSION, ABR_CHUNK_INFO_P,int_followingFlush, int_followingEcmPsiChange):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION, ABR_CHUNK_INFO_P,int_followingFlush, int_followingEcmPsiChange)
        abr.AbrStart(ABR_SESSION)

    def refreshSubchannels(self,ABR_SESSION, ABR_SUBCHANNEL_DETAIL_P, int_noOfSubchans,long_chunkDurationMs):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION, ABR_SUBCHANNEL_DETAIL_P, int_noOfSubchans,long_chunkDurationMs)

    def getLastDisplayPts(self,ABR_SESSION):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION)
        return 0;

    def handleReviewBufferExpiring(self,ABR_SESSION, long_expiringInMs):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION, long_expiringInMs)

    def handleInitialContentUnavailable(self,ABR_SESSION):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION)

    def handleDeliveryModeChangeCompleteNotification(self,ABR_SESSION,ABR_DELIVERY_MODE_oldDeliveryMode, ABR_DELIVERY_MODE_newDeliveryMode):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION,ABR_DELIVERY_MODE_oldDeliveryMode, ABR_DELIVERY_MODE_newDeliveryMode)

    def handleFlushCompleteNotification(self,ABR_SESSION):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION)

    def handleIndexingRetrievalError(self,ABR_SESSION, ABR_STATUS):
#         func_name = sys._getframe().f_code.co_name
#         list_of_observers = self.observers.get(func_name,[])
#         for observer in list_of_observers:
#             observer(ABR_SESSION, ABR_STATUS)
        action = abr.ABR_RETRY

        if ABR_STATUS == abr.ABR_STATUS_DOWNLOAD_COMPLETE :
            action = abr.ABR_DONT_RETRY;
        elif ABR_STATUS == abr.ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT :
            action = abr.ABR_DONT_RETRY;
        else :
            action = abr.ABR_RETRY;

        return action;

    def handleContentRetrievalError(self,ABR_SESSION, ABR_STATUS):
        # it is returning just the action of the last callback executed, good enough so far.
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        if len(list_of_observers) > 0:
            for observer in list_of_observers:
                action = observer(ABR_SESSION, ABR_STATUS)
        else:
            action = abr.ABR_RETRY
        return action;

    def checkUrlProximity(self,ABR_SESSION, str_url, int_localThreshold_P):
        # it is returning just the result of the last callback executed, good enough so far.
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        if len(list_of_observers) > 0:
            for observer in list_of_observers:
                result = observer(ABR_SESSION, str_url, int_localThreshold_P)
        else:
            int_localThreshold_P.contents = abr.c_long(0)
            # Initialise the return value to local
            result = 0
            # If it starts with http it's remote
            if (str_url[0:4] == "http"):
                result = 1
        return result

    def handleProximityChange(self,ABR_SESSION, int_oldProximity, int_newProximity):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION, ABR_SESSION, int_oldProximity, int_newProximity)

    def refreshStreams(self,ABR_SESSION, ABR_STREAM_DETAIL_P_streams, int_noOfStreams):
        func_name = sys._getframe().f_code.co_name
        list_of_observers = self.observers.get(func_name,[])
        for observer in list_of_observers:
            observer(ABR_SESSION, ABR_STREAM_DETAIL_P_streams, int_noOfStreams)

    def getDefaultCallbacks(self):
        if self.callbacks is not None:
            return self.callbacks
        else:
            callbacks = abr.ABR_CALLBACKS()
            callbacks._startOfContent = abr.ABR_START_OF_CONTENT(self.startOfContent)
            callbacks._endOfContent = abr.ABR_END_OF_CONTENT(self.endOfContent)
            callbacks._startOfChunk = abr.ABR_START_OF_CHUNK(self.startOfChunk)
            callbacks._endOfChunk = abr.ABR_END_OF_CHUNK(self.endOfChunk)
            callbacks._handleData = abr.ABR_HANDLE_DATA(self.handleData)
            callbacks._renderData = abr.ABR_RENDER_DATA(self.renderData)
            callbacks._statusCatcher = abr.ABR_STATUS_CATCHER(self.statusCatcher)
            callbacks._handleStatistics = abr.ABR_EXPOSE_STATS(self.handleStatistics)
            callbacks._handleStreamingReady = abr.ABR_STREAMING_READY(self.handleStreamingReady)
            callbacks._refreshSubchannels = abr.ABR_REFRESH_SUBCHANNELS(self.refreshSubchannels)
            callbacks._getLastDisplayPts = abr.ABR_LAST_DISPLAYED_VIDEO_PTS(self.getLastDisplayPts)
            callbacks._handleReviewBufferExpiring = abr.ABR_REVIEW_BUFFER_EXPIRING(self.handleReviewBufferExpiring)
            callbacks._handleInitialContentUnavailable = abr.ABR_INITIAL_CONTENT_UNAVAILABLE(self.handleInitialContentUnavailable)
            callbacks._handleDeliveryModeChangeCompleteNotification = abr.ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION(self.handleDeliveryModeChangeCompleteNotification)
            callbacks._handleFlushCompleteNotification = abr.ABR_FLUSH_COMPLETE_NOTIFICATION(self.handleFlushCompleteNotification)
            callbacks._handleIndexingRetrievalError = abr.ABR_RETRIEVAL_ERROR(self.handleIndexingRetrievalError)
            callbacks._handleContentRetrievalError = abr.ABR_RETRIEVAL_ERROR(self.handleContentRetrievalError)
            callbacks._checkUrlProximity = abr.ABR_CHECK_URL_PROXIMITY(self.checkUrlProximity)
            callbacks._handleProximityChange = abr.ABR_HANDLE_PROXIMITY_CHANGE(self.handleProximityChange)
            callbacks._refreshStreams = abr.ABR_REFRESH_STREAMS(self.refreshStreams)

            ##########################################
            callbacks._network._startOfAssetDownload = abr.ABR_START_OF_ASSET_DOWNLOAD(self.startOfAssetDownload)
            callbacks._network._endOfAssetDownload = abr.ABR_END_OF_ASSET_DOWNLOAD(self.endOfAssetDownload)
            #callbacks._network._preProcessChunk = abr.ABR_PREPROCESS_CHUNK(PyCallbacks.preProcessChunk)
            #callbacks._network._preProcessAsync = abr.ABR_ASYNC_PREPROCESS_CHUNK(PyCallbacks.preProcessAsync)
            callbacks._network._handleKeyUriChange = abr.ABR_HANDLE_KEY_URI_CHANGE(self.handleKeyUriChange)


            ##########################################
            callbacks._download._persistFullManifest = abr.ABR_PERSIST_FULL_MANIFEST(self.persistFullManifest)
            callbacks._download._persistFullSegment = abr.ABR_PERSIST_FULL_SEGMENT(self.persistFullSegment)
            callbacks._download._handleDelayStart = abr.ABR_DELAY_START(self.handleDelayStart)
            self.callbacks = callbacks
        return self.callbacks


