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

import threading
import abr
from abrconfig import getConfig
from abrconfig import useHttpAsyncType
from AbrCallbacks import AbrCallbacks
import Queue
import sys

import gi
gi.require_version('Gst', '1.0')
from gi.repository import GObject, Gst 
Gst.init(None)
from gi.repository import GstApp



class AbrSrc(GstApp.AppSrc):
    __gstmetadata__ = (
        'Abr Source',
        'Source/File',
        '--',
        'Alberto Casado <alberto.casado.marting@cisco.com>',
    )

    __gsttemplates__ = (
        Gst.PadTemplate.new(
            'src',
            Gst.PadDirection.SRC,
            Gst.PadPresence.ALWAYS,
            Gst.caps_from_string('ANY')
        ),
    )

    __gproperties__ = {
        'location': (
            GObject.TYPE_STRING,
            'location',
            'location Path',
            None,
            GObject.PARAM_READWRITE,
        ),
    }

    
    def __init__(self):
        super(AbrSrc, self).__init__()
        self._location = None
        self.set_stream_type (GstApp.AppStreamType.SEEKABLE)
        self.set_format(Gst.Format.TIME)
        
        ## ABR stuff
        
        self.abr_logger = abr.ABR_LOGGER(self.log)
        abr.AbrSetLogger(self.abr_logger)
        self.callbacks = AbrCallbacks()
        self.callbacks.addObserver(self, "handleData")
        self.callbacks.addObserver(self, "startOfChunk")
        self.conf = getConfig()
        self.buffers = Queue.Queue(maxsize = 100)
        self.latestPts = abr.ABR_PTS_90_KHZ_UNDEFINED
        self.msFromStart = 0

    def stop(self):
        print "stop",threading.current_thread().ident
    
        
    def do_start(self):
        print "do_start",threading.current_thread().ident
        assert(self._location is not None)
        if useHttpAsyncType is True :
            abr.AbrSetHttpApiType(abr.ABR_HTTP_ASYNC_TYPE)
        
        if ".ism/" in self._location:
            # does this work, needs different callbacks?
            self.conf._protocolType = abr.ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING
        else:
            self.conf._protocolType = abr.ABR_PROTOCOL_TYPE_NDS
        
        self.session = abr.AbrCreateSession(self.callbacks.callbacks,self.conf)
        abr.AbrSetSourceURI(self.session,self._location, 0, abr.ABR_POSITION_START_POINT)
        abr.AbrStart(self.session)
        return True
        
    def do_stop(self):
        print "do_stop",threading.current_thread().ident
        abr.AbrStop(self.session,abr.ABR_STOP_FULLY)
        self.end_of_stream()
        abr.AbrDestroySession(self.session)
        return True

    def do_get_property(self, prop):
        assert prop.name == 'location'
        return self._location

    def do_set_property(self, prop, value):
        print "do_set_property to ", value,threading.current_thread().ident
        assert prop.name == 'location'
        self._location = value
        #abr.AbrSetSourceURI(self.session,self._location, 0, abr.ABR_POSITION_START_POINT)
        #abr.AbrStart(self.session)
        
    def Xdo_need_data(self,lenth):
        print "do_need_data", lenth,type(lenth),threading.current_thread().ident
        buf = self.buffers.get()
        self.emit("push-buffer", buf)
        #self.push_buffer(buf)
        
    def Xdo_enough_data(self):
        print "do_enough_data",threading.current_thread().ident
    
    def do_seek_data(self,offset):
        print "do_seek_data", offset,type(offset),threading.current_thread().ident
        self.send_event(Gst.Event.new_flush_start())
        abr.AbrSeek(self.session, offset / Gst.MSECOND, abr.ABR_POSITION_START_POINT)
        while not self.buffers.empty():
            self.buffers.get() # drain queue to flush
        self.send_event(Gst.Event.new_flush_stop(True))
        return True
    
    #def do_query(self, q):
    #    print "do_query", q
    #    return True
    
    ##################################################
    ################ Callbacks overloads #############
    ##################################################
    
    def startOfChunk(self, ABR_SESSION, chunkInfo):
        #print "startOfChunk"
        if chunkInfo:
            #print "chunkInfo not null"
            self.latestPts = chunkInfo.contents._firstPTS
            #print("got PTS");
            self.msFromStart = chunkInfo.contents._msFromStart
            #print("chunk fromStart = ", self.msFromStart)
            #print("chunk pts = ", self.latestPts)
        else:
            print "Missing chunk"
    
    def handleData(self, ABR_SESSION, str_data, dataLength, streamInfoFlags):
        #print "handleData", dataLength, threading.current_thread().ident
        data = abr.string_at(str_data.raw, dataLength)
        buf = Gst.Buffer.new_allocate(None, dataLength, None)
        buf.fill(0,data)
        if ((streamInfoFlags & 4) == 4) or ((streamInfoFlags & 8) == 8):
            buf.mini_object.flags = Gst.BufferFlags.DISCONT | Gst.BufferFlags.RESYNC;
        if self.latestPts != abr.ABR_PTS_90_KHZ_UNDEFINED:
            buf.pts = Gst.SECOND * (2 + self.latestPts / 90000)
        #else:
        #    buf.pts = Gst.CLOCK_TIME_NONE
        #self.emit("push-buffer", buf)
        #self.buffers.put(buf)
        self.push_buffer(buf)

    def log(self,file_name,line, logLevel, entry):
        level = abr.AbrLoggerExtractLogLevel(logLevel)
        priority = abr.AbrLoggerExtractPriority(logLevel)

        logLevels = dict({0:"ERROR",1:"WARNING",2:"MILESTONE",3:"MESSAGE",4:"TRACE"})
        if level >3:
            return
        if file_name.lower().find("systemcounter") != -1:
            return
        #print level_color_dict[level] + ("%s:  %s  %s  %s "%(logLevels[level],file_name,line,entry))[0:-2]
        #if entry.lower().find("http") != -1 : 
        #    print ("%s:  %s  %s  %s "%(logLevels[level],file_name,line,entry))
        if entry.lower().find("now delivering") != -1 : 
            print ("%s:  %s  %s  %s "%(logLevels[level],file_name,line,entry))
        if file_name.lower().find("bufferreceiver.cpp ") != -1:
            print ("%s:  %s  %s  %s "%(logLevels[level],file_name,line,entry))

 


def plugin_init(plugin, userarg):
    AbrSrcType = GObject.type_register(AbrSrc)
    Gst.Element.register(plugin, 'abrsrc', 0, AbrSrcType)
    return True


def registerPlugin() :
    version = Gst.version()
    Gst.Plugin.register_static_full(
        version[0],  # GST_VERSION_MAJOR
        version[1],  # GST_VERSION_MINOR
        'abrsrc',
        'abrsrc src plugin',
        plugin_init,
        '12.06',
        'Proprietary',
        'abrsrc',
        'abrsrc',
        '--',
        None,
    )

if __name__== "__main__":
    GObject.threads_init()
    registerPlugin ()

