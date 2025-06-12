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
import time
from inspect import currentframe
import datetime
import sys
import traceback
import gi
import threading
gi.require_version('Gst', '1.0')
from gi.repository import GObject, Gst 
# Needed for window.get_xid(), xvimagesink.set_window_handle(), respectively:
from gi.repository import GdkX11, GstVideo

"""
gst-launch-1.0 filesrc location=/home/acasadom/Downloads/0000010D.ts ! decodebin name=dmux
    dmux. ! queue ! audioconvert ! autoaudiosink
    dmux. ! queue ! autovideoconvert ! autovideosink
"""


GObject.threads_init()
Gst.init(None)


from PyQt4 import QtCore, QtGui
from AbrQtPlayer import Ui_MainWindow



pipeline ="""
    abrsrc name=src ! decodebin name=dmux
              dmux. ! queue ! audioconvert ! pulsesink
              dmux. ! queue ! autovideoconvert ! videoscale ! autovideosink
"""


from AbrGstPlugin import registerPlugin

class Player(QtGui.QMainWindow):
    def __init__(self, parent=None):
        super(Player,self).__init__(parent)
        self.ui =  Ui_MainWindow()
        self.ui.setupUi(self)
        self.url = None
        self.started = False
        self.paused = False
        self.latPosition = 0
        self.clearBoundsSend = False
        self.setBoundsSend = False
        self.pipeline = None
        self.abrsrc = None
        self.assetType = None
        self.assetDuration = None
        self.trickModeAvailable = False
        self.playStartTime = None
        self.urlAutoCompleter = QtGui.QCompleter(["http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8",
                                                "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.ptr",
                                                "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.mpd",
                                                "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.latest",
                                                "http://172.20.16.160:7000/latest.m3u8",
                                                "http://192.118.34.62/data/Sport/latest.m3u8",
                                                "http://192.118.34.15/DTV/B000223892U0-C/B000223892U0-C.m3u8",
                                                "http://localhost:8000/backtothefuture.m3u8",
                                                "http://localhost:8000/backtothefuture_part1.m3u8"], self);
        
        self.ui.lineEditUrl.setCompleter(self.urlAutoCompleter)
        self.ui.lineEditUrl.setText("http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8")
        self.ui.startDateTimeEdit.setDisplayFormat("HH:mm:ss.zzz")
        self.ui.endDateTimeEdit.setDisplayFormat("HH:mm:ss.zzz")
        self.ui.seekToDateTimeEdit.setDisplayFormat("HH:mm:ss.zzz")
        t = QtCore.QDateTime.currentDateTimeUtc()
        t = t.addSecs(-40*60)
        self.ui.startDateTimeEdit.setDateTime(t)
        self.ui.endDateTimeEdit.setDateTime(QtCore.QDateTime.currentDateTimeUtc())
        self.ui.seekToDateTimeEdit.setDateTime(QtCore.QDateTime.currentDateTimeUtc())
        
        self.ui.bandwidthChart.addGraph()
        self.ui.bandwidthChart.graph(0).setPen(QtGui.QPen(QtCore.Qt.red))
        self.ui.bandwidthChart.xAxis.setLabel("Time: s")
        self.ui.bandwidthChart.yAxis.setLabel("BW: Kb/s");
        self.ui.bandwidthChart.xAxis.setRange(0,120);
        self.ui.bandwidthChart.yAxis.setRange(0, 1024*8 *1024 * 10 / 1024);
        
        self.__initStateGui()
        self.__initSignalSlot()
        self.windowId = self.ui.videoWidget.winId()
        
        self.ctimer = QtCore.QTimer()
        QtCore.QObject.connect(self.ctimer, QtCore.SIGNAL("timeout()"), self.constantUpdate)
        self.brxTh = None
        self.preprocessTh = None
        self.btxTh = None
        self.history = list((list(),list())) # 
        self.abr_logger = abr.ABR_LOGGER(self.log)
        self.active_subcchanels=[]
        self.playbackRate = 1000
                
    def initPipeLine(self):
        # Create GStreamer pipeline
        self.pipeline = Gst.parse_launch(pipeline)
        # Create bus to get events from GStreamer pipeline
        self.bus = self.pipeline.get_bus()
        self.bus.add_signal_watch()
        self.bus.connect('message::eos', self.on_eos)
        self.bus.connect('message::error', self.on_error)
        # This is needed to make the video output in our DrawingArea:
        self.bus.enable_sync_message_emission()
        self.bus.connect('sync-message::element', self.on_sync_message)
        self.abrsrc = self.pipeline.get_by_name("src") 
        self.abrsrc.callbacks.addObserver(self, "startOfAssetDownload") 
        self.abrsrc.callbacks.addObserver(self, "endOfAssetDownload") 
        self.abrsrc.callbacks.addObserver(self, "checkUrlProximity")
        
        self.abrsrc.callbacks.addObserver(self, "preProcessChunk") 
        self.abrsrc.callbacks.addObserver(self, "preProcessAsync") 
        self.abrsrc.callbacks.addObserver(self, "handleKeyUriChange")
        
        self.abrsrc.callbacks.addObserver(self, "handleStreamingReady")
        self.abrsrc.callbacks.addObserver(self, "startOfContent") 
        self.abrsrc.callbacks.addObserver(self, "endOfContent") 
        self.abrsrc.callbacks.addObserver(self, "startOfChunk")
        self.abrsrc.callbacks.addObserver(self, "endOfChunk")
        
        self.abrsrc.callbacks.addObserver(self, "handleStatistics")
        self.abrsrc.callbacks.addObserver(self, "refreshSubchannels")
        
        abr.AbrSetLogger(self.abr_logger)
        self.ui.receiverListWidget.clear()
        self.ui.prepocesorListWidget.clear()
        self.ui.delivererListWidget.clear()
        self.ui.rxLoglistWidget.clear()
        self.ui.txLogListWidget.clear()
        self.history = list((list(),list()))
        self.ui.bandwidthChart.graph(0).setData(self.history[0],self.history[1])
        self.ui.bandwidthChart.replot()
        
    
    #############################################
    ##### GStreamer
    #############################################

    def run(self):
        print "running ......"
        self.xid = self.windowId
        self.pipeline.set_state(Gst.State.PLAYING)

    def quit(self):
        if self.pipeline:
            self.pipeline.set_state(Gst.State.NULL)

    def on_sync_message(self, bus, msg):
        if msg.get_structure().get_name() == 'prepare-window-handle':
            print('prepare-window-handle')
            msg.src.set_window_handle(self.xid)

    def on_eos(self, bus, msg):
        print 'on_eos(): Stopping ARR'
        self.pipeline.set_state(Gst.State.NULL)


    def on_error(self, bus, msg):
        print('on_error():', msg.parse_error())
      
    
    
    def destroy(self):
        self.quit()
        self.close()
    
    def __initStateGui(self):
        self.ui.pauseButton.setEnabled(False)
        self.ui.stopButton.setEnabled(False)
        self.ui.fastForwardButton.setEnabled(False)
        self.ui.rewButton.setEnabled(False)
        self.ui.clearBoundsPushButton.setEnabled(False)
        self.ui.startCheckBox.setChecked(True)
        self.ui.endCheckBox.setChecked(True)
        
    def __initSignalSlot(self):
        # connect
        self.connect(self,QtCore.SIGNAL("statusNotification"), self.statusNotification)
        self.connect(self,QtCore.SIGNAL("ReviewBufferExpiring"), self.reviewBufferExpiringNotification)
        self.connect(self,QtCore.SIGNAL("AvailableSubChannels"), self.availableSubChannels)
        self.connect(self,QtCore.SIGNAL("stopClicked"), self.stopClicked)

    def availableSubChannels(self, subchannels):
        print " receiving the signal..."
        self.active_subcchanels = subchannels[:]
        for i in xrange(len(self.active_subcchanels)) :
            self.ui.bandwidthChart.addGraph()
    
    def constantUpdate(self):
        if self.assetType == abr.ABR_ASSET_TYPE_LIVE:
            self.latPosition =  abr.AbrGetCurrentPosition(self.abrsrc.session,abr.ABR_POSITION_END_POINT);
        else:
            self.latPosition =  abr.AbrGetCurrentPosition(self.abrsrc.session,abr.ABR_POSITION_START_POINT);    
        self.ui.currentPositionLineEdit.setText(str(datetime.timedelta(seconds=self.latPosition/1000)))
        self.ui.reviewBufferLineEdit.setText(str(datetime.timedelta(seconds=self.assetDuration/1000)))
        self.ui.receiverListWidget.scrollToBottom()
        self.ui.prepocesorListWidget.scrollToBottom()
        self.ui.delivererListWidget.scrollToBottom()
        self.ui.rxLoglistWidget.scrollToBottom()
        self.ui.txLogListWidget.scrollToBottom()
        self.ui.bandwidthChart.graph(0).setData(self.history[0][-120:],self.history[1][-120:])
        i = 1
        for channel in self.active_subcchanels:
            self.ui.bandwidthChart.graph(i).setData(self.history[0][-120:],[channel for e in xrange(len(self.history[0][-120:]))])
            i+=1

        if len(self.history[0]) > 0 :
            miX = min(self.history[0][-120:])
            miY = 0
            maY = min(50000, max(self.history[1][-120:]+ [channel for channel in self.active_subcchanels]))# + 1024 * 8 * 2  # 2 Kb
            self.ui.bandwidthChart.xAxis.setRange(miX,miX + 120);
            self.ui.bandwidthChart.yAxis.setRange(miY,maY + maY/3);
        self.ui.bandwidthChart.replot()
      
        
    
    def playClicked(self):
        print "playClicked ...."
        self.url = str(self.ui.lineEditUrl.text())
        if len(self.url) == 0:
            msgBox = QtGui.QMessageBox()
            msgBox.setText("There is no Uri selected\nPlease enter new one or select one of the listed.")
            msgBox.exec_()
        if not self.started:
            self.ui.videoWidget.show()
            self.initPipeLine()
            clock = self.pipeline.get_clock()
            clock.set_calibration(clock.get_internal_time(), clock.get_time(), 1, 1)
            self.playbackRate = 1000
            self.started = True
            self.pause = False
            self.ui.pauseButton.setEnabled(True)
            self.ui.stopButton.setEnabled(True)
            self.ui.playButton.setEnabled(False)
            #self.ui.clearBoundsPushButton.setEnabled(False)
            #self.ui.setBoundspushButton.setEnabled(False)
            self.ctimer.start(500)
            self.playStartTime = time.time()
            self.abrsrc.set_property('location', self.url)
            self.run()
                
    
    def pauseClicked(self):
        if self.pause is False:
            abr.AbrPause(self.abrsrc.session)
            self.pipeline.set_state(Gst.State.PAUSED)
            self.ui.pauseButton.setText("Resume")
            #self.ctimer.stop()
        else:
            clock = self.pipeline.get_clock()
            clock.set_calibration(clock.get_internal_time(), clock.get_time(), 1, 1)
            self.playbackRate = 1000
            abr.AbrResume(self.abrsrc.session)
            self.pipeline.set_state(Gst.State.PLAYING)
            self.ui.pauseButton.setText("Pause")
            #self.ctimer.start(1000)
        self.pause = not self.pause
        
    def ffClicked(self):
        if self.started is True:
            if self.playbackRate < 16000:
                self.playbackRate = self.playbackRate * 2
                
                self.pipeline.set_state(Gst.State.PAUSED)
                clock = self.pipeline.get_clock()
                clock.set_calibration(clock.get_internal_time(), clock.get_time(), self.playbackRate, 1000);
                abr.AbrSetTrickSpeed(self.abrsrc.session, abr.ABR_TRICK_MODE_TYPE_IFRAME, self.playbackRate)
                self.pipeline.set_state(Gst.State.PLAYING)
