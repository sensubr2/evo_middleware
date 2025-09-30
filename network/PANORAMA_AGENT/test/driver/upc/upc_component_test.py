from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import CPE
from framework.pan_const import *

import os
import time
import urllib2
import unittest2

from fusion.status import *
from xml.dom import minidom
doc = minidom.getDOMImplementation().createDocument(None, None, None)

class ComponentTests(pan_unittest.PanTestCase):

    
    '''
    classdocs
    '''

    def __init__(self, methodName='runTest'):
        super(ComponentTests, self).__init__(methodName)
        if os.environ.get('TRANSPORT'):
            from framework.fw_common import active_pan_wrapper
                

    def _startToInform(self, SetTime=True):
        if active_pan_wrapper.runLevel!=4:
            test_logger.debug('trying to move  INIT ring level')
            active_pan_wrapper.updateConfigFile(('generic','dm_file_name','/NDS/config/Fusion_DM.csv'))
            status = active_pan_wrapper.setRunLevelRequest(SYSINIT_INITIALIZE)
            self.assertEqual(status, SYSINIT_STATUS_OK)
            test_logger.debug('moved to INIT ring level')
            active_pan_wrapper.setTime()
            time.sleep(2)
            status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PREPARE)
            self.assertEqual(status, SYSINIT_STATUS_OK)
            test_logger.debug('moved to PREPARE ring level')
            status = active_pan_wrapper.setRunLevelRequest(SYSINIT_ACTIVE)
            self.assertEqual(status, SYSINIT_STATUS_OK)
            active_pan_wrapper.proxy.call_cb(4, PREFS_API_TERMINAL_HDMI_STATE_UNDEF)
            active_pan_wrapper.proxy.call_cb(6, PREFS_API_SYSTEM_STATE_NOTIFICATION_ACTIVE)
            test_logger.debug('moved to ACTIVE ring level')
            status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PVR)
            self.assertEqual(status, SYSINIT_STATUS_OK)
            test_logger.debug('moved to PVR ring level')
        else:
            try:
                tmp=self.cpe.waitForInform(1)
                return tmp
            except:
                pass
            active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        return self.cpe.waitForInform()
        
    def test_0601_GetRPCMethods(self):
        self._startToInform()
        exp_methods = ['AddObject','DeleteObject','GetRPCMethods', 'SetParameterValues', 'GetParameterValues', 'GetParameterNames', 'SetParameterAttributes', 'GetParameterAttributes', 'Reboot', 'X_NDS_COM_Reset', 'Upload', 'Download']
        exp_methods.sort()
        rep_methods = self.cpe.GetRpcMethods()
        self.cpe.close_conn()
        rep_methods.sort()
        self.assertListEqual(rep_methods, exp_methods)

    def test_0805_SetParameterValues_ChangeReadOnlyParameter(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse = self.cpe.waitForInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '6 CONNECTION REQUEST')
        # set read only param
        self.assertTrue(self.cpe.SetParameterValuesFault([('Device.DeviceInfo.Description', 'X')], '9008'))             

    def test_0806_SetParameterValues_InvalidParameterName(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse = self.cpe.waitForInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '6 CONNECTION REQUEST')
        # set Invalid parameter name
        self.assertTrue(self.cpe.SetParameterValuesFault([('Device.Cool', 'Y')], '9005'))
    
    def test_0807_SetParameterValues_InvalidType(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse = self.cpe.waitForInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '6 CONNECTION REQUEST')
        # set Invalid parameter type - string instead of int
        self.assertTrue(self.cpe.SetParameterValuesFault([('Device.X_NDS_COM_Obj.History.HardDiskTimeDepth', 'Z')], '9006'))
       
    def test_0808_SetParameterValues_InvalidValue(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse = self.cpe.waitForInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '6 CONNECTION REQUEST')
        # set Invalid parameter value, SCARTTVVideoFormat could be only = CVBS/RGB/YUV/YC
        self.assertTrue(self.cpe.SetParameterValuesFault([('Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat', 'eRGB')], '9007'))

    def test_0810_SetParameterValues_PrimaryFaultCode(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse = self.cpe.waitForInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '6 CONNECTION REQUEST')
        # set more than one wrong parameter (the first one is right), and check the primary fault code == 9003 
        self.assertTrue(self.cpe.SetParameterValuesFault([('Device.X_NDS_COM_Obj.EPGSettings.Language', 'HEB'),('Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat', 'xRGB'),('Device.Cool', 'Y')], ["9007", "9005"]))

    def test_0814_SetParameterValues_FaultCodeList(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse = self.cpe.waitForInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '6 CONNECTION REQUEST')
        # set more than one wrong parameter
        self.assertTrue(self.cpe.SetParameterValuesFault([('Device.X_NDS_COM_Obj.History.HardDiskTimeDepth', 'Z'), ('Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat', 'xRGB')], ["9006", "9007"]))

    def test_0901_GetParameterValues_SameParameter(self): 
        self._startToInform()
        valueList = self.cpe.GetParameterValues([('Device.DeviceInfo.Description'), ('Device.DeviceInfo.Description')])
        value1 = valueList[0]
        value2 = valueList[1]
        self.assertEqual(value1, value2)

    def test_0904_GetParameterValues_InvalidParameterName(self): 
        self._startToInform()
        self.assertTrue(self.cpe.GetParameterValuesFault(['Device.X_NDS_COM_Obj.AVSettings.blabla'], '9005'))

    def test_1001_GetParameterNames_EmptyPath_NextLevelTrue(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse=self.cpe.waitForInform()
        deviceParamNames=self.cpe.GetParameterNames("Device.", True)
        deviceParamList=[]
        for nextParam in deviceParamNames:
            deviceParamList.append(nextParam[0])
        paramNames=self.cpe.GetParameterNames("", True)
        paramList=[]
        for nextParam in paramNames:
            paramList.append(nextParam[0])
        deviceParamList.sort()
        paramList.sort()
        self.assertListEqual(deviceParamList, paramList)

    def test_1003_GetParameterNames_PathIsParameter_NextLevelTrue(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse=self.cpe.waitForInform()
        self.assertTrue(self.cpe.GetParameterNamesFault("Device.DeviceInfo.UpTime", True, '9003'))

    def test_1005_GetParameterNames_InvalidParameterName(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse=self.cpe.waitForInform()
        self.assertTrue(self.cpe.GetParameterNamesFault("Device.DeviceInfo", True, '9005'))
        self.assertTrue(self.cpe.GetParameterNamesFault("Device.deviceinfo.", True, '9005'))
        self.assertTrue(self.cpe.GetParameterNamesFault("Device.DeviceInfo..", True, '9005'))
        self.assertTrue(self.cpe.GetParameterNamesFault("Device..DeviceInfo.", True, '9005'))
        self.assertTrue(self.cpe.GetParameterNamesFault("Device.blabla.", True, '9005'))

    def test_1006_GetParameterNames_EmptyPath_NextLevelFalse(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        informResponse=self.cpe.waitForInform()

        deviceParamNames=self.cpe.GetParameterNames("Device.", False)
        deviceParamList=[]
        for nextParam in deviceParamNames:
            deviceParamList.append(nextParam[0])
        
        paramNames=self.cpe.GetParameterNames("", False)
        paramList=[]
        for nextParam in paramNames:
            paramList.append(nextParam[0])
 
        deviceParamList.sort()
        paramList.sort()
        self.assertListEqual(deviceParamList, paramList)



    @classmethod
    def setUpClass(cls):
        active_pan_wrapper.configureStubs()

    @classmethod
    def tearDownClass(cls):
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.echo("~~~~DONE_TESTING")

if __name__ == '__main__':
     unittest2.main(verbosity=2)
        
        
