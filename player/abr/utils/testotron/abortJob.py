#!/usr/bin/env python
# coding: utf-8
import json
from optparse import OptionParser
import sys

import testotron

if __name__ == "__main__":
    parser = OptionParser(usage = '%prog [options]')
    parser.add_option("-s", "--server", dest="server", help="Testotron server", default="http://murdock.uk.nds.com/testotron")
    parser.add_option("-j", "--job", dest="jobId", help="Job id to abort")
    parser.add_option("-v", "--verbose ", action="store_true", dest="verbose", default=False, help="enable extra debug information")
    (options, args) = parser.parse_args()

    if options.jobId == None:
        parser.error("invalid option -j, Job Id is required")

    if options.server == None or len(options.server) == 0:
        parser.error("invalid option -s, Server is required")

    server = testotron.Testotron(options.server, options.verbose)
    success, resultMsg = server.abortJob(options.jobId)
    if success:
        print "Aborted job: " + resultMsg
    else:
        print "Failed to abort job: " + resultMsg