#         print "Serrializing ...."
#         lenth = abr.c_int(abr.sizeof(abr.c_int)+abr.sizeof(abr.c_longlong))
#         buff = abr.String(abr.create_string_buffer("",lenth.value))
#         abr.AbrSerialiseSession(self.abrsrc.session,buff,abr.byref(lenth))
#         self.abrsrc.session_state,self.abrsrc.session_bitrate = struct.unpack("IQ",abr.string_at(buff.raw, lenth.value))
#         print "ALBERTO .... Serialized Session , state %s, bandwidth %s" % (self.abrsrc.session_state,self.abrsrc.session_bitrate/1000)
        
    def rewClicked(self):
        pass
#         print "Restoring ...."
#         self.abrsrc.session_state = 3
#         self.abrsrc.session_bitrate = 2345000
#         print "ALBERTO .... Restoring Session , state %s, bandwidth %s" % (self.abrsrc.session_state,self.abrsrc.session_bitrate/1000)
#         lenth = abr.c_int(abr.sizeof(abr.c_int)+abr.sizeof(abr.c_longlong))
#         buff = abr.String(abr.create_string_buffer(struct.pack("IQ",self.abrsrc.session_state,self.abrsrc.session_bitrate),lenth.value))
#         abr.AbrRestoreSession(self.abrsrc.session,buff,abr.byref(lenth))    
        
    def stopClicked(self):
        print("Stop clicked")
        if self.started is True:
            abr.AbrStop(self.abrsrc.session,abr.ABR_STOP_FULLY)
            print("Abr Stopped")
            self.abrsrc.emit("end-of-stream")
            self.pipeline.set_state(Gst.State.READY)
            print("GStreamer stopped")
            self.ui.pauseButton.setEnabled(False)
            self.ui.stopButton.setEnabled(False)
            self.ui.playButton.setEnabled(True)
            self.ui.clearBoundsPushButton.setEnabled(True)
            self.ui.setBoundspushButton.setEnabled(True)
            self.started = False
            self.pause = False
            self.ctimer.stop()
        print("Stopped")
            
        
    def urlLineEditLostFocus(self):
        print "url lost foucs"
    
    def urlLineEditorReturnPressed(self):
        print "url press ok"
        
    def doUTCSeek(self):
        pass
