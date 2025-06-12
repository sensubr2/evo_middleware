#!/usr/bin/env python
# coding: utf-8
        
import sys
from twisted.internet import reactor
from twisted.python import log
import testServer

def runServer(port, path):
    class LiveServerOptions(object):
        def __init__(self, port, path):
            self.port = port
            self.path = path
            self.redirectToRemoteServer = None
            self.useChunkedTransfers = True
            self.useCompression = False
            self.incudeRedirect = True
            self.incudeRedirectLoop = True
            self.convertVodToLive = True
            self.numSegments = 10
            self.hlsGrowingVod = False
    
    log.startLogging(sys.stdout)
    if not testServer.createServer(LiveServerOptions(port, path)):
        print "Error"
        sys.exit(1)
    else:
        reactor.run()    

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print "Usage: liveServerPlusRedirect <listen_port> <base_path>"
        runServer(8080, "D:\ABR Streams")
    else:
        runServer(int(sys.argv[1]), sys.argv[2])
