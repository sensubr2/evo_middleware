#!/usr/bin/env python
# coding: utf-8
import sys
import testServer

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print "hls option defaults to hlslive and is only relevant for hls assets"
        print "Usage: liveServer <listen_port> <base_path> [<hlslive|hlsevent>]"
        sys.exit(1)
    elif len(sys.argv) >= 4 and sys.argv[3] == 'hlsevent':
        testServer.runServer(['--port', sys.argv[1], '--convertVodToLive', '--hlsGrowingVod', sys.argv[2]])
    elif :
        testServer.runServer(['--port', sys.argv[1], '--convertVodToLive', sys.argv[2]])