#         datetime = self.ui.seekToDateTimeEdit.dateTime()
#         date_time_in_milis = datetime.toMSecsSinceEpoch() + (60*60*1000)
#         print date_time_in_milis
#         print self.ui.seekToDateTimeEdit.dateTime().toString()
#         if self.started is True:
#             abr.AbrSeekToDate(self.abrsrc.session,date_time_in_milis)
        
    def doPosSeek(self):
        print "doPosSeek"
        try:
            pos = int(self.ui.seekPosLineEdit.text())
            print "asking to seek in", pos, pos * Gst.SECOND
            self.pipeline.set_state(Gst.State.PAUSED)
            self.pipeline.seek(1.0, Gst.Format.TIME, Gst.SeekFlags.FLUSH,
                         Gst.SeekType.SET, pos * Gst.SECOND,
                         Gst.SeekType.NONE, -1 )
            GObject.timeout_add(5000, self.bufferContent,None);

        except Exception,e:
            print traceback.format_exc()
            

    def bufferContent(self,data):
        print "CONTINUE EXECUTION"
        print self.abrsrc.get_current_level_bytes()
        self.pipeline.set_state(Gst.State.PLAYING)
        return False



    def setBoundsClicked(self):
        pass
#         self.ui.clearBoundsPushButton.setEnabled(True)
#         self.ui.setBoundspushButton.setEnabled(False)
#         start_bound = self.ui.startDateTimeEdit.dateTime()
#         end_bound = self.ui.endDateTimeEdit.dateTime()
#         start_bound_in_milis = start_bound.toMSecsSinceEpoch() + (60*60*1000) if self.ui.startCheckBox.isChecked() else abr.UTC_INSTANT_INDEFINITE
#         end_bound_in_milis = end_bound.toMSecsSinceEpoch() + (60*60*1000) if self.ui.endCheckBox.isChecked() else abr.UTC_INSTANT_INDEFINITE
#         abr.AbrSetSeekBounds(self.abrsrc.session,start_bound_in_milis,end_bound_in_milis)
#         self.setBoundsSend = True
        
    
    def clearBoundsClicked(self):
        pass
