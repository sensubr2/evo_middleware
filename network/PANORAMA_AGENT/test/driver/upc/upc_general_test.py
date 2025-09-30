from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import CPE
from framework.pan_const import *
from stubs.default_values import *

import os
import time
import urllib2
from urllib2 import HTTPError
import unittest2
import socket
from copy import deepcopy

from fusion.status import *
from stubs.utils import SerializeParamList

from xml.dom import minidom
doc = minidom.getDOMImplementation().createDocument(None, None, None)

class UPCGeneralTests(pan_unittest.PanTestCase):


    '''
    classdocs
    '''

    def __init__(self, methodName='runTest'):
        super(UPCGeneralTests, self).__init__(methodName)
        if os.environ.get('TRANSPORT'):
            from framework.fw_common import active_pan_wrapper


    def _startToInform(self, SetTime=True, waitForInformArgs={}, dmFileName='/NDS/config/Fusion_DM.csv'):
        if active_pan_wrapper.runLevel!=4:
            active_pan_wrapper.updateConfigFile(('generic','dm_file_name',dmFileName))
            active_pan_wrapper.updateConfigFile(('generic','hard_disk_connected',1))
            test_logger.debug('trying to move  INIT ring level')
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
                waitForInformArgsTemp = deepcopy(waitForInformArgs)
                waitForInformArgsTemp['timeout'] = 1
                tmp=self.cpe.waitForInform(**waitForInformArgsTemp)
                return tmp
            except:
                pass
            active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        return self.cpe.waitForInform(**waitForInformArgs)

    def testAnalogAudioOutput(self):
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.AVSettings.AnalogAudioOutput','Off')])
        propid = active_pan_wrapper.proxy.get_stub_in_param('PREFS_API_TERMINAL_SetPropUint32', 'l_prop_id')
        value = active_pan_wrapper.proxy.get_stub_in_param('PREFS_API_TERMINAL_SetPropUint32', 'l_value')
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.AVSettings.AnalogAudioOutput','On')])
        self.assertEqual(propid,active_pan_wrapper.proxy.get_stub_in_param('PREFS_API_TERMINAL_SetPropUint32', 'l_prop_id'))
        self.assertNotEqual(value,active_pan_wrapper.proxy.get_stub_in_param('PREFS_API_TERMINAL_SetPropUint32', 'l_value'))

    def testDirtyBoot(self):
        if active_pan_wrapper.runLevel!=6:
            active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.configureStubs()
        informResponse = self._startToInform()
        self._verifyInformEvents('0 BOOTSTRAP,1 BOOT'.split(','),informResponse)
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        informResponse = self._startToInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '1 BOOT')
        self.cpe.close_conn()
        #note: this test cannot relly test a dirty boot. It can only test that dirty boot didn't happen.

    def testUPCMethods(self):
        self._startToInform()
        exp_methods = ['AddObject','DeleteObject','GetRPCMethods', 'SetParameterValues', 'GetParameterValues', 'GetParameterNames', 'SetParameterAttributes', 'GetParameterAttributes', 'Reboot', 'X_NDS_COM_Reset', 'Upload', 'Download']
        exp_methods.sort()
        rep_methods = self.cpe.GetRpcMethods()
        rep_methods.sort()
        self.assertListEqual(rep_methods, exp_methods)

    def testCantChangeNotification(self):
        self._startToInform()
        for param in ["Device.X_NDS_COM_Obj.HardDisk.1.FreeNetworkQuota", "Device.X_NDS_COM_Obj.HardDisk.", "Device.DeviceInfo.SerialNumber"]:
            tmp = self.cpe.GetParameterNotificationAttrib(param)
            with self.assertRaises(Exception):
                self.cpe.SetParameterNotificationAttrib(param,CPE.PARAM_NOTIFICATION_ACTIVE)
            self.assertEqual(tmp, self.cpe.GetParameterNotificationAttrib(param))
            self.cpe.SetParameterNotificationAttrib(param, CPE.PARAM_NOTIFICATION_PASSIVE)
            self.assertNotEqual(tmp, self.cpe.GetParameterNotificationAttrib(param))
            self.cpe.SetParameterNotificationAttrib(param,CPE.PARAM_NOTIFICATION_OFF)
        for param in ["Device.ManagementServer.ConnectionRequestURL", "Device.X_NDS_COM_Obj.HeadendServices.LastAMSProxyFailure", "Device.X_NDS_COM_Obj.HeadendServices."]:
            tmp = self.cpe.GetParameterNotificationAttrib(param)
            self.cpe.SetParameterNotificationAttrib(param,CPE.PARAM_NOTIFICATION_ACTIVE)
            self.assertNotEqual(tmp, self.cpe.GetParameterNotificationAttrib(param))
            self.cpe.SetParameterNotificationAttrib(param,CPE.PARAM_NOTIFICATION_OFF)
            self.assertEqual(tmp, self.cpe.GetParameterNotificationAttrib(param))


    def testAPIFailure(self):
        self._startToInform()
        self.cpe.close_conn()
        self.assertEqual(active_pan_wrapper.proxy.api_report_he_failure(1),PANORAMA_AGENT_STATUS_FAILURE)
        self.assertEqual(active_pan_wrapper.proxy.api_report_epg_version("bad state"),PANORAMA_AGENT_STATUS_FAILURE)
        self.assertEqual(active_pan_wrapper.proxy.api_init(),PANORAMA_AGENT_STATUS_OK)
        self.assertEqual(active_pan_wrapper.proxy.api_init(),PANORAMA_AGENT_STATUS_OK)
        self.assertEqual(active_pan_wrapper.proxy.api_report_he_failure(30),PANORAMA_AGENT_STATUS_INVALID_PARAMETERS)
        self.assertEqual(active_pan_wrapper.proxy.api_report_epg_version(""),PANORAMA_AGENT_STATUS_INVALID_PARAMETERS)
        self.assertEqual(active_pan_wrapper.proxy.api_term(),PANORAMA_AGENT_STATUS_OK)
        self.assertEqual(active_pan_wrapper.proxy.api_term(),PANORAMA_AGENT_STATUS_OK)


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

    def testMemoryPool(self):
        self._startToInform()
        param=""
        for i in range(0,80000):
            param = param + "A"
        self.cpe.SetParameterNotificationAttrib("Device.", CPE.PARAM_NOTIFICATION_PASSIVE)
