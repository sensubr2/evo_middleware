#!/usr/bin/env python
# coding: utf-8
import json
from optparse import OptionParser
import sys

import testotron

if __name__ == "__main__":
    parser = OptionParser(usage = '%prog [options] [username]')
    parser.add_option("-s", "--server", dest="server", help="Testotron server", default="http://murdock.uk.nds.com/testotron")
    parser.add_option("-u", "--username", dest="username", help="Optional Username for command filtering")
    parser.add_option("-v", "--verbose ", action="store_true", dest="verbose", default=False, help="enable extra debug information")
    (options, args) = parser.parse_args()

    if options.username == None and len(args) > 0:
        options.username = args[0]

    if options.server == None or len(options.server) == 0:
        parser.error("invalid option -s, Server is required")

    server = testotron.Testotron(options.server, options.verbose)
    success, commandList = server.listCommands(options.username)
    if success:
        print "Got {0} commands".format(len(commandList))
        print "Command List: " + json.dumps(commandList, sort_keys=True, indent=4, separators=(',', ': '))
    else:
        print "Failed to get Command List"
