#!/usr/bin/env python
# coding: utf-8
import sys
import testServer

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print "Usage: redirectToHex <listen_port>"
        sys.exit(1)
    else:
        testServer.runServer(['--port', sys.argv[1], '--redirectToRemoteServer=http://hex.uk.nds.com/ABR/ABR_Test_Source', 'dummyPath'])
