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
import time
import abr
from abrconfig import getConfig
import sys
import os
from optparse import OptionParser
from AbrCallbacks import AbrCallbacks

#####################################################################
#
#
#####################################################################


              
def log(file_name,line, logLevel, entry):
    level = abr.AbrLoggerExtractLogLevel(logLevel)
    priority = abr.AbrLoggerExtractPriority(logLevel)

    logLevels = dict({0:"ERROR",1:"WARNING",2:"MILESTONE",3:"MESSAGE",4:"TRACE"})
    if level >0:
        return
    if file_name.lower().find("systemcounter") != -1:
        return
    print ("%s"%(logLevels[level]))
    if 1 == priority:
        print("-PROD");
    print (":  %s  %s  %s "%(file_name,line,entry))
        

abr_logger = abr.ABR_LOGGER(log)


class MyCallbacks(object):
    def __init__(self,path,root_path):
        self.abrCallbacks = AbrCallbacks()
        self.abrCallbacks.addObserver(self, "persistFullManifest")
        self.abrCallbacks.addObserver(self, "persistFullSegment")
        self.abrCallbacks.addObserver(self, "refreshSubchannels")
        self.downloadPath = path or "/tmp/downloads"
        self.rootPath = root_path if root_path.find("file://")== -1 else self.downloadPath
        
    def getCallbacks(self):
        return self.abrCallbacks.callbacks
    
    def refreshSubchannels(self,ABR_SESSION, ABR_SUBCHANNEL_DETAIL_P, int_noOfSubchans,long_chunkDurationMs):
        print "refreshSubchannels"
        for i in xrange(int_noOfSubchans):
            if ABR_SUBCHANNEL_DETAIL_P[i]._bitrate == 2000:
                ABR_SUBCHANNEL_DETAIL_P[i]._canBeSelected = 1
                print "Selected %s" % ABR_SUBCHANNEL_DETAIL_P[i]._canBeSelected
            else:
                ABR_SUBCHANNEL_DETAIL_P[i]._canBeSelected = 0
                print "Filtered %s" % ABR_SUBCHANNEL_DETAIL_P[i]._canBeSelected
            

    def persistFullManifest(self,ABR_SESSION, str_data,dataLength,path):
        name = path.rsplit("/",1)[1]
        full_uri =self.downloadPath + "/" + name
        print "persistFullManifest  ", full_uri  
        if not os.path.exists(self.downloadPath ):
            os.makedirs(self.downloadPath )            
        f = open(full_uri,"w")
        data = abr.string_at(str_data.raw, dataLength)
        f.write(data)
        f.close()
        return abr.ABR_PERSIST_FULL_MANIFEST_SUCCESS
    
            
    def persistFullSegment(self,ABR_SESSION,str_data,dataLength, ABR_CHUNK_INFO_P, ABR_SEGMENT_INFO_P, ABR_DOWNLOAD_PROGRESS_P):
        segmetType = dict({
            abr.ABR_PERSIST_SEGMENT_COMPLETE: "ABR_PERSIST_SEGMENT_COMPLETE",
            abr.ABR_PERSIST_SEGMENT_MULTIPART_LAST:"ABR_PERSIST_SEGMENT_MULTIPART_LAST",
            abr.ABR_PERSIST_SEGMENT_MULTIPART_FIRST:"ABR_PERSIST_SEGMENT_MULTIPART_FIRST"
        })
        path = ABR_SEGMENT_INFO_P.contents._segmentURL
        p = path.rsplit("/",1)[0]
        p = p.replace(self.rootPath,self.downloadPath)
        if not os.path.exists(p):
            os.makedirs(p)
 
        name = path.replace(self.rootPath, "")
        if ABR_SEGMENT_INFO_P.contents._segmentType == abr.ABR_PERSIST_SEGMENT_MULTIPART_LAST:
            f = open("%s/%s"%(self.downloadPath,name),"ab")
        else:
            f = open("%s/%s"%(self.downloadPath,name),"wb")
        print "ALBERTO persistFullSegment", "%s/%s"%(self.downloadPath,name), "len  :", dataLength, segmetType[ABR_SEGMENT_INFO_P.contents._segmentType]
      
        data  = abr.string_at(str_data, dataLength)
        f.write(data)
        f.close()
        return abr.ABR_PERSIST_FULL_SEGMENT_SUCCESS



def parseOptions():
    usage = "usage: %prog -r <base url for the remote asset> -u <url to download o resume download> -l <local path> -t <execution time>"
    parser = OptionParser(usage=usage)
    parser.add_option("-u", "--url",type="string",
                      action="store", dest="url",
                      help="url os the assest remote or local: e.g fresh session http://sever/pat/to/file.m3u8, resume session file://localhost/local/path/to/file.m3u8")
    parser.add_option("-r", "--baseurl",type="string",
                      action="store", dest="baseUrl",
                      help="base url for the remote original url: http://sever/path/to/ ")
    parser.add_option("-l", "--local",type="string",
                      action="store", dest="local",
                      help="local path to store the asset")
    parser.add_option("-t", "--time",type="int",
                      action="store", dest="time",
                      help="how long the Download will last")
   
    
    (options, args) = parser.parse_args()
    if options.url is None or options.baseUrl is None or options.local is None:
        parser.error("Not enough args")
    
    return options
  
def main(): 
    options = parseOptions()
    abrCallbacks = MyCallbacks(options.local, options.baseUrl)
    callbacks = abrCallbacks.getCallbacks()
    conf = getConfig()
    conf._sessionType = abr.ABR_SESSION_TYPE_DOWNLOAD
    abr.AbrSetLogger(abr_logger)
    session = abr.AbrCreateSession(callbacks,conf)
    if session != 0 : 
        abr.AbrSetSourceURI(session,options.url, 0, abr.ABR_POSITION_START_POINT)
        abr.AbrStart(session)
        
        time.sleep(options.time)
        
        abr.AbrStop(session, abr.ABR_STOP_MOSTLY)
        abr.AbrDestroySession(session)
         

if __name__ == "__main__":
    main()