#         self.ui.clearBoundsPushButton.setEnabled(False)
#         self.ui.setBoundspushButton.setEnabled(True)
#         abr.AbrSetSeekBounds(self.abrsrc.session,abr.UTC_INSTANT_INDEFINITE,abr.UTC_INSTANT_INDEFINITE)
#         self.clearBoundsSend = True
    
    
    
    def reviewBufferExpiringNotification(self,ABR_SESSION, long_expiringInMs):
        msgBox = QtGui.QMessageBox()
        msgBox.setText("BufferExpiringNotification has arrived:/n buffer is going to expire in %s ms"%long_expiringInMs)
        msgBox.exec_()
    
    def statusNotification(self,ABR_SESSION , ABR_STATUS):
        if (self.abrsrc.session == ABR_SESSION):
            if ABR_STATUS == abr.ABR_STATUS_EVENT_EXPIRED:
                self.__eventExpiredNotification()
            elif ABR_STATUS == abr.ABR_STATUS_UNSUPPORTED_SEEK_OPERATION:
                self.__unsuportedSeekOperationNotification()
        else:
            self.abrsrc.log(currentframe().f_code.co_filename, currentframe().f_lineno,2,
                  "Seesions id's doen't match this id is %s    notificated id is %s" %(self.abrsrc.session,ABR_SESSION))
    
    def __eventExpiredNotification(self):
        msgBox = QtGui.QMessageBox()
        msgBox.setText("ABR_STATUS_EVENT_EXPIRED")
        msgBox.exec_()
    
    def __unsuportedSeekOperationNotification(self):
        msgBox = QtGui.QMessageBox()
        msgBox.setText("ABR_STATUS_UNSUPPORTED_SEEK_OPERATION")
        msgBox.exec_()
        if self.setBoundsSend is True:
            self.ui.clearBoundsPushButton.setEnabled(False)
            self.ui.setBoundspushButton.setEnabled(True)
        else:
            self.ui.clearBoundsPushButton.setEnabled(True)
            self.ui.setBoundspushButton.setEnabled(False)
        self.setBoundsSend =False
        self.clearBoundsSend = False
        
        
    ################################################
    
    def log(self,file_name,line, logLevel, entry):
        
        level = abr.AbrLoggerExtractLogLevel(logLevel)
        priority = abr.AbrLoggerExtractPriority(logLevel)

        logLevels = dict({0:"ERROR",1:"WARNING",2:"MILESTONE",3:"MESSAGE",4:"TRACE"})
        #if level >3:
        #    return
        if file_name.lower().find("systemcounter") != -1:
            return
        #print level_color_dict[level] + ("%s:  %s  %s  %s "%(logLevels[level],file_name,line,entry))[0:-2]
        #if entry.lower().find("http") != -1 : 
        #    print ("%s:  %s  %s  %s "%(logLevels[level],file_name,line,entry))
        if entry.lower().find("now delivering") != -1 : 
            self.ui.txLogListWidget.addItem("Delivering %s" % entry.split()[4])

        if entry.lower().find("starting download of") != -1 : 
            self.ui.rxLoglistWidget.addItem(str(entry[:-1]))
        
        if entry.lower().find("cancelled") != -1  or entry.lower().find("insufficient memory")!= -1: 
            self.ui.rxLoglistWidget.addItem(str(entry[:-1]))
            
        print ("%s"%(logLevels[level]))[0:-2]
        if 1 == priority:
            print("-PROD");
        print (":  %s  %s  %s "%(file_name,line,entry))[0:-2]

    #################################################
    ################ Callbacks overloads ############
    #################################################

    def refreshSubchannels(self,ABR_SESSION, ABR_SUBCHANNEL_DETAIL_P, int_noOfSubchans,long_chunkDurationMs):
        active_subcchanels = [ABR_SUBCHANNEL_DETAIL_P[i]._bitrate for i in xrange(int_noOfSubchans)]
        print " emitting the signal...", active_subcchanels
        self.emit(QtCore.SIGNAL("AvailableSubChannels"), active_subcchanels)

    
    def startOfAssetDownload(self,ABR_SESSION,ABR_ASSET_INFO_P):
        #if self.brxTh is None:
        #    self.brxTh = threading.current_thread()
        self.assetType = ABR_ASSET_INFO_P.contents._assetType
        self.assetDuration = ABR_ASSET_INFO_P.contents._assetDurationMs
        trickModeAvailable = True if ABR_ASSET_INFO_P.contents._trickModeAvailable > 0 else False
        print " trick mode ", trickModeAvailable, ABR_ASSET_INFO_P.contents._trickModeAvailable
        self.trickModeAvailable = trickModeAvailable
        t = "LIVE" if self.assetType == abr.ABR_ASSET_TYPE_LIVE \
             else "VOD" if self.assetType == abr.ABR_ASSET_TYPE_VOD \
             else "GROWING VOD"
        self.ui.receiverListWidget.addItem("startOfAssetDownload %s %s" % (t,str(datetime.timedelta(milliseconds=self.assetDuration))))
        self.ui.fastForwardButton.setEnabled(self.trickModeAvailable)
        self.ui.rewButton.setEnabled(self.trickModeAvailable)
    
    def endOfAssetDownload(self,ABR_SESSION):
        #assert (self.brxTh == threading.current_thread())
        self.ui.receiverListWidget.addItem("endOfAssetDownload")
        self.emit(QtCore.SIGNAL("stopClicked"))
        
        
    def checkUrlProximity(self,ABR_SESSION, str_url, int_localThreshold_P):
        self.ui.receiverListWidget.addItem("checkUrlProximity")
        int_localThreshold_P.contents = abr.c_long(0)
        # Initialise the return value to local
        result = 0
        # If it starts with http it's remote
        if (str_url[0:4] == "http"):
            result = 1
        return result
        
        
    #####################################
    #####################################
        
    def preProcessChunk(self,ABR_SESSION,ABR_CIRCULAR_BUFFER_ENTRY_P_chunk,ABR_PREPROCESS_INFO_P):
        if self.preprocessTh is None:
            self.preprocessTh = threading.current_thread()
        assert (self.preprocessTh == threading.current_thread())
        self.ui.prepocesorListWidget.addItem("preProcessChunk")
            
    def preProcessAsync(self,ABR_SESSION,ABR_PREPROCESS_INFO_P,str_sourceData,str_intermediateBuffer,str_destinationBuffer,dataLength,ABR_PREPROCESS_RESULT_P):
        if self.preprocessTh is None:
            self.preprocessTh = threading.current_thread()
        assert (self.preprocessTh == threading.current_thread())
        self.ui.prepocesorListWidget.addItem("preProcessAsync")
        
    def handleKeyUriChange(self,ABR_SESSION, str_uri):
        if self.preprocessTh is None:
            self.preprocessTh = threading.current_thread()
        assert (self.preprocessTh == threading.current_thread())
        self.ui.prepocesorListWidget.addItem("handleKeyUriChange")
        
        
    #####################################
    #####################################

    def handleStreamingReady(self,ABR_SESSION, ABR_CHUNK_INFO_P,int_followingFlush, int_followingEcmPsiChange):
        self.ui.delivererListWidget.addItem("handleStreamingReady")
          
    def startOfContent(self,ABR_SESSION):
        #assert (self.brxTh == threading.current_thread())
        self.ui.delivererListWidget.addItem("startOfContent")
           
    def endOfContent(self,ABR_SESSION):
        #assert (self.brxTh == threading.current_thread())
        self.ui.delivererListWidget.addItem("endOfContent")
            
    def startOfChunk(self,ABR_SESSION , ABR_CHUNK_INFO_P):
        #assert (self.brxTh == threading.current_thread())
        self.ui.delivererListWidget.addItem("startOfChunk")
           
    def endOfChunk(self,ABR_SESSION):
        #assert (self.brxTh == threading.current_thread())
        self.ui.delivererListWidget.addItem("endOfChunk")  
       
    ####################################
    ###################################
    
    def handleStatistics(self,ABR_SESSION, ABR_FEEDBACK_DETAIL_p):
        feedback = ABR_FEEDBACK_DETAIL_p.contents
        self.history[0].append(int(time.time()-self.playStartTime))
        self.history[1].append(feedback._observedBitrate/1024.0)
    

    def handleReviewBufferExpiring(self,ABR_SESSION, long_expiringInMs):
        pass
        #self.emit(QtCore.SIGNAL("ReviewBufferExpiring"), ABR_SESSION, long_expiringInMs)
    
    def catchStatusNotification(self,ABR_SESSION , ABR_STATUS):
        _exit_ = False    
        self.abrsrc.log(currentframe().f_code.co_filename, currentframe().f_lineno, 3, 
                     status_mesages.get(ABR_STATUS,"Warning: Status %s caught but not handled.\n"%ABR_STATUS)
                     )
        if     ABR_STATUS == abr.ABR_STATUS_MALFORMED_URI or \
            ABR_STATUS == abr.ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION or \
            ABR_STATUS == abr.ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT or \
            ABR_STATUS == abr.ABR_STATUS_POINTER_NOT_FOUND or \
            ABR_STATUS == abr.ABR_STATUS_CONTENT_NOT_DECRYPTED or \
            ABR_STATUS == abr.ABR_STATUS_DOWNLOAD_COMPLETE or \
            ABR_STATUS == abr.ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST or \
            ABR_STATUS == abr.ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT:
            _exit_ = True
            
        if _exit_:
            print "deberiamos de salir?"
        
        #self.emit(QtCore.SIGNAL("statusNotification"), ABR_SESSION, ABR_STATUS)
   
    
