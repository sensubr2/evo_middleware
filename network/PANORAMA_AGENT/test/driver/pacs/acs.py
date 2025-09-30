#! /usr/local/bin/python

import cwmp
from cwmp import acs_http
from cwmp import CPE
from cwmp import test_logger

from optparse import OptionParser
from time import sleep
import os
import time
import urllib2
from urllib2 import HTTPError
import unittest
import socket
from xml.dom import minidom
import sys

     
def main(port):
    # initializing
    acs = acs_http(("",port),False)
    acs.start_serving()
    cpe = CPE(acs)
    print("Waiting for STB to connect...")
    cpe.waitForInform(1200) # wait this number of seconds for STB to connect to this ACS
    
    # get all parameters' values
    params=[]
    recurseParameterNames(cpe, params, u"Device.")
    for param in params:
        try:
            print('trying '+param)
            res1 = cpe.GetParameterValues([param])
            res2 = res1[0][1]
            print('OK '+param+" val="+unicode(res2))
        except Exception as e:
            print('ERROR '+param)
    #termination
    if cpe is not None:
        try:
            cpe.close_conn()
        except BaseException, e:
            pass
        cpe = None
    acs.stop_serving()
    
def recurseParameterNames(cpe, params, param):
    ''' this is a helper function, getting parameter names recursively '''
    paramNames=cpe.GetParameterNames(param, True)
    if len(paramNames) == 0:
        return params
    for nextParam in paramNames:
        if nextParam[0][-1:]=='.':
            recurseParameterNames(cpe, params, nextParam[0])
        else:
            params.append(nextParam[0])
            
def printUsage():
    print "usage: python acs.py <port>"
    print "port must be a free port number between 1025 and 32767"
    sys.exit(1)
    
if __name__ == '__main__':    
    if len(sys.argv)<2:
        printUsage()
    try:
        port = int(sys.argv[1])
    except:
        printUsage()
    if port<1025 or port>32767:
        printUsage()
    main(port)
    
