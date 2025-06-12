#!/usr/bin/env python
# coding: utf-8
import json
from optparse import OptionParser
import sys

import testotron

if __name__ == "__main__":
    parser = OptionParser(usage = '%prog [options] [jobId]')
    parser.add_option("-s", "--server", dest="server", help="Testotron server", default="http://murdock.uk.nds.com/testotron")
    parser.add_option("-j", "--job", dest="jobId", help="Job Id")
    parser.add_option("-v", "--verbose ", action="store_true", dest="verbose", default=False, help="enable extra debug information")
    (options, args) = parser.parse_args()

    if options.jobId == None and len(args) == 0:
        parser.error("missing option -j, Job Id is required")
    else:
        if options.jobId == None:
            options.jobId = args[0]

    if options.server == None or len(options.server) == 0:
        parser.error("invalid option -s, Server is required")

    server = testotron.Testotron(options.server, options.verbose)
    success, jobStatus = server.showJob(options.jobId)
    if success:
        print "Job Status: " + json.dumps(jobStatus, sort_keys=True, indent=4, separators=(',', ': '))
    else:
        print "Failed to get Job Status"