#        self.cpe.GetParameterAttributes("Device.")
        self.cpe.GetParameterNames("Device.", False)
        self.cpe.GetParameterValues(["Device."])
        with self.assertRaises(Exception) as ex:
            self.cpe.GetParameterValues([param])
        self.assertEqual(ex.exception[1]['cwmp:Fault']['FaultCode'], '9004')
        self.cpe.SetParameterNotificationAttrib("Device.", CPE.PARAM_NOTIFICATION_OFF)
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)

    def testRecurseParamNames(self):
        self._startToInform()
        self.cpe.close_conn()
        self._startToInform()
        self.params=[]
        self.recurseParameterNames(u"Device.")
        for param in self.params:
            self.cpe.GetParameterValues([param])

    def testEPGVer(self):
        self._startToInform()
        epgver=self.cpe.GetParameterValues(["Device.DeviceInfo.X_NDS_COM_EPGVersion"])[0][1]
        self.assertEqual(epgver, None)
        self.cpe.close_conn()
        ret = active_pan_wrapper.panApiInit()
        self.assertEqual(ret, PANORAMA_AGENT_STATUS_OK)
        active_pan_wrapper.panApiReportEPGVersion("my_epg_version")
        active_pan_wrapper.panApiTerm()
        self._startToInform()
        epgver=self.cpe.GetParameterValues(["Device.DeviceInfo.X_NDS_COM_EPGVersion"])[0][1]
        self.assertEqual(epgver, "my_epg_version")
        self.cpe.close_conn()
        for runLevel in ( SYSINIT_SHUTDOWN, SYSINIT_INITIALIZE, SYSINIT_PREPARE, SYSINIT_ACTIVE, SYSINIT_PVR):
            active_pan_wrapper.setRunLevelRequest(runLevel);
        self.cpe.waitForInform()
        epgver=self.cpe.GetParameterValues(["Device.DeviceInfo.X_NDS_COM_EPGVersion"])[0][1]
        self.assertNotEqual(epgver, "my_epg_version")


    def testPanoramaVer(self):
        tmp = active_pan_wrapper.proxy.get_version_string();
        test_logger.debug('panorama version:' + tmp[0])
        self.assertNotEqual(None, tmp[0])

    def testReboot(self):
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
        count,type,isBootlog=active_pan_wrapper.proxy.get_shutdown_type()
        self.assertEqual(count,1)
        self.assertEqual(type,'CLEAN_RESTART')
        self.assertEqual(isBootlog,0)


    def testBootlog(self):
        self._startToInform()
        rpc_node = doc.createElement('cwmp:X_NDS_COM_Reset')
        cmd_type_node = doc.createElement('CommandType')
        rpc_node.appendChild(cmd_type_node)
        active_pan_wrapper.proxy.set_shutdown_ret(SPM_API_STATUS_OK);
        active_pan_wrapper.proxy.get_shutdown_type()
        active_pan_wrapper.proxy.clear_rpc_last_factory_restore()
        cmd_type_node.appendChild(doc.createTextNode("Bootlog"))
        self.cpe.customRpc(rpc_node)
        self.cpe.close_conn()
        self.cpe.waitForInform()
        actualShutdownType=active_pan_wrapper.proxy.get_shutdown_type()
        self.assertEqual([1,'CLEAN_RESTART',1],actualShutdownType)
        self.cpe.close_conn()
        
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.updateConfigFile(('files','bootlog_file_partition_file',''))
        self._startToInform()
        with self.assertRaises(Exception):
            self.cpe.customRpc(rpc_node)
        self.cpe.close_conn()



    def testReset(self):
        actions = [('FormatDisk','FULL_SYSTEM_RESET','',''),
                   ('FormatDisk','FULL_SYSTEM_RESET','Current',''),
                   ('FormatDisk','FULL_SYSTEM_RESET','Default',''),
                   ('FactoryReset','FACTORY_RESET','Current','Current'),
                   ('FactoryReset','FACTORY_RESET','Default','Default'),
                   ('FactoryResetRetainingRecordings','FACTORY_RESET_RETAINING_CONTENT','Current','Current'),
                   ('FactoryResetRetainingRecordings','FACTORY_RESET_RETAINING_CONTENT','Default','Default')]
        self._startToInform()
        rpc_node = doc.createElement('cwmp:X_NDS_COM_Reset')
        cmd_type_node = doc.createElement('CommandType')
        rpc_node.appendChild(cmd_type_node)
        restore_point_node = doc.createElement('RestorePoint')
        rpc_node.appendChild(restore_point_node)
