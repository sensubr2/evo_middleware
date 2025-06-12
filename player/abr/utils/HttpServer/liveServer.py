#!/usr/bin/env python
# coding: utf-8
import sys
import testServer

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print "Usage: liveServer <listen_port> <base_path>"
        sys.exit(1)
    else:
        testServer.runServer(['--port', sys.argv[1], '--convertVodToLive', sys.argv[2]])
