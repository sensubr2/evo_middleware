#!/usr/bin/env python
# coding: utf-8
import json
from optparse import OptionParser
import sys

import testotron

if __name__ == "__main__":
    parser = OptionParser(usage = '%prog [options] [username]')
    parser.add_option("-s", "--server", dest="server", help="Testotron server", default="http://murdock.uk.nds.com/testotron")
    parser.add_option("-g", "--group", dest="group", help="Name of the group")
    parser.add_option("-t", "--stbtype", dest="stbtype", help="Type of STB")
    parser.add_option("-f", "--free", dest="free", action="store_true", default=False, help="filter only free STB")
    parser.add_option("-v", "--verbose ", action="store_true", dest="verbose", default=False, help="enable extra debug information")
    (options, args) = parser.parse_args()

    if options.server == None or len(options.server) == 0:
        parser.error("invalid option -s, Server is required")

    server = testotron.Testotron(options.server, options.verbose)
    success, stbList = server.listStbs()
    if success:
        print "Got {0} STBs".format(len(stbList))
        stbCount = 0
        for stb in stbList:
            printStb = True
            if options.free and (not stb['available'] or stb['status'] != "FREE"):
                printStb = False
            if options.stbtype != None and stb['stbtype'] != options.stbtype:
                printStb = False
            if options.group != None and stb['group'] != options.group:
                printStb = False

            if printStb:
                stbCount = stbCount + 1
                print json.dumps(stb, sort_keys=True, indent=4, separators=(',', ': '))

        print "Showing {0} STBs".format(stbCount)
    else:
        print "Failed to get Job List"