#        cmd_ignore_node = doc.createElement('CommandIgnore')
#        cmd_ignore_node.appendChild(doc.createTextNode("Hello World"))
#        rpc_node.appendChild(cmd_ignore_node)


        for c in cmd_type_node.childNodes:
            cmd_type_node.removeChild(c)
        cmd_type_node.appendChild(doc.createTextNode("askaaaaaaaaa"))
        with self.assertRaises(Exception):
            self.cpe.customRpc(rpc_node)

        active_pan_wrapper.proxy.set_shutdown_ret(SPM_API_STATUS_ERROR);
        for c in cmd_type_node.childNodes:
            cmd_type_node.removeChild(c)
        cmd_type_node.appendChild(doc.createTextNode("FormatDisk"))
        self.cpe.customRpc(rpc_node)
        self.cpe.close_conn()
        tmp = self._startToInform()
        self.assertEqual(tmp['cwmp:Inform']['Event']['EventStruct']['EventCode'], '6 CONNECTION REQUEST')
        active_pan_wrapper.proxy.set_shutdown_ret(SPM_API_STATUS_OK);

        for cmdType,shutdownType,restorePoint,expectedRestorePoint in actions:
            test_logger.debug('Factory Reset Test: %s, %s,%s,%s'%(cmdType,shutdownType,restorePoint,expectedRestorePoint))
            active_pan_wrapper.proxy.get_shutdown_type()
            active_pan_wrapper.proxy.clear_rpc_last_factory_restore()
            for c in cmd_type_node.childNodes:
                cmd_type_node.removeChild(c)
            cmd_type_node.appendChild(doc.createTextNode(cmdType))
            for c in restore_point_node.childNodes:
                restore_point_node.removeChild(c)
            restore_point_node.appendChild( doc.createTextNode( restorePoint ) )
            self.cpe.customRpc(rpc_node)
            self.cpe.close_conn()
            self.cpe.waitForInform()
            actualShutdownType=active_pan_wrapper.proxy.get_shutdown_type()
            self.assertEqual([1,shutdownType,0],actualShutdownType)
            actualRestorePoint = active_pan_wrapper.proxy.get_last_factory_restore()
            self.assertEqual(expectedRestorePoint,actualRestorePoint)
        self.cpe.close_conn()

    @unittest2.skip('fails in HTTP')
    def testTerminateDuringSession(self):
        self._startToInform()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)

    def testUpdateCnrUserPasswd(self):
        pre='Device.ManagementServer.ConnectionRequest'
        l=len(pre)
        self._configureNCMstubs()
        self._startToInform()
        new_user='alice'
        new_pass='avocado'
        self.cpe.SetParameterValues([(pre+'Username', new_user), (pre+'Password', new_pass)])
        time.sleep(1)
        url=self.cpe.GetParameterValues([pre+'URL'])[0][1]
        if url is None:
            time.sleep(10)
            url=self.cpe.GetParameterValues([pre+'URL'])[0][1]
        self.cpe.close_conn()
        test_logger.debug('expecting OK: URL=%s user=%s password=%s'%(url, new_user, new_pass))
        self._triggerCNR(url, new_user, new_pass)
        self.cpe.waitForInform()
        # checking no false positive (allowing unauthorized)
        with self.assertRaises(HTTPError) as httpExc:
            test_logger.debug('expecting Failure: URL=%s user=%s password=%s'%(url, new_user, new_pass))
            self._triggerCNR(url, new_pass, new_user)
        new_user='bob'
        new_pass='banana'
        self.cpe.SetParameterValues([(pre+'Username', new_user), (pre+'Password', new_pass)])
        self.cpe.close_conn()
        test_logger.debug('expecting OK: URL=%s user=%s password=%s'%(url, new_user, new_pass))
        self._triggerCNR(url, new_user, new_pass)
        self.cpe.waitForInform()
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()

    @unittest2.skip('fails')
    def testLatePortMapping(self):
        '''test the scenario found at MSCQ1072495'''
        pre='Device.ManagementServer.ConnectionRequest'
        #start the test with NCM configured - to enable port mapping correctly
        #first step set CNR user/pass to enable CNR and have a valid CNR URL
        self._configureNCMstubs()
        self._startToInform()
        new_user='alice'
        new_pass='avocado'
        self.cpe.SetParameterValues([(pre+'Username', new_user), (pre+'Password', new_pass)])
        time.sleep(1)
        url=self.cpe.GetParameterValues([pre+'URL'])[0][1]
        self.assertNotEqual(url, '')
        self.cpe.SetParameterNotificationAttrib(pre+'URL', CPE.PARAM_NOTIFICATION_ACTIVE)

        #second step, reboot but configure NCM to hold port-mapping
        resp = self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        active_pan_wrapper.proxy.holdPortMapping()
        self.cpe.close_conn()
        #following command is to recieve the infrom message without sending InformResponse yet
        informEnv=self._startToInform(waitForInformArgs={'timeout':5,'holdResponse':True})
        #validate the Inform envelope
        for p in informEnv['cwmp:Inform']['ParameterList']['ParameterValueStruct']:
            if p['Name'] == 'Device.ManagementServer.ConnectionRequestURL':
                url=p['Value']
        #since CNR URL is empty the Value is empty dict
        self.assertEqual(len(url), 0)
        #now trigger NCM to notify port-mapping has been done - wait before the InformResponse to
        #let the port-mapping take effect before the InformResponse arrives
        active_pan_wrapper.proxy.resumePortMapping()
        time.sleep(1)
        self.cpe.InformResponse()
        #make sure CNR URL is actually available now - graceful
        for i in range(10):
            url=self.cpe.GetParameterValues([pre+'URL'])[0][1]
            if url is not None:
                break
            time.sleep(1)
        self.assertIsNotNone(url)
        #now close the conn and Value-change is expected since CNR URL is active and it was reported
        #empty in last inform
        self.cpe.close_conn()
        informEnv = self.cpe.waitForInform()
        self.assertEqual('4 VALUE CHANGE', informEnv['cwmp:Inform']['Event']['EventStruct']['EventCode'])
        for p in informEnv['cwmp:Inform']['ParameterList']['ParameterValueStruct']:
            if p['Name'] == 'Device.ManagementServer.ConnectionRequestURL':
                url=p['Value']
        self.assertNotEqual(url, '')

    def _triggerCNR(self, addr, username, passwd):
        auth_handler = urllib2.HTTPDigestAuthHandler()
        auth_handler.add_password(realm='Panorama',
                          uri=addr,
                          user=username,
                          passwd=passwd)
        opener = urllib2.build_opener(auth_handler)
        # ...and install it globally so it can be used with urlopen.
        urllib2.install_opener(opener)
        urllib2.urlopen(addr)

    def _configureNCMstubs(self):
        serStruct = SerializeParamList([{'name':'eth0'}])
        active_pan_wrapper.proxy.set_stub_out_param('NCM_IF_GetInterfacesByType',
                                                    'NCM_Interface_t',
                                                    'interfaces',
                                                    serStruct,
                                                    1,
                                                    True)
        serStruct = SerializeParamList([1])
        active_pan_wrapper.proxy.set_stub_out_param('NCM_IF_GetInterfacesByType',
                                                    'uint32_t',
                                                    'numInterfacesReturned',
                                                    serStruct,
                                                    1,
                                                    False)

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

    @unittest2.skipIf(socket.gethostname()=='ant' or socket.gethostname()=='atom', "takes too long")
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


    #@unittest2.skipIf(active_pan_wrapper.isLocalTest())
    def testRetry(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.ignoreInform()
        #for interval in [5,10,20,40,80,160,320,640,1280,2560,2560,5120]:
        for interval in [5,10,20]:
            with self.assertRaises(Exception):
                #intevals modified in order to suit interval edges (e.g. if the random value is too close to interval)
                self.cpe.waitForInform(interval-1)
            self.cpe.ignoreInform(interval+2)

    def testURLOnlyFromPS(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.configureStubs()
        active_pan_wrapper.updateConfigFile(('cwmp_acs','default_url',''))
        test_logger.debug('trying to move  INIT ring level')
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_INITIALIZE)
        self.assertEqual(status, SYSINIT_STATUS_OK)
        test_logger.debug('moved to INIT ring level')
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PREPARE)
        self.assertEqual(status, SYSINIT_STATUS_OK)
        test_logger.debug('moved to PREPARE ring level')
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_ACTIVE)
        self.assertEqual(status, SYSINIT_STATUS_OK)
        test_logger.debug('moved to ACTIVE ring level')
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PVR)
        self.assertEqual(status, SYSINIT_STATUS_OK)
        test_logger.debug('moved to PVR ring level')
        with self.assertRaises(Exception):
            self.cpe.waitForInform(10)
        active_pan_wrapper.proxy.update_url(self.getAcsURL())
        informResponse = self.cpe.waitForInform(90)
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '0 BOOTSTRAP')
        self.assertEqual(informResponse['cwmp:Inform']['RetryCount'],'0')
        url = self.cpe.GetParameterValues(["Device.ManagementServer.URL"])[0][1]
        self.assertEqual(url, self.getAcsURL())
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.setRunLevelRequest(SYSINIT_INITIALIZE)
        active_pan_wrapper.setRunLevelRequest(SYSINIT_PREPARE)
        active_pan_wrapper.setRunLevelRequest(SYSINIT_ACTIVE)
        active_pan_wrapper.setRunLevelRequest(SYSINIT_PVR)
        informResponse = self.cpe.waitForInform()
        self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct']['EventCode'], '1 BOOT')
        url = self.cpe.GetParameterValues(["Device.ManagementServer.URL"])[0][1]
        self.assertEqual(url, self.getAcsURL())



    @unittest2.skipIf(socket.gethostname()=='ant' or socket.gethostname()=='atom', "takes too long")
    def testURLFromPSReplacesOldUrlAfter5Failures(self):
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.updateConfigFile(('cwmp_acs','default_url','http://localhost:1000/not_real'))
        test_logger.debug('trying to move  INIT ring level')
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_INITIALIZE)
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PREPARE)
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_ACTIVE)
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PVR)
        with self.assertRaises(Exception):
            self.cpe.waitForInform(310)
        active_pan_wrapper.proxy.update_url(self.getAcsURL())
        informResponse = self.cpe.waitForInform(10)
        self._verifyInformEvents('0 BOOTSTRAP,1 BOOT'.split(','),informResponse)
        self.assertEqual(informResponse['cwmp:Inform']['RetryCount'],'0')
        url = self.cpe.GetParameterValues(["Device.ManagementServer.URL"])[0][1]
        self.assertEqual(url, self.getAcsURL())

    @unittest2.skipIf(socket.gethostname()=='ant' or socket.gethostname()=='atom', "takes too long")
    def testURLFromPSReplacesOldUrlBefore5Failures(self):
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.updateConfigFile(('cwmp_acs','default_url','http://localhost:1000/not_real'))
        test_logger.debug('trying to move  INIT ring level')
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_INITIALIZE)
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PREPARE)
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_ACTIVE)
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PVR)
        with self.assertRaises(Exception):
            self.cpe.waitForInform(30)
        active_pan_wrapper.proxy.update_url(self.getAcsURL())
        informResponse = self.cpe.waitForInform(10+30+20+30+40+30+80+30+160)
        self._verifyInformEvents('0 BOOTSTRAP,1 BOOT'.split(','),informResponse)
        self.assertEqual(informResponse['cwmp:Inform']['RetryCount'],'0')
        url = self.cpe.GetParameterValues(["Device.ManagementServer.URL"])[0][1]
        self.assertEqual(url, self.getAcsURL())



