#!/usr/bin/env python
# coding: utf-8
import json
from optparse import OptionParser
import sys

import testotron

if __name__ == "__main__":
    parser = OptionParser(usage = '%prog [options] [username]')
    parser.add_option("-s", "--server", dest="server", help="Testotron server", default="http://murdock.uk.nds.com/testotron")
    parser.add_option("-u", "--username", dest="username", help="Optional Username for job filtering")
    parser.add_option("-t", "--stbtype", dest="stbtype", help="Type of STB that the command should run on")
    parser.add_option("-w", "--waiting", dest="waiting", action="store_true", default=False, help="filter only pending jobs")
    parser.add_option("-v", "--verbose ", action="store_true", dest="verbose", default=False, help="enable extra debug information")
    (options, args) = parser.parse_args()

    if options.username == None and len(args) > 0:
        options.username = args[0]

    if options.server == None or len(options.server) == 0:
        parser.error("invalid option -s, Server is required")

    server = testotron.Testotron(options.server, options.verbose)
    success, jobList = server.listJobs(options.username)
    if success:
        print "Got {0} Jobs".format(len(jobList))
        jobCount = 0
        for job in jobList:
            printJob = True
            if options.waiting and job['status'] != "WAIT":
                printJob = False
            if options.stbtype != None and job['stbtype'] != options.stbtype:
                printJob = False

            if printJob:
                jobCount = jobCount + 1
                print json.dumps(job, sort_keys=True, indent=4, separators=(',', ': '))

        print "Showing {0} Jobs".format(jobCount)
    else:
        print "Failed to get Job List"
