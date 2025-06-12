#!/usr/bin/env python
# coding: utf-8
import json
from optparse import OptionParser
import fileinput
import sys

import testotron

if __name__ == "__main__":
    parser = OptionParser(usage = '%prog [options]')
    parser.add_option("-s", "--server", dest="server", help="Testotron server", default="http://murdock.uk.nds.com/testotron")
    parser.add_option("-n", "--name", dest="name", help="Unique name for the command")
    parser.add_option("-t", "--timeout", dest="timeout", help="Max runtime (seconds) of the command")
    parser.add_option("-c", "--command", dest="command", help="Command text, use '-' to pass via stdin", default='-')
    parser.add_option("-u", "--username", dest="username", help="Optional Username for command filtering", default=None)
    parser.add_option("-e", "--email", dest="email", help="Optional Email address for notifications", default=None)
    parser.add_option("-v", "--verbose ", action="store_true", dest="verbose", default=False, help="enable extra debug information")
    (options, args) = parser.parse_args()

    if options.name == None:
        parser.error("invalid option -n, Name is required")
    if options.timeout == None:
        parser.error("invalid option -t, Timeout is required")

    if options.command == '-':
        if options.verbose:
            print "reading command from stdin"
        options.command = ''
        for line in fileinput.input('-'):
            options.command += line
        if len(options.command) == 0:
            parser.error("invalid option -c, Command is required")
        else:
            if options.verbose:
                print "command from stdin: '{0}'".format(options.command)

    if options.server == None or len(options.server) == 0:
        parser.error("invalid option -s, Server is required")
    
    server = testotron.Testotron(options.server, options.verbose)
    success, commandName = server.addCommand(options.name, options.timeout, options.command, options.email, options.username)
    if success:
        print "Added command: '{0}'".format(commandName['id'])
    else:
        print "Failed to add command: " + commandName
        sys.exit(1)
