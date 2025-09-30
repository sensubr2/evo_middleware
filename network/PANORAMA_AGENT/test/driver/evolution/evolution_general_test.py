from framework import pan_unittest
from framework import active_pan_wrapper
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

class EVOLUTIONGeneralTests(pan_unittest.PanTestCase):
    
    '''
    classdocs
    '''

    def __init__(self, methodName='runTest'):
        super(EVOLUTIONGeneralTests, self).__init__(methodName)
        if os.environ.get('TRANSPORT'):
            from framework.fw_common import active_pan_wrapper                

    def _startToInform(self, SetTime=True):
        if active_pan_wrapper.isInit == False:
            test_logger.debug('trying to init panorama')
            active_pan_wrapper.updateConfigFile(('generic','dm_file_name','/NDS/config/EVOLUTION_DM.csv'))
            status = active_pan_wrapper.panMwInit()
            self.assertEqual(status, 0)
        else:
            try:
                tmp=self.cpe.waitForInform(1)
                return tmp
            except:
                pass
            active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        return self.cpe.waitForInform(40)
    
    def _testDirtyBoot(self):
        if active_pan_wrapper.isInit == True:
            test_logger.debug('trying to term panorama')
            status = active_pan_wrapper.panMwTerm()
            self.assertEqual(status, 0)
        active_pan_wrapper.removeLiveFiles()
        #active_pan_wrapper.configureStubs()
        informResponse = self._startToInform()
        self._verifyInformEvents('0 BOOTSTRAP,1 BOOT'.split(','),informResponse)
        self.cpe.close_conn()
        status = active_pan_wrapper.panMwTerm()
        informResponse = self._startToInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '1 BOOT')
        self.cpe.close_conn()
        status = active_pan_wrapper.panMwTerm()
        ''' TODO E Dirty Boot
        active_pan_wrapper.proxy.set_stub_out_param("PDM_FS_GetDirtyFlag","bool","isDirty","1",1,False)
        informResponse = self._startToInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][1]['EventCode'], 'M X_NDS__COM_UNEXPECTED_SHUTDOWN')
        self.cpe.close_conn()
        active_pan_wrapper.panMwTerm()
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.proxy.set_stub_out_param("PDM_FS_GetDirtyFlag","bool","isDirty","1",1,False)
        informResponse = self._startToInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][2]['EventCode'], 'M X_NDS__COM_UNEXPECTED_SHUTDOWN')
        active_pan_wrapper.proxy.set_stub_out_param("PDM_FS_GetDirtyFlag","bool","isDirty","0",1,False)
        '''
        
    def testEVOLUTIONMethods(self):
        self._startToInform()
        exp_methods = ['AddObject','DeleteObject','GetRPCMethods', 'SetParameterValues', 'GetParameterValues', 'GetParameterNames', 'SetParameterAttributes', 'GetParameterAttributes', 'Reboot', 'X_NDS_COM_Reset']
        exp_methods.sort()
        rep_methods = self.cpe.GetRpcMethods()
        rep_methods.sort()
        self.assertListEqual(rep_methods, exp_methods)

    def testCantChangeNotification(self):
        self._startToInform()
        for param in ["Device.", "Device.X_NDS_COM_Obj.HardDisk.1.FreeNetworkQuota", "Device.DeviceInfo.SerialNumber"]: # TODO E add "Device.X_NDS_COM_Obj.HardDisk.", 
            tmp = self.cpe.GetParameterNotificationAttrib(param)
            with self.assertRaises(Exception):
                self.cpe.SetParameterNotificationAttrib(param,CPE.PARAM_NOTIFICATION_ACTIVE)
            self.assertEqual(tmp, self.cpe.GetParameterNotificationAttrib(param))
            self.cpe.SetParameterNotificationAttrib(param, CPE.PARAM_NOTIFICATION_PASSIVE)
            self.assertNotEqual(tmp, self.cpe.GetParameterNotificationAttrib(param))
            self.cpe.SetParameterNotificationAttrib(param,CPE.PARAM_NOTIFICATION_OFF)
        #TODO E any active params in Evo?
        #for param in ["Device.X_NDS_COM_Obj.VODStats.TotalFailureThresholdCrossed","Device.X_NDS_COM_Obj.HeadendServices.LastAMSProxyFailure", "Device.X_NDS_COM_Obj.HeadendServices."]:
            #tmp = self.cpe.GetParameterNotificationAttrib(param)
            #self.cpe.SetParameterNotificationAttrib(param,CPE.PARAM_NOTIFICATION_ACTIVE)
            #self.assertNotEqual(tmp, self.cpe.GetParameterNotificationAttrib(param))
            #self.cpe.SetParameterNotificationAttrib(param,CPE.PARAM_NOTIFICATION_OFF)
            #self.assertEqual(tmp, self.cpe.GetParameterNotificationAttrib(param))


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

    def testRecurseParamNames(self): #TODO E when all parameters have stubs
        self._startToInform()
        self.cpe.close_conn()
        self._startToInform()
        self.params=[]
        self.recurseParameterNames(u"Device.")
        for param in self.params:
            self.cpe.GetParameterValues([param])

    def _testMemoryPool(self): #TODO E when all parameters have stubs
        self._startToInform()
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


    #TODO E instead of UAM and EPG
    #def report_osd(self, osd):
    #def report_recording(self, channel_name, channel_number, duration, type, event_name, file_size, start_time):
    #def report_part_rec(self, channel_name, channel_number, duration, type, event_name, file_size, sst, start_time, reason):
    #def report_fail_rec(self, channel_name, channel_number, type, event_name, sst, reason):
    #def testRecordings(self):
    #def testOSDs(self):
    #def testEPGVer(self):
    #def testPanoramaVer(self):
    #def _notifyVodSession(self, sessionName, failures):
    #def _notify2VodSessions(self, sessionName, failures, sessionName2, failures2):
    #def _testTunerSampler(self): #TODO E tuner CB (callPANCB in stubs.c)
    #def _testTVGuideBackground(self):
    
    def _testHDSampler(self): #TODO E when have a stub instead of SPM
        self._startToInform()
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        hdMaxTempRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.MaxRecordedTemperature"])
        hdMaxTemp = hdMaxTempRes[0][1]
        self.assertEqual(numHDRes[0][1], '0')
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.HardDiskTimeDepth','100'),
                                     ('Device.X_NDS_COM_Obj.History.HardDiskPollingInterval','2')])
        self.cpe.close_conn()
        active_pan_wrapper.proxy.set_stub_out_param("SPM_API_Disk_GetProperty","int32_t","value","666",1,False)
        self._startToInform()
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertNotEqual(numHDRes[0][1], '0')
        numSamples=numHDRes[0][1]
        self.cpe.close_conn()
        active_pan_wrapper.panMwTerm()
        self._startToInform()
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        hdMaxTempRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.MaxRecordedTemperature"])
        self.assertNotEqual(numHDRes[0][1], numSamples)
        self.assertNotEqual(hdMaxTempRes[0][1], hdMaxTemp)
   
    def _testReboot(self): #TODO E stubing reboot command
        self._startToInform()
        #cleanup shutdown event tracker
        active_pan_wrapper.proxy.get_shutdown_type()
        resp = self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        reboot_response = resp.getElementsByTagName("cwmp:RebootResponse")
        self.assertNotEqual(reboot_response, [])
        self.cpe.close_conn()
        informResponse = self.cpe.waitForInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][0]['EventCode'], '1 BOOT')
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][1]['EventCode'], 'M Reboot')
        self.cpe.close_conn()
        count,type=active_pan_wrapper.proxy.get_shutdown_type()
        self.assertEqual(count,1)
        self.assertEqual(type,'CLEAN_RESTART')

    def _testReset(self): #TODO E we need real shutdown from a stub. if fusion, SPM's stub, open a thread that send runlevel 6,1,2,3,4...
        actions = [('FormatDisk','FULL_SYSTEM_RESET'),
                   ('FactoryReset','FACTORY_RESET'),
                   ('FactoryResetRetainingRecordings','FACTORY_RESET_RETAINING_CONTENT')]
        self._startToInform()
        rpc_node = doc.createElement('cwmp:X_NDS_COM_Reset')
        cmd_type_node = doc.createElement('CommandType')
        rpc_node.appendChild(cmd_type_node)
        
        for c in cmd_type_node.childNodes:
            cmd_type_node.removeChild(c)
        cmd_type_node.appendChild(doc.createTextNode("askaaaaaaaaa"))
        with self.assertRaises(Exception):
            self.cpe.customRpc(rpc_node)

        active_pan_wrapper.proxy.set_shutdown_ret(FOO_API_STATUS_FAILURE);
        for c in cmd_type_node.childNodes:
            cmd_type_node.removeChild(c)
        cmd_type_node.appendChild(doc.createTextNode("FormatDisk"))
        self.cpe.customRpc(rpc_node)
        self.cpe.close_conn()
        tmp = self._startToInform()
        self.assertEqual(tmp['cwmp:Inform']['Event']['EventStruct']['EventCode'], '6 CONNECTION REQUEST')
        active_pan_wrapper.proxy.set_shutdown_ret(FOO_API_STATUS_OK);

        for cmdType,shutdownType in actions:
            active_pan_wrapper.proxy.get_shutdown_type()
            for c in cmd_type_node.childNodes:
                cmd_type_node.removeChild(c)
            cmd_type_node.appendChild(doc.createTextNode(cmdType))
            self.cpe.customRpc(rpc_node)
            self.cpe.close_conn()
            self.cpe.waitForInform()
            actualShutdownType=active_pan_wrapper.proxy.get_shutdown_type()
            self.assertEqual([1,shutdownType],actualShutdownType)
        self.cpe.close_conn()
    
    @unittest2.skip('fails in HTTP')
    def testTerminateDuringSession(self):
        self._startToInform()
        active_pan_wrapper.panMwTerm()

    def testFailureDuringSession(self):
        informResponse = self._startToInform()
        self.assertNotEqual(len(informResponse['cwmp:Inform']['Event']),0)
        self.cpe.acs.ignore_post()
        informResponse = self.cpe.waitForInform(40)
        self.assertEqual(len(informResponse['cwmp:Inform']['Event']),0)

    def testAddDeleteObject(self):
        self._startToInform()
        with self.assertRaises(Exception):
            self.cpe.AddObject("Device.X_NDS_COM_Obj.RFTuner.", "bla")
        with self.assertRaises(Exception):
            self.cpe.AddObject("Parameter.That.Doesnt.Exist", "bla")
        with self.assertRaises(Exception):
            self.cpe.DeleteObject("Device.X_NDS_COM_Obj.RFTuner.", "bla")

    @unittest2.skipIf(socket.gethostname()=='atom', "takes too long")
    def testPeriodic(self):
        # -test peridic (0,true) fail(11)
        self._startToInform()
        self.cpe.SetParameterValues([('Device.ManagementServer.PeriodicInformEnable', 'true')])
        self.cpe.close_conn()
        with self.assertRaises(Exception):
            self.cpe.waitForInform(11)
        
        # -test peridic (10,fail) fail(11)
        self._startToInform()
        self.cpe.SetParameterValues([('Device.ManagementServer.PeriodicInformEnable', 'false'),
                                     ('Device.ManagementServer.PeriodicInformInterval', '10')])
        self.cpe.close_conn()
        with self.assertRaises(Exception):
            self.cpe.waitForInform(11)
        
        # -test peridic (10,true) success(11)&success(11)&fail(4) (the fail(4) is for checking not immidately periodic after periodic)
        self._startToInform()
        self.cpe.SetParameterValues([('Device.ManagementServer.PeriodicInformEnable', 'true')])
        self.cpe.close_conn()
        informResponse = self.cpe.waitForInform(11)
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '2 PERIODIC')
        self.cpe.close_conn()
        informResponse = self.cpe.waitForInform(11)
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '2 PERIODIC')
        self.cpe.close_conn()
        with self.assertRaises(Exception):
            self.cpe.waitForInform(4)

        # -wait for inform after fail(4)
        informResponse = self.cpe.waitForInform(11-4)
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '2 PERIODIC')        
        
        # -test peridic (10,fail) fail(11) again ("test disabling periodic")
        self.cpe.SetParameterValues([('Device.ManagementServer.PeriodicInformEnable', 'false')])
        self.cpe.close_conn()
        with self.assertRaises(Exception):
            self.cpe.waitForInform(11)


    @unittest2.skipIf(socket.gethostname()=='atom', "takes too long")
    def testRetry(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.ignoreInform()
        #for interval in [5,10,20,40,80,160,320,640,1280,2560,2560,5120]:
        for interval in [5,10,20]:
            with self.assertRaises(Exception):
                self.cpe.waitForInform(interval)
            self.cpe.ignoreInform(interval)
        

    #def _testHDMI(self): #TODO E no CB (callPANCB in stubs.c)
        self._startToInform()
        #               PREFS ENUM                                                HDMI STATE       HDCP STATE
        hdmiOptions = [[PREFS_API_TERMINAL_HDMI_STATE_UNDEF,                      "Off",           "No Device"],
                       [PREFS_API_TERMINAL_HDMI_STATE_HDMI_OFF,                   "Off",           "No Device"],
                       [PREFS_API_TERMINAL_HDMI_STATE_HDMI_NOT_AVAILABLE,         "Not Available", "No Device"],
                       [PREFS_API_TERMINAL_HDMI_STATE_HDCP_DISABLED,              "Connected",     "Disabled"],
                       [PREFS_API_TERMINAL_HDMI_STATE_HDCP_ENCRYPTING,            "Connected",     "Authorized"],
                       [PREFS_API_TERMINAL_HDMI_STATE_HDCP_NOT_AVAILABLE,         "Connected",     "Not Authorized"],
                       [PREFS_API_TERMINAL_HDMI_STATE_HDCP_NOT_AVAILABLE_MESSAGE, "Connected",     "Not Authorized"],
                       [PREFS_API_TERMINAL_HDMI_STATE_HDCP_ERROR,                 "Connected",     "Error"],
                       [PREFS_API_TERMINAL_HDMI_STATE_HDCP_REVOCATION,            "Connected",     "Error"],
                       [PREFS_API_TERMINAL_HDMI_STATE_HDCP_AUTHENTICATING,        "Connected",     "Authorized"],
                       [PREFS_API_TERMINAL_HDMI_STATE_LAST_VALUE,                 "Connected",     "undef"]]
        for hdmiOption in hdmiOptions:
            active_pan_wrapper.proxy.call_cb(4, hdmiOption[0])#hdmi state
            hdmiState = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.HDCP.Status", "Device.X_NDS_COM_Obj.HDMI.Status"])
            self.assertEqual(hdmiState[1][1], hdmiOption[1])
            self.assertEqual(hdmiState[0][1], hdmiOption[2])


    def testInvalidIndexes(self):
        self._startToInform()
        with self.assertRaises(Exception) as ex:
           self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LED.0.State'])
        self.assertEqual(ex.exception[1]['cwmp:Fault']['FaultCode'], '9005')
        with self.assertRaises(Exception) as ex:
           self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.RFTuner.7.Frequency'])
        self.assertEqual(ex.exception[1]['cwmp:Fault']['FaultCode'], '9002')




    @classmethod
    def tearDownClass(cls):
        active_pan_wrapper.panMwTerm()
        active_pan_wrapper.echo("~~~~DONE_TESTING")




if __name__ == '__main__':
     unittest2.main(verbosity=2)
        
        
