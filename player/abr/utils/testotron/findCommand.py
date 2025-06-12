#!/usr/bin/env python
# coding: utf-8
import json
from optparse import OptionParser
import sys

import testotron

if __name__ == "__main__":
    parser = OptionParser(usage = '%prog [options] [username]')
    parser.add_option("-s", "--server", dest="server", help="Testotron server", default="http://murdock.uk.nds.com/testotron")
    parser.add_option("-n", "--name", dest="name", help="Command to find")
    parser.add_option("-v", "--verbose ", action="store_true", dest="verbose", default=False, help="enable extra debug information")
    (options, args) = parser.parse_args()

    if options.name == None:
        parser.error("invalid option -n, Name is required")

    if options.server == None or len(options.server) == 0:
        parser.error("invalid option -s, Server is required")

    foundCommand = False
    server = testotron.Testotron(options.server, options.verbose)
    success, commandList = server.listCommands()
    if success:
        for cmd in commandList:
            if cmd['name'] == options.name:
                print "Found command: {0}".format(json.dumps(cmd, sort_keys=True, indent=4, separators=(',', ': ')))
                foundCommand = True
                break
        if not foundCommand:
            print "Couldn't find command: {0}".format(options.name)
    else:
        print "Failed to get Command List"

    if foundCommand:
        sys.exit(0)
    else:
        sys.exit(1)