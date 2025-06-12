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
    parser.add_option("-n", "--name", dest="name", help="Name for the Job")
    parser.add_option("-c", "--cmdname", dest="cmdname", help="Name of the command to run")
    parser.add_option("-g", "--group", dest="group", help="Name of the group")
    parser.add_option("-t", "--stbtype", dest="stbtype", help="Type of STB that the command should run on")
    parser.add_option("-f", "--feed ", dest="feed", help="Feed that the Command requires to run")
    parser.add_option("-p", "--precmd ", dest="precmd", help="Commands to be executed before the command, use '-' to pass via stdin")
    parser.add_option("-v", "--verbose ", action="store_true", dest="verbose", default=False, help="enable extra debug information")
    (options, args) = parser.parse_args()

    if options.name == None:
        parser.error("invalid option -n, Name is required")
    if options.cmdname == None:
        parser.error("invalid option -c, Command name is required")
    if options.group == None:
        parser.error("invalid option -g, Group is required")
    if options.stbtype == None:
        parser.error("invalid option -t, STB type is required")

    if options.precmd == '-':
        if options.verbose:
            print "reading precmd from stdin"
        options.precmd = ''
        for line in fileinput.input('-'):
            options.precmd += line
        if len(options.precmd) == 0:
            options.precmd = None
        else:
            if options.verbose:
                print "precmd from stdin: '{0}'".format(options.precmd)

    if options.server == None or len(options.server) == 0:
        parser.error("invalid option -s, Server is required")

    server = testotron.Testotron(options.server, options.verbose)
    success, result = server.addJob(options.name, options.cmdname, options.group, options.stbtype, options.feed, options.precmd)
    if success:
        print "Added job: {0}".format(result['id'])
    else:
        print "Failed to add job: " + result
        sys.exit(1)
