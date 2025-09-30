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

from evo.status import *
from stubs.utils import SerializeParamList

from xml.dom import minidom
doc = minidom.getDOMImplementation().createDocument(None, None, None)

class enpab2tests(pan_unittest.PanTestCase):
    
    '''
    classdocs
    '''

    def __init__(self, methodName='runTest'):
        super(enpab2tests, self).__init__(methodName)
        if pan_unittest.PanTestCase._initedACS == 0:
            pan_unittest.PanTestCase.resetAcs("",4323)
            pan_unittest.PanTestCase._initedACS = 1

    def _testParam_SerialNumber(self):
        self.cpe.GetParameterValues(["Device.DeviceInfo."])
    
    def _testParam_Tuner(self):    
        self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.RFTuner.1."])
        self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.RFTuner.2."])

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

    def _testRecurseParamNames(self):
        self.params=[]
        self.recurseParameterNames(u"Device.")
        for param in self.params:
            self.cpe.GetParameterValues([param])

    def _testMemoryPool(self): #TODO E when all parameters have stubs
        param=""
        for i in range(0,80000):
            param = param + "A"
        self.cpe.SetParameterNotificationAttrib("Device.", CPE.PARAM_NOTIFICATION_PASSIVE)
        self.cpe.GetParameterAttributes("Device.")
        self.cpe.GetParameterNames("Device.", False)
        self.cpe.GetParameterValues(["Device."])
        with self.assertRaises(Exception) as ex:
            self.cpe.GetParameterValues([param])
        self.assertEqual(ex.exception[1]['cwmp:Fault']['FaultCode'], '9004')
        self.cpe.SetParameterNotificationAttrib("Device.", CPE.PARAM_NOTIFICATION_OFF)
        

    def _testReboot(self): 
        resp = self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        reboot_response = resp.getElementsByTagName("cwmp:RebootResponse")
        self.assertNotEqual(reboot_response, [])
        self.cpe.close_conn()
        informResponse = self.cpe.waitForInform(300) #5minutes - to get the STB to reboot
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][0]['EventCode'], '1 BOOT')
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][1]['EventCode'], 'M Reboot')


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
   

    def setUp(self):
        fw_common.setLogFile(self.id())        
        self.cpe = pan_unittest.PanTestCase._cpe
        self.acs=pan_unittest.PanTestCase._acs

    def tearDown(self):
        fw_common.closeLogFile()

    @classmethod
    def setUpClass(cls):
        pan_unittest.PanTestCase._acs.start_serving()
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
        
        
