#!/usr/bin/env python
# coding: utf-8
import sys
import testServer

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print "Usage: liveServerContentOnHex.py <listen_port> <base_path>"
        sys.exit(1)
    else:
        testServer.runServer([
            '--port', sys.argv[1],
# Simple web server that redirects requests to http://hex.uk.nds.com/
            '--redirectSegmentsToRemoteServer=http://hex.uk.nds.com/ABR/ABR_Test_Source',
# Enable to make the first playlist request fail with 404 error
# Useful to check if seek can retune after a tune failure
            #'--failFirstPlaylist',
# 1 in N requests will fail with 404 instead of the real response
# set to 0 to disable random failure
            '--failSegmentsRandom=0',
# Once a segment has failed, need to request different segment
            '--failSegmentsRemember',
            '--convertVodToLive',
            '--numSegments=15',
            sys.argv[2]])