#    def testNotAbleToConnect(self):
#        active_pan_wrapper.removeLiveFiles()
#        active_pan_wrapper.updateConfigFile(('cwmp_acs','default_url','http://localhost:1000/not_real'))
#        active_pan_wrapper.updateConfigFile(('cwmp','acs_url',''))
#        test_logger.debug('trying to move  INIT ring level')
#        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_INITIALIZE)
#        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PREPARE)
#        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_ACTIVE)
#        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_PVR)
#        informResponse = self.cpe.waitForInform(3000)


    def testHDMI(self):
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


    def testTVGuideBackground(self):
        self._startToInform()
        active_pan_wrapper.proxy.set_tvguide_background("ERROR")
        self.assertTrue(self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.EPGSettings.TVGuideBackground"])[0][1] is None )
        with self.assertRaises(Exception):
            self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.EPGSettings.TVGuideBackground', "ERROR")])
        #               ACS STRING               PREFS STRING
        tvgBgOptions = [["Overlay Video",           "OverlayVideo"],
                       ["Full Screen With MiniTV", "FullScreenWithMiniTv"]]
        for tvgBgOption in tvgBgOptions:
            active_pan_wrapper.proxy.set_tvguide_background(tvgBgOption[1])
            tvgBgState = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.EPGSettings.TVGuideBackground"])
            self.assertEqual(tvgBgState[0][1], tvgBgOption[0])
        for tvgBgOption in tvgBgOptions:
            self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.EPGSettings.TVGuideBackground', tvgBgOption[0])])

    def testSuppress9002(self):
        self._startToInform()
        revert=active_pan_wrapper.updateConfigFile(('cwmp','suppress_9002',False))
        self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        self.cpe.close_conn()
        self._startToInform()
        active_pan_wrapper.proxy.set_tvguide_background("ERROR")
        with self.assertRaises(Exception) as ex:
            self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.EPGSettings.TVGuideBackground"])
        self.assertEqual(ex.exception[1]['cwmp:Fault']['FaultCode'], '9002')
        active_pan_wrapper.updateConfigFile(('cwmp','suppress_9002',True))
        self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        self.cpe.close_conn()
        self._startToInform()
        self.assertTrue(self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.EPGSettings.TVGuideBackground"])[0][1] is None )
        active_pan_wrapper.proxy.set_tvguide_background("FullScreenWithMiniTv")
        active_pan_wrapper.updateConfigFile(revert=revert)
        self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        self.cpe.close_conn()

    @classmethod
    def tearDownClass(cls):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.echo("~~~~DONE_TESTING")

    def testNoExtraParams(self):
        informResponse1 = self._startToInform()
        self.cpe.SetParameterNotificationAttrib("Device.", CPE.PARAM_NOTIFICATION_PASSIVE)
        self.cpe.SetParameterValues([('Device.ManagementServer.URL', self.getAcsURL()+ "/not_real")])
        self.cpe.SetParameterNotificationAttrib("Device.ManagementServer.ConnectionRequestURL", CPE.PARAM_NOTIFICATION_OFF)
        time.sleep(1)
        self.cpe.close_conn()
        informResponse2 = self.cpe.waitForInform(5)
        self.assertEqual(1 + len(informResponse1['cwmp:Inform']['ParameterList']['ParameterValueStruct']),len(informResponse2['cwmp:Inform']['ParameterList']['ParameterValueStruct']))
        self._verifyInformEvents('0 BOOTSTRAP,4 VALUE CHANGE'.split(','),informResponse2)
        status = active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()

    def _verifyInformEvents(self, expected, informEnv):
        tmpExpected = expected[:]
        tmpExpected.sort()
        actual = [x['EventCode'] for x in informEnv['cwmp:Inform']['Event']['EventStruct']]
        actual.sort()
        self.assertEqual(tmpExpected, actual)

    def testInvalidIndexes(self):
        self._startToInform()
        with self.assertRaises(Exception) as ex:
           self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LED.0.State'])
        self.assertEqual(ex.exception[1]['cwmp:Fault']['FaultCode'], '9005')
        with self.assertRaises(Exception) as ex:
           self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.RFTuner.11.Frequency'])
        self.assertEqual(ex.exception[1]['cwmp:Fault']['FaultCode'], '9005')

    def testFriendlyName(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        self.cpe.SetParameterValues([('Device.DeviceInfo.FriendlyName','Friendly')])
        self.cpe.close_conn()
        self._startToInform()
        friendlyName = self.cpe.GetParameterValues(['Device.DeviceInfo.FriendlyName'])
        self.assertEqual(friendlyName[0][1], 'COUCOU')
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)


    def testCogecoAVSettings(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.AVSettings.ComponentResolution','1080i')])
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_TERMINAL_GetPropUint32","uint32_t","l_value","1",1,False)
        compRes = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.AVSettings.ComponentResolution'])
        self.assertEqual(compRes[0][1], "TV Auto")
        self.cpe.close_conn()


    def testCogecoUserSettings(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.UserSettings.CallerIdNotificationFlag','false')])
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_UI_GetPropUint32","uint32_t","l_value","2",1,False)
        compRes = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.CallerIdNotificationFlag'])
        self.assertEqual(compRes[0][1], "true")
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.UserSettings.ExtendLiveRecordingActive','false'),
                                     ('Device.X_NDS_COM_Obj.UserSettings.MaximumLateRecordingStart','10'),
                                     ('Device.X_NDS_COM_Obj.UserSettings.ProtectVODPurchaseWithPIN','false'),
                                     ('Device.X_NDS_COM_Obj.UserSettings.HideAdultTitles','false'),
                                     ('Device.X_NDS_COM_Obj.UserSettings.ChannelLineupFilter','Favorites'),
                                     ('Device.X_NDS_COM_Obj.UserSettings.SkipBackwardMode','By Time'),
                                     ('Device.X_NDS_COM_Obj.UserSettings.SkipBackwardTime','15000'),
                                     ('Device.X_NDS_COM_Obj.UserSettings.SkipBackwardMode','By Marker'),
                                     ('Device.X_NDS_COM_Obj.UserSettings.SkipBackwardTime','7000')])
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_Record_GetPropUint32","uint32_t","l_value","8",1,False)
        compRes = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.MaximumLateRecordingStart'])
        self.assertEqual(compRes[0][1], "8")
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_Record_GetPropUint32","uint32_t","l_value","2",1,False)
        compRes = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.ExtendLiveRecordingActive'])
        self.assertEqual(compRes[0][1], "true")
        bkMode = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.SkipBackwardMode'])
        self.assertEqual(bkMode[0][1], "By Marker")
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_Record_GetPropUint32","uint32_t","l_value","1",1,False)
        fwMode = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.SkipForwardMode'])
        self.assertEqual(fwMode[0][1], "By Time")
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_Record_GetPropUint32","uint32_t","l_value","60000",1,False)
        fwTime = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.SkipForwardTime'])
        self.assertEqual(fwTime[0][1], "60000")
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_Record_GetPropUint32","uint32_t","l_value","30000",1,False)
        bkTime = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.SkipBackwardTime'])
        self.assertEqual(bkTime[0][1], "30000")
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_CA_GetPropUint32","uint32_t","l_value","2",1,False)
        compRes = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.ProtectVODPurchaseWithPIN'])
        self.assertEqual(compRes[0][1], "true")
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_CA_GetPropUint32","uint32_t","l_value","2",1,False)
        compRes = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.HideAdultTitles'])
        self.assertEqual(compRes[0][1], "true")
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_UI_GetPropUint32","uint32_t","l_value","3",1,False)
        compRes = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.UserSettings.ChannelLineupFilter'])
        self.assertEqual(compRes[0][1], "Subscribed")
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)



    def testCogecoPVRSettings(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.PVRSettings.SeriesBookingBookFirstRun','false')])
        active_pan_wrapper.proxy.set_stub_out_param("PREFS_API_Record_GetPropUint32","uint32_t","l_value","1",1,False)
        compRes = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.PVRSettings.SeriesBookingBookFirstRun'])
        self.assertEqual(compRes[0][1], "true")
        self.cpe.close_conn()



    def _getEpoch(self,timeStr):
        import time
        import datetime
        import calendar
        tobj = time.strptime(timeStr, "%Y-%m-%dT%H:%M:%SZ")
        test_logger.debug('convert str=>time: %s => %s '%(timeStr,repr(tobj)))
        return calendar.timegm(tobj)

    @unittest2.skipIf(socket.gethostname()=='ant' or socket.gethostname()=='atom', "takes too long")
    def testPeriodicInformTime(self):
        self._startToInform()
        pt='Device.ManagementServer.PeriodicInformTime'
        pi='Device.ManagementServer.PeriodicInformInterval'
        pe='Device.ManagementServer.PeriodicInformEnable'
        self.assertEqual(self.cpe.GetParameterValues([pt])[0][1], '0001-01-01T00:00:00Z')
        oldVal = self.cpe.GetParameterValues([pt])[0][1]
        for PIT in ['2012-06-30T08:00:00Z', '1994-04-15T12:00:00Z', '2014-02-21T21:03:35Z', '2004-02-21T21:03:38Z']:
            for interval in [ 11, 13, 17, 23 ]:
               self.cpe.SetParameterValues([(pt,PIT),(pi,str(interval)),(pe,'true')])
               self.assertEqual(self.cpe.GetParameterValues([pt])[0][1], PIT)
               self.assertEqual(self.cpe.GetParameterValues([pi])[0][1], str(interval))
               for loop in [1,2]:
                    self.cpe.close_conn()
                    inform = self.cpe.waitForInform(60)
                    PITInUnix = self._getEpoch(PIT)
                    currentTimeInUnix = self._getEpoch(inform['cwmp:Inform']['CurrentTime'])
                    diff = currentTimeInUnix - PITInUnix
                    test_logger.debug('pt_unix=%d, pit_unix=%d ' % (currentTimeInUnix, PITInUnix ))
                    test_logger.debug('pt=%s, pi=%s, inform time=%s, diff=%s, modulo=%s' % (PIT, interval, inform['cwmp:Inform']['CurrentTime'], diff, diff % interval))
                    # The actual result should be 0 to be compatiable with the spec,
                    # but a diff of 1 second can occurd in some cases where the calculation of the next interval and the actual timer are called in diffrents seconds
                    self.assertIn(diff % interval, (0,1))
        # NOTE: The inerval can't be 0 so stay with the last value
        self.cpe.SetParameterValues([(pt,oldVal),(pe,'false')])

    def testLanConnectionL1Type(self):
        self._startToInform()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:MBOGOT,type:1,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        l1Type = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.L1Type'])
        self.assertEqual(l1Type[0][1], "Ethernet")
        self.cpe.close_conn()
        self._startToInform()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:MBOGOT,type:3,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        l1Type = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.L1Type'])
        self.assertEqual(l1Type[0][1], "Wifi 5")
        self.cpe.close_conn()
        self._startToInform()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:MBOGOT,type:4,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        l1Type = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.L1Type'])
        self.assertEqual(l1Type[0][1], "MoCA")
        self.cpe.close_conn()

    def testLanConnectionSpeed(self):
        self._startToInform()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:MBOGOT,type:4,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetTransportPhysicalStatus", "NCM_IF_TransportPhysicalSettings_t", "ifTransportPhysicalSettings", "speed:1,duplex:1", 1, True )
        speed = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.ConnectionSpeed'])
        self.assertEqual(speed[0][1], "0")
        self.cpe.close_conn()
        self._startToInform()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:MBOGOT,type:1,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetTransportPhysicalStatus", "NCM_IF_TransportPhysicalSettings_t", "ifTransportPhysicalSettings", "speed:4,duplex:1", 1, True )
        speed = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.ConnectionSpeed'])
        self.assertEqual(speed[0][1], "1000")
        self.cpe.close_conn()
        self._startToInform()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:MBOGOT,type:1,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetTransportPhysicalStatus", "NCM_IF_TransportPhysicalSettings_t", "ifTransportPhysicalSettings", "speed:2,duplex:1", 1, True )
        speed = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.ConnectionSpeed'])
        self.assertEqual(speed[0][1], "100")
        self.cpe.close_conn()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:MBOGOT,type:3,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetTransportPhysicalStatus", "NCM_IF_TransportPhysicalSettings_t", "ifTransportPhysicalSettings", "speed:4,duplex:NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_HALF", 1, True )
        self._startToInform()
        speed = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.ConnectionSpeed'])
        self.assertEqual(speed[0][1], "0")
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)

    def testLanConnectionDuplex(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:DEFAULT_VAL_STRING,type:1,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetTransportPhysicalStatus", "NCM_IF_TransportPhysicalSettings_t", "ifTransportPhysicalSettings", "speed:1,duplex:NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_HALF", 1, True )
        duplex = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.ConnectionDuplex'])
        self.assertEqual(duplex[0][1], "Half")
        self.cpe.close_conn()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:DEFAULT_VAL_STRING,type:1,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetTransportPhysicalStatus", "NCM_IF_TransportPhysicalSettings_t", "ifTransportPhysicalSettings", "speed:1,duplex:2", 1, True )
        self._startToInform()
        duplex = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.ConnectionDuplex'])
        self.assertEqual(duplex[0][1], "Full")
        self.cpe.close_conn()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:DEFAULT_VAL_STRING,type:3,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetTransportPhysicalStatus", "NCM_IF_TransportPhysicalSettings_t", "ifTransportPhysicalSettings", "speed:4,duplex:1", 1, True )
        self._startToInform()
        duplex = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.ConnectionDuplex'])
        self.assertEqual(duplex[0][1], "0")

        self.cpe.close_conn()
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetDefaultLANInterface", "NCM_Interface_t", "interface", "name:DEFAULT_VAL_STRING,type:4,accessMethod:NCM_IF_ACCESS_METHOD_NGI", 1, True)
        active_pan_wrapper.proxy.set_stub_out_param("NCM_IF_GetTransportPhysicalStatus", "NCM_IF_TransportPhysicalSettings_t", "ifTransportPhysicalSettings", "speed:NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_1000BASE_T,duplex:1", 1, True )
        self._startToInform()
        duplex = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.LAN.1.ConnectionDuplex'])
        self.assertEqual(duplex[0][1], "0")


    def testPanMasterConfigValues(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.updateConfigFile(('generic','cpe_description','Genesis IPClient CPE'))
        active_pan_wrapper.updateConfigFile(('generic','product_class', 'COG_IPC'))
        self._startToInform()
        descr = self.cpe.GetParameterValues(['Device.DeviceInfo.Description'])
        self.assertEqual(descr[0][1], 'Genesis IPClient CPE')
        prodClass = self.cpe.GetParameterValues(['Device.DeviceInfo.ProductClass'])
        self.assertEqual(prodClass[0][1], 'COG_IPC')
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)


    def testUSBDevices(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        active_pan_wrapper.proxy.set_stub_out_param("PDM_DEVICES_GetType", "PDM_DEVICES_DeviceType", "type", "PDM_DEVICES_DeviceTypeUSB_HID", 1, False)
        active_pan_wrapper.proxy.set_stub_out_param("PDM_DEVICES_USBGetInfo", "PDM_DEVICES_USBInfo", "info", "vendorId:{3},productId:{4},usbClass:C,subClass:D,protocol:E,serialNumber:{0},uManufacturer:{1},uProduct:{2}".format(DEFAULT_VAL_STRING,DEFAULT_VAL_STRING,DEFAULT_VAL_STRING,"FA","FB"), 1, True)
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Device.1.ProductClass'])
        self.assertEqual(val1[0][1], DEFAULT_VAL_STRING)
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Device.1.Manufacturer'])
        self.assertEqual(val1[0][1], DEFAULT_VAL_STRING)
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Device.1.SerialNumber'])
        self.assertEqual(val1[0][1], DEFAULT_VAL_STRING)
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Device.1.DeviceClass'])
        self.assertEqual(val1[0][1], "43")
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Device.1.DeviceProtocol'])
        self.assertEqual(val1[0][1], "45")
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Device.1.DeviceSubClass'])
        self.assertEqual(val1[0][1], "44")
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Device.1.ProductID'])
        self.assertEqual(val1[0][1], "0001") #stub is not working porperly, stub give value of 1, instead of value tried to be set at set_stub_out_param
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Device.1.VendorID'])
        self.assertEqual(val1[0][1], "0001") #stub is not working porperly, stub give value of 1, instead of value tried to be set at set_stub_out_param
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Status'])
        self.assertEqual(val1[0][1], "Active")
        # note: There is no device 2, as having usb devices duplicates are removed (unique by ProductID*VendorID)
        with self.assertRaises(Exception):
            self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.Device.2.DeviceProtocol'])        
        # MSCQ1597177, check that Device.X_NDS_COM_Obj.USBHosts.Host.1.DeviceNumberOfEntries is currect (i.e. it is dimention 1 and not 0)
        # reminder: requesting DeviceNumberOfEntries will cause panmw_pdm.c to release its cached data.
        active_pan_wrapper.proxy.set_stub_out_param("PDM_DEVICES_GetList", "uint32_t", "devHandleSize", "0", 1, False)
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.USBHosts.Host.1.DeviceNumberOfEntries'])
        self.assertEqual(val1[0][1], "0")
        # cleanup
        self.cpe.close_conn()
        active_pan_wrapper.configureStubs()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)

    @unittest2.skip('EARLY_DELIVERY_1886')
    def testRFRCU(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        self.assertEqual(active_pan_wrapper.proxy.api_init(),PANORAMA_AGENT_STATUS_OK)
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.RfRcu.LastKeyCode','Device.X_NDS_COM_Obj.RfRcu.LastKeyTimestamp'])
        self.assertEqual(val1[0][1], None)
        active_pan_wrapper.proxy.raise_gfx_input_event(0xE305,4)
        time.sleep(6)
        val2 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.RfRcu.LastKeyCode','Device.X_NDS_COM_Obj.RfRcu.LastKeyTimestamp'])
        self.assertEqual(val2[0][1], "5_Numeric")
        self.assertNotEqual(val2[1][1], val1[1][1])
        self.assertEqual(active_pan_wrapper.proxy.api_term(),PANORAMA_AGENT_STATUS_OK)
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()







    def testWifiParamForVoo(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.configureStubs()
        self._startToInform()
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.HNSettings.WiFiSTAPrimaryChannel'])
        self.assertEqual(val1[0][1], '5')
        val1 = self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.HNSettings.WiFiSTARxSignalLevel'])
        self.assertEqual(val1[0][1], '10')
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)

    def testRNCCnrDefaultNotWorked(self):
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'RNC'})
        with self.assertRaises(Exception):
            self.cpe.waitForInform(10)

    def testRNCCnr(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.updateConfigFile(('generic','use_tms',True))
        self._startToInform()
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'RNC'})
        self.cpe.waitForInform()
        self.cpe.close_conn()
        active_pan_wrapper.updateConfigFile(('generic','use_tms',False))
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)

    def testCMDCNotSupported(self):
        #copy paste because python hates me 
        test_logger.debug('new state support neither supported')
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.proxy.set_stub_return_param("CMDC_API_Init", "SYSTEM_STATUS", str(CMDC_API_STATUS_NOT_SUPPORTED))
        active_pan_wrapper.proxy.set_stub_return_param("CMDC_API_PB_Init", "SYSTEM_STATUS", str(CMDC_API_STATUS_NOT_SUPPORTED))
        self._startToInform()
        self.cpe.close_conn()

        test_logger.debug('classic state 1')
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.proxy.set_stub_return_param("CMDC_API_Init", "SYSTEM_STATUS", str(CMDC_API_STATUS_OK))
        active_pan_wrapper.proxy.set_stub_return_param("CMDC_API_PB_Init", "SYSTEM_STATUS", str(CMDC_API_STATUS_NOT_SUPPORTED))
        self._startToInform()
        self.cpe.close_conn()

        test_logger.debug('classic state 2')
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.proxy.set_stub_return_param("CMDC_API_Init", "SYSTEM_STATUS", str(CMDC_API_STATUS_NOT_SUPPORTED))
        active_pan_wrapper.proxy.set_stub_return_param("CMDC_API_PB_Init", "SYSTEM_STATUS", str(CMDC_API_STATUS_OK))
        self._startToInform()
        self.cpe.close_conn()

        test_logger.debug('odd but acceptable state. both supported')
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.proxy.set_stub_return_param("CMDC_API_Init", "SYSTEM_STATUS", str(CMDC_API_STATUS_OK))
        active_pan_wrapper.proxy.set_stub_return_param("CMDC_API_PB_Init", "SYSTEM_STATUS", str(CMDC_API_STATUS_OK))
        self._startToInform()
        self.cpe.close_conn()

    def testDefaultStandbyParameters(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        val1 = self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.UserSettings.DefaultStandbyMode', 'suspend')])


    def testDownload(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        self._startToInform()
        active_pan_wrapper.proxy.register_downloader(PAN_FT_FILETYPE_DOWN_1_FIRMWARE_UPGRADE_IMAGE,PAN_STAT_OK)
        self.cpe.Download("commandKey2", "1 Firmware Upgrade Image", "URL2")
        uid,uri=active_pan_wrapper.proxy.get_last_transfer_uri()
        self.assertEqual(uri, "URL2")
        self.cpe.close_conn()        
        active_pan_wrapper.proxy.notify_transfer_status(uid,PAN_FT_STATUS_STARTED, PAN_STAT_OK ,"NULL")
        active_pan_wrapper.proxy.notify_transfer_status(uid,PAN_FT_STATUS_COMPLETED, PAN_STAT_OK ,"NULL")
        active_pan_wrapper.proxy.notify_transfer_status(uid,PAN_FT_STATUS_APPLIED, PAN_STAT_OK ,"NULL")
        rpcs = self.cpe.waitForInform(20)
        informResponse = rpcs[0]
        if informResponse['cwmp:Inform']['Event']['EventStruct'][0]['EventCode']=='7 TRANSFER COMPLETE':
            self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][1]['EventCode'], 'M Download')
        else:
            self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][1]['EventCode'], '7 TRANSFER COMPLETE')
            self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][0]['EventCode'], 'M Download')
        self.assertEqual(rpcs[1]['cwmp:TransferComplete']['CommandKey'],'commandKey2')
        self.assertEqual(rpcs[1]['cwmp:TransferComplete']['FaultStruct']['FaultCode'],'0')

    def testUpload(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        self._startToInform()
        active_pan_wrapper.proxy.register_uploader(PAN_FT_FILETYPE_UP_1_VENDOR_CONFIGURATION_FILE,PAN_STAT_OK)
        self.cpe.Upload("commandKey1", "1 Vendor Configuration File", "URL1")
        uid,uri=active_pan_wrapper.proxy.get_last_transfer_uri()
        self.assertEqual(uri, "URL1")
        self.cpe.close_conn()        
        active_pan_wrapper.proxy.notify_transfer_status(uid,PAN_FT_STATUS_STARTED, PAN_STAT_OK ,"NULL")
        active_pan_wrapper.proxy.notify_transfer_status(uid,PAN_FT_STATUS_COMPLETED, PAN_STAT_OK ,"NULL")
        rpcs = self.cpe.waitForInform(20)
        informResponse = rpcs[0]
        if informResponse['cwmp:Inform']['Event']['EventStruct'][0]['EventCode']=='7 TRANSFER COMPLETE':
            self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][1]['EventCode'], 'M Upload')
        else:
            self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][1]['EventCode'], '7 TRANSFER COMPLETE')
            self.assertEqual(informResponse['cwmp:Inform']['Event']['EventStruct'][0]['EventCode'], 'M Upload')
        self.assertEqual(rpcs[1]['cwmp:TransferComplete']['CommandKey'],'commandKey1')
        self.assertEqual(rpcs[1]['cwmp:TransferComplete']['FaultStruct']['FaultCode'],'0')
        



if __name__ == '__main__':
     unittest2.main(verbosity=2)


