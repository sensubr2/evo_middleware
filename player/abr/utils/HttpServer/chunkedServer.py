#!/usr/bin/env python
# coding: utf-8
import sys
import testServer

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print "Usage: chunkedServer <listen_port> <base_path>"
        sys.exit(1)
    else:
        testServer.runServer(['--port', sys.argv[1], '--useChunkedTransfers', sys.argv[2]])
