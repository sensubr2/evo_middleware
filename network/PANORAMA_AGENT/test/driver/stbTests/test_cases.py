from framework import pan_unittest
from framework import fw_common
from framework.fw_common import test_logger
from framework.CPE import CPE
from framework.pan_const import *

import os
import time
import urllib2
from urllib2 import HTTPError
import unittest2
import socket

from xml.dom import minidom
doc = minidom.getDOMImplementation().createDocument(None, None, None)

class test_cases(pan_unittest.PanTestCase):
    '''
    1) all functions that begins with "def test" will be tested
    2) functions with "def _test" will NOT be tested, remove the "_" to enable them.
    3) all tests have one line describing what it does
    4) In this line: "pan_unittest.PanTestCase.resetAcs("",4323)" you can change ACS's port if needed
    '''

    def __init__(self, methodName='runTest'):
        super(test_cases, self).__init__(methodName)
        if pan_unittest.PanTestCase._initedACS == 0:
            pan_unittest.PanTestCase.resetAcs("",4323) #this is ACS's port
            pan_unittest.PanTestCase._initedACS = 1

    # get values for all parameters and print them
    def testGetAllParams(self):
        self.params=[]
        self.recurseParameterNames(u"Device.")
        results=[]
        for param in self.params:
            if param.startswith("Device.X_NDS_COM_Obj.HardDisk.2."):
                continue
            try:
                test_logger.debug('trying '+param)
                res1 = self.cpe.GetParameterValues([param])
                res2 = res1[0][1]
                test_logger.debug('OK '+param+" val="+str(res2))
            except Exception as e:
                results.append(str(e))
                test_logger.debug('ERROR '+param)

    # example of getting just 1 param, it will print it's value
    def _testParam_Tuner(self):    
        res1 = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.RFTuner.1.Status"])
        test_logger.debug("Tuner1's status="+str(res2))
        
    # example of getting just STB's serial number params,
    # it will print their value in STB's log
    def _testParam_SerialNumber(self):
        self.cpe.GetParameterValues(["Device.DeviceInfo."])
    
    # example of setting parameters' value, and varifing that the value is set
    def _testParam_SetPeriodic(self):
        for value in ('15','100','400'):
            self.cpe.SetParameterValues([('Device.ManagementServer.PeriodicInformInterval',value)])
            res1 = self.cpe.GetParameterValues(['Device.ManagementServer.PeriodicInformInterval'])
            res2 = res1[0][1]
            self.assertEqual(unicode(value),res2)

    # test that make sure getting all parameters is working and they have a value
    def _testRecurseParamNames(self):
        self.params=[]
        self.recurseParameterNames(u"Device.")
        for param in self.params:
            self.cpe.GetParameterValues([param])

    # test reboot command. will wait 5  minutes for STB to reboot and reconnect
    def _testReboot(self): 
        resp = self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        reboot_response = resp.getElementsByTagName("cwmp:RebootResponse")
        self.assertNotEqual(reboot_response, [])
        self.cpe.close_conn()
        informResponse = self.cpe.waitForInform(300) #5minutes - to get the STB to reboot
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][0]['EventCode'], '1 BOOT')
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][1]['EventCode'], 'M Reboot')

    # test "FormatDisk" command
    def _testReset(self): 
        actions = [('FormatDisk','FULL_SYSTEM_RESET')]
        rpc_node = doc.createElement('cwmp:X_NDS_COM_Reset')
        cmd_type_node = doc.createElement('CommandType')
        rpc_node.appendChild(cmd_type_node)
        
        for c in cmd_type_node.childNodes:
            cmd_type_node.removeChild(c)
        cmd_type_node.appendChild(doc.createTextNode("askaaaaaaaaa"))
        with self.assertRaises(Exception):
            self.cpe.customRpc(rpc_node)

        for c in cmd_type_node.childNodes:
            cmd_type_node.removeChild(c)
        cmd_type_node.appendChild(doc.createTextNode("FormatDisk"))
        self.cpe.customRpc(rpc_node)

        for cmdType,shutdownType in actions:
            for c in cmd_type_node.childNodes:
                cmd_type_node.removeChild(c)
            cmd_type_node.appendChild(doc.createTextNode(cmdType))
            self.cpe.customRpc(rpc_node)
            self.cpe.close_conn()
            self.cpe.waitForInform(300)
        self.cpe.close_conn()  
   
    # ----------------------------------------
    # Helper functions, do not change below!
    # ----------------------------------------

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


    def setUp(self):
        fw_common.setLogFile(self.id())        
        self.cpe = pan_unittest.PanTestCase._cpe
        self.setDefaultCPE()
        self.acs=pan_unittest.PanTestCase._acs

    def tearDown(self):
        fw_common.closeLogFile()

    @classmethod
    def setUpClass(cls):
        pan_unittest.PanTestCase._acs.start_serving()
        print("Waiting for STB to connect...")
        test_logger.debug("Waiting for STB to connect...")
        pan_unittest.PanTestCase._cpe.waitForInform(1200)
        
   
    @classmethod
    def tearDownClass(cls):
        if pan_unittest.PanTestCase._cpe is not None:
            try:
                pan_unittest.PanTestCase._cpe.close_conn()
            except BaseException, e:
                pass
            #self.cpe = None
        pan_unittest.PanTestCase._acs.stop_serving()
        
        
        
if __name__ == '__main__':
     unittest2.main(verbosity=2)
        
        