status_mesages = dict({
    abr.ABR_STATUS_BANDWIDTH_OK:"Message: the bandwidth is OK\n",            
    abr.ABR_STATUS_BANDWIDTH_TOO_LOW:"Warning: the bandwidth is too low\n",
    abr.ABR_STATUS_BUFFER_HAS_DATA:"Good news: there is data in the buffer\n",
    abr.ABR_STATUS_BUFFER_IS_EMPTY:"Bad news: the buffer is empty\n",
    abr.ABR_STATUS_MALFORMED_URI:"the URI provided is unusable\n",        
    abr.ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION:"a connection to the server specified cannot be made\n",            
    abr.ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT:"Warning: a timeout occured whilst tuning to the channel\n",            
    abr.ABR_STATUS_POINTER_NOT_FOUND:"Warning: the channel specified does not exist on that server\n",        
    abr.ABR_STATUS_CONTENT_NOT_DECRYPTED:"Warning: content not decrypted",
    abr.ABR_STATUS_BANDWIDTH_STARVATION:"Warning: Insufficient bandwidth to play content",        
    abr.ABR_STATUS_NOT_A_PROBLEM:"Everything is going to be okay!",
    abr.ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE:"Warning: No suitable bitrates available.",    
    abr.ABR_STATUS_POINTER_FILE_CORRUPT:"Warning: Pointer file corrupt.",
    abr.ABR_STATUS_DOWNLOAD_COMPLETE:"ABR_STATUS_DOWNLOAD_COMPLETE",        
    abr.ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST:"ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST",            
    abr.ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT:"ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT",            
    abr.ABR_STATUS_EVENT_EXPIRED:"ABR_STATUS_EVENT_EXPIRED",
    abr.ABR_STATUS_UNSUPPORTED_SEEK_OPERATION:"ABR_STATUS_UNSUPPORTED_SEEK_OPERATION"
    })            
        


if __name__ == "__main__":
    registerPlugin()
    app = QtGui.QApplication(sys.argv)
    video = Player()
    video.show()
    #video.run()
    sys.exit(app.exec_())
