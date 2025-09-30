from framework.pan_unittest import PanTestCase
from framework import active_pan_wrapper
from framework import fw_common
from framework.fw_common import test_logger
from framework.CPE import CPE
from framework.pan_const import *

import os
import re
import time
import urllib2
import unittest2
import inspect

from xml.dom import minidom

doc = minidom.getDOMImplementation().createDocument(None, None, None)

def getLastRead(t):
	if re.match('.*LastRead.*', t[0]):
		return t[0]
	else :
	    return None

def getLastReadVal(t):
	if re.match('.*LastRead.*', t[0]):
		return t
	else :
	    return None

def getTS(t):
	if re.match('.*Time.*', t[0]):
		return t[0]
	else :
	    return None

class COXBasicTest(PanTestCase):

    def __init__(self, methodName='runTest'):
         super(COXBasicTest, self).__init__(methodName)
         self.paramDic = {'AppCrashes':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]},
                             'BitRate':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'CatalogRetrievalDuration':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'CdnErrors':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'ChCh': {'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'ConcurrencyErrors':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'D3ModemCheckErrors':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'DroppedFrames':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'ErrorsStat':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'InHomeErrors':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'LoginDuration':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'MbTransfered':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'SegmentDownloaded':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'Stalls':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]}, 
                             'LaunchDuration':{'LastRead':None,'LogNumberOfEntries':None,'Value':[], 'Time':[]},}

         self.paramType = ['LastRead','LogNumberOfEntries', 'Time', 'Value'];


    def setUp(self):
        fw_common.setLogFile(self.id())
        active_pan_wrapper.echo('~~~~START_'+ self.id())
        active_pan_wrapper.proxy.remove_set()
        active_pan_wrapper.proxy.pan_init_wrapper(PanTestCase._acs.url)
        PanTestCase._acs.start_serving()
        self.cpe = PanTestCase._cpe
        self.acs=PanTestCase._acs
       
    def tearDown(self):
        active_pan_wrapper.proxy.pan_term_wrapper()
        active_pan_wrapper.echo('~~~~END_'+ self.id())
        if self.cpe is not None:
            try:
                self.cpe.close_conn()
            except BaseException, e:
                pass
            self.cpe = None
        PanTestCase._acs.stop_serving()
        fw_common.closeLogFile()
        time.sleep(0.5)
        
    def getAcsURL(self):
        return PanTestCase._acs.url

    def resetParamDic(self):
        for k, v in self.paramDic.items():
            for kk in v:
                if isinstance(v[kk], list):
                    v[kk] = []
                else :
                    v[kk] = None

    def getDeviceDot(self):
        self.resetParamDic()
        values =  self.cpe.GetParameterValues(['Device.'])

        def tester(p):
            if re.match('.*X_NDS_COM_Obj.*', p[0]):
                return p
            else:
                return None

        #Only keeping X_NDS_COM_Obj values
        v = filter(tester, values)
        #Finding which parameter and which type and put it where it needs to be put
        for t in v:
            w = t[0].split('.')
            param = w[3]
            if w[4] == 'Log':
                param_type = w[6]
            else :
                param_type = w[4]
            try:
                self.paramDic[param][param_type].append(t[1])
            except AttributeError:
                self.paramDic[param][param_type] = t[1]            
        return values
 
    def makeTransaction(self):
#Get the full tree
        self.getDeviceDot()
#Set the index to the value read + number of entries and then interrogate again the CPE to the new indexes
        for k,v in self.paramDic.items():
            p = 'Device.X_NDS_COM_Obj.History.%s.LastRead' %(k)
            newIndex = int(v['LastRead']) + int(v['LogNumberOfEntries']) 
            self.cpe.SetParameterValues([(p,str(newIndex))])
            read_val_list = self.cpe.GetParameterValues([p])
            if read_val_list[0][1] != str(newIndex):
                raise BaseException('index %s had been set to %d, but actual value is %s' %(p,newIndex,read_val_list[0][1]))
            v['LastRead'] = read_val_list[0][1]
            
#       This test makes a simple transaction. 
#       It is just to check we don't get any exception '''
    def _test_make_simple_transaction(self):

        self.cpe.waitForInform()
        self.makeTransaction()
        self.cpe.close_conn()

#       This test is getting two times in row the values of the full
#       tree (we discard DeviceInfo and ManagementServer) and check
#       that we get the same values 
    def test_getDeviceDot_twice(self):

        self.cpe.waitForInform()
        get_vals1 = self.getDeviceDot()
        get_vals2 = self.getDeviceDot()
        self.assertTrue(get_vals2 == get_vals1)
        self.cpe.close_conn()

#       This test makes two full transactions in row and check
#       the LastRead indexes has the proper values 
    def _test_make_transaction_twice(self):
        
        param_dic1 = {}
        param_dic2 = {}

        self.cpe.waitForInform()
        self.makeTransaction()
        
        for k,v in self.paramDic.items():
            param_dic1[k] = v.copy()

        self.makeTransaction()
        
        for k,v in self.paramDic.items():
            param_dic2[k] = v.copy()

        for k,v in param_dic1.items():
#Check that the LastRead indexes of the first transaction has been incremented after the second transaction by the number of entries
# found in the seciond transaction
            self.assertTrue(int(param_dic2[k]['LastRead']) == (int(param_dic2[k]['LogNumberOfEntries']) + int(v['LastRead'])))
        self.cpe.close_conn()

    def recurseParameterNames(self, param):
        paramNames=self.cpe.GetParameterNames(param, True)
#        self.assertNotEqual(len(paramNames),0)
        for nextParam in paramNames:
            self.assertNotEqual(param, nextParam[0])
            self.assertEqual(param, nextParam[0][:len(param)])
            if nextParam[0][-1:]=='.':
                self.recurseParameterNames(nextParam[0])
            else:
                self.params.append(nextParam[0])

    def test_parameters_discovery(self):
        self.cpe.waitForInform()
        self.params=[]
        self.recurseParameterNames(u"Device.")
        for param in self.params:
            self.cpe.GetParameterValues([param])

  

