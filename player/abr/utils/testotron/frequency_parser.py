#!/usr/bin/env python
# coding: utf-8
import xml.etree.ElementTree as ET
from optparse import OptionParser
from os import path
import sys

class TestResult:
    def __init__(self):
        self.logFiles = 0
        self.runs = 0
        self.failures = 0
        self.logFailures = set()

    def addResult(self, logNum, failed, ran):
        self.logFiles += 1
        if ran:
            self.runs += 1
        if failed:
            self.failures += 1
            self.logFailures.add(logNum)

def calculate_frequency(basename, last_num):
    basetree = ET.parse("{0}{1}".format(basename, 0))
    baseroot = basetree.getroot()
    xmlTable = {}
    badFiles = set()
    for i in range(last_num+1):
        try:
            name = "{0}{1}".format(basename, i)
            xmlTable[i] = ET.parse(name).getroot()
        except:
            xmlTable[i] = ET.Element('crash')
            badFiles.add(i)

    frequency = {}
    for testsuite in baseroot.findall('testsuite'):
        name = testsuite.attrib['name']
        frequency[name] = {}
        for testcase in testsuite.findall('testcase'):
            frequency[name][testcase.attrib['name']] = TestResult()

    for i in range(last_num+1):
        for testsuite in xmlTable[i].findall('testsuite'):
            name = testsuite.attrib['name']
            if name not in frequency: # new testsuite after first run
                frequency[name] = {}     
            for testcase in testsuite.findall('testcase'):
                ran = (testcase.get('status') == 'run' or testcase.get('status') is None)
                failed = (not testcase.find('failure') is None)
                testname = testcase.attrib['name']
                if testname not in frequency[name]: # new test after first run
                    frequency[name][testname] = TestResult()
                frequency[name][testname].addResult(i, failed, ran)

    return frequency, badFiles

def print_results(frequency, badFiles, last_num):
    maxWidth = 0
    for name, suite in frequency.iteritems():
        if len(name + " ***") > maxWidth:
            maxWidth = len(name + " ***")
        for test, results in suite.iteritems():
            if len(test + ": 1000 / 1000") > maxWidth:
                maxWidth = len(test + ": 1000 / 1000")
#    maxWidth = 151

    worstTests = []

    paddedStr = "{0: >" + str(maxWidth) + "s}";
    outputStr = paddedStr + ": {1: >5d} / {2} ({3:.2%})"
    print ("Test failure frequency analysis: {0} test repetitions".format(last_num+1))
    for name, suite in frequency.iteritems():
        print paddedStr.format(name + " ***")
        for test, result in suite.iteritems():
            if result.runs > 0:
                failures = result.failures/float(result.runs)
                if failures > 0:
                    worstTests.append((failures, name, test)) 
                line = outputStr.format(test, result.failures, result.runs, failures)
            else:
                line = (paddedStr + ":   not run").format(test)
            if result.failures > 0:
                line = line + " *** " + str(sorted(list(result.logFailures)))
            print line
        print

    if len(badFiles) > 0:
        print "Missing (crashed) test results: {0} / {1} ({2:.2%})".format(len(badFiles), last_num+1, len(badFiles)/float(last_num+1))
        print sorted(list(badFiles))
    else:
        print "No Missing (crashed) tests"

    if len(worstTests) > 0:
        worstTests.sort(key=lambda x: x[0], reverse=True) # sort descending by percentage failed
        worstTests = worstTests[0:10] # only top 10
        print
        print "Top {0} failures: ".format(len(worstTests))
        for test in worstTests:
            name = test[1] + " " + test[2]
            print "{0:.1%} {1}".format(test[0], name)
        print

if __name__ == "__main__":
    parser = OptionParser()
    parser.add_option("-b", "--basename", dest="basename", help="The base file name of the xml test files before sequential numbering, defaults to xml_log if not specified", default="xml_log")
    parser.add_option("-l", "--last_num", type="int", dest="last_num", help="The last number of the set of files to parse")
    (options, args) = parser.parse_args()
    if options.basename == None or options.last_num == None:
        parser.print_help()
        sys.exit(2)
    else:
        firstFile = "{0}{1}".format(options.basename, 0)
        if path.isfile(firstFile):
            frequencyTable, missingTests = calculate_frequency(options.basename, options.last_num)
            print_results(frequencyTable, missingTests, options.last_num)
        else:
            sys.exit("First result file is missing: " + firstFile)
