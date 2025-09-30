from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import *
from framework.pan_const import *
import urllib2
import unittest2
from time import sleep
from urlparse import urlparse
from Queue import Empty
import time
import copy
from urllib2 import HTTPError

from xml.dom import minidom
doc = minidom.getDOMImplementation().createDocument(None, None, None)

class TMGeneralTests(pan_unittest.PanTestCase):
    
    '''
    classdocs
    '''
    
    def _startToInform(self):
        active_pan_wrapper.updateConfigFile(('files','default_storage_dir','/NDS/config/'))
        active_pan_wrapper.updateConfigFile(('generic','dm_file_name','/NDS/config/dynamic_dm.csv'))
        if active_pan_wrapper.isInit:
            active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        else:
            active_pan_wrapper.init(self.acs.url)
            active_pan_wrapper.setTime()
            sleep(2)
        test_logger.debug('init sent')
        return self.cpe.waitForInform()



    def testSimpleGetObject(self):
        self._startToInform()
        val = self.cpe.GetParameterValues(['Device.DeviceInfo.'])
        val.sort()
        prefix_len=len('Device.DeviceInfo.')
        recieved_param_names=[]
        test_logger.debug('accepted param list:')
        for p_val in val:
            recieved_param_names.append(p_val[0][prefix_len:])
            if p_val[1] is None:
                p_val=(p_val[0], '<EMPTY>')
            test_logger.debug(p_val[0] + ':' + p_val[1])
        expected_param_names=['Description',
                     'DeviceStatus','HardwareVersion','Manufacturer','ManufacturerOUI',
                     'ModelName','ProductClass','SerialNumber',
                     'SoftwareVersion','UpTime','X_NDS_COM_BootLoaderVersion',
                     'X_NDS_COM_EPGDictionaryVersion','X_NDS_COM_EPGServiceAccount','X_NDS_COM_EPGServiceGroupID',
                     'X_NDS_COM_EPGVersion','X_NDS_COM_LastSWDLStatus','X_NDS_COM_LastSWDLTime',
                     'X_NDS_COM_STBMACAddress','X_NDS_COM_SWImageId','X_NDS_COM_Standby','X_NDS_COM_UsageId']
        expected_param_names.sort()
        self.assertEqual(expected_param_names, recieved_param_names)


#    def testNotAbleToConnect(self):
#        active_pan_wrapper.removeLiveFiles()
#        active_pan_wrapper.updateConfigFile(('cwmp_acs','default_url','http://localhost:1000/not_real'))
#        active_pan_wrapper.updateConfigFile(('cwmp','acs_url',''))
#        self._startToInform()
#        informResponse = self.cpe.waitForInform(300)


    def testUpTime(self):
        self._startToInform()
        intervals=[3,5,7]
        for i in intervals:
            start = int(self.cpe.GetParameterValues(['Device.DeviceInfo.UpTime'])[0][1])
            sleep(i)
            end = int(self.cpe.GetParameterValues(['Device.DeviceInfo.UpTime'])[0][1])
            self.assertAlmostEqual(first=i, second=end-start, delta=1)
            
    def testSupportedRpc(self):
        self._startToInform()
        exp_methods = '''GetParameterAttributes GetParameterNames GetParameterValues 
        AddObject DeleteObject 
        GetRPCMethods SetParameterAttributes SetParameterValues Reboot X_NDS_COM_Reset'''.split()
        exp_methods.sort()
        rep_methods = self.cpe.GetRpcMethods()
        rep_methods.sort()
        self.assertEqual(rep_methods, exp_methods)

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

    def _testFailureDuringSession(self):
        informResponse = self._startToInform()
        self.assertNotEqual(len(informResponse['cwmp:Inform']['Event']),0)
        self.cpe.acs.ignore_post()
        informResponse = self.cpe.waitForInform(40)
        self.assertEqual(len(informResponse['cwmp:Inform']['Event']),0)

    def testMemoryPool(self):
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

    def testRecurseParamNames(self):
        self._startToInform()
        self.cpe.close_conn()
        self._startToInform()
        self.params=[]
        self.recurseParameterNames(u"Device.")


    def testAMSSet(self):
        self._startToInform()
        setList=[
        ('Device.X_NDS_COM_Obj.AMSConfig.EventClasses','LIVE,PLAY,DVR,STB,DIAG,IAPP,AIAPP,XADS,PDL,VIEW,PERSIST'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardEventCount','5'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardIfEmpty','1'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardInterval','555'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardMethod','Time Based'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardMethod','Event Based'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardRandomization','555'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardTimeout','555'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardURL','stab'),
        ('Device.X_NDS_COM_Obj.AMSConfig.MinLiveViewingDuration','555'),
        ('Device.X_NDS_COM_Obj.AMSConfig.MinPlaybackDuration','555'),
        ('Device.X_NDS_COM_Obj.AMSConfig.MinSpeedChangeDuration','555'),
        ('Device.X_NDS_COM_Obj.AMSConfig.SampleID','555'),
        ]
        # Vanila Case
        self.cpe.SetParameterValues(setList)
        # Transaction Fail Case
        setList1=copy.deepcopy(setList)
        setList1.append(('Device.','Causing error to cancel tranaction'))
        with self.assertRaises(Exception) as ex:
            self.cpe.SetParameterValues(setList1)
        # Wrong event classes CSV case
        setList1=copy.deepcopy(setList)
        setList1.remove(('Device.X_NDS_COM_Obj.AMSConfig.EventClasses','LIVE,PLAY,DVR,STB,DIAG,IAPP,AIAPP,XADS,PDL,VIEW,PERSIST'))
        setList1.append(('Device.X_NDS_COM_Obj.AMSConfig.EventClasses','AIAPP,UNKNOWNCLASS_CAUSEERROR,XADS'))
        with self.assertRaises(Exception) as ex:
            self.cpe.SetParameterValues(setList1)
        # Vanila Case again - failed transaction cleaned up properly
        self.cpe.SetParameterValues(setList)
        self.cpe.close_conn()
    def testTransactionalDCF(self):
        self._startToInform()
        periodic='Device.ManagementServer.PeriodicInformInterval'
        setList=[
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardIfEmpty','1'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardInterval','555'),
        ('Device.X_NDS_COM_Obj.AMSConfig.ForwardMethod','Time Based'),
        ]
        # Vanila Case
        setList1=copy.deepcopy(setList)
        setList1.append((periodic, '1001'))
        self.cpe.SetParameterValues(setList1)
        val=self.cpe.GetParameterValues([periodic])[0][1]
        self.assertEqual(val,'1001')
        # Failure Case, should unset 1002 back to 1001
        setList1=copy.deepcopy(setList)
        setList1.append((periodic, '1002'))
        setList1.append(('Device.X_NDS_COM_Obj.AMSConfig.EventClasses','AIAPP,UNKNOWNCLASS_CAUSEERROR,XADS'))
        with self.assertRaises(Exception) as ex:
            self.cpe.SetParameterValues(setList1)
        val=self.cpe.GetParameterValues([periodic])[0][1]
        self.assertEqual(val,'1001')
        # Vanila Case again, reset periodic interval
        setList1=copy.deepcopy(setList)
        setList1.append((periodic, '120'))
        self.cpe.SetParameterValues(setList1)
        val=self.cpe.GetParameterValues([periodic])[0][1]
        self.assertEqual(val,'120')
        self.cpe.close_conn()
    def testUpdateCnrUserPasswd(self):
        pre='Device.ManagementServer.ConnectionRequest'
        l=len(pre)
        self._startToInform()
        for (new_user, new_pass) in (('alice', 'avocado'), ('bob','banana'), ('carl','carrot')):
            self.cpe.SetParameterValues([(pre+'Username', new_user), (pre+'Password', new_pass)])
            time.sleep(1)
            url=self.cpe.GetParameterValues([pre+'URL'])[0][1]
            self.cpe.close_conn()
            with self.assertRaises(HTTPError) as httpExc:
                test_logger.debug('expecting Failure: URL=%s user=%s password=%s'%(url, new_user, new_pass))
                self._triggerCNR(url, new_pass, new_user)
            with self.assertRaises(Exception):
                self.cpe.waitForInform(11)
            test_logger.debug('expecting OK: URL=%s user=%s password=%s'%(url, new_user, new_pass))
            self._triggerCNR(url, new_user, new_pass)
            self.cpe.waitForInform()
            # checking no false positive (allowing unauthorized)

    def _testLatePortMapping(self):
        '''test the scenario found at MSCQ1072495'''
        pre='Device.ManagementServer.ConnectionRequest'
        #start the test with stubs configured - to enable port mapping correctly
        #first step set CNR user/pass to enable CNR and have a valid CNR URL
        self._startToInform()
        new_user='alice'
        new_pass='avocado'
        self.cpe.SetParameterValues([(pre+'Username', new_user), (pre+'Password', new_pass)])
        time.sleep(1)
        url=self.cpe.GetParameterValues([pre+'URL'])[0][1]
        self.assertNotEqual(url, '')
        self.cpe.SetParameterNotificationAttrib(pre+'URL', CPE.PARAM_NOTIFICATION_ACTIVE)
        active_pan_wrapper.proxy.holdPortMapping()
        #second step, reboot but configure stubs to hold port-mapping 
        #resp = self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        self.cpe.close_conn()
        active_pan_wrapper.term()
        #following command is to recieve the infrom message without sending InformResponse yet
        informEnv=self._startToInform()
        #validate the Inform envelope
        for p in informEnv['cwmp:Inform']['ParameterList']['ParameterValueStruct']:
            if p['Name'] == 'Device.ManagementServer.ConnectionRequestURL':
                url=p['Value']
        #since CNR URL is empty the Value is empty dict
        #self.assertEqual(len(url), 0)
        #now trigger stubs to notify port-mapping has been done - wait before the InformResponse to
        #let the port-mapping take effect before the InformResponse arrives
        active_pan_wrapper.proxy.resumePortMapping()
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
        informEnv = self.cpe.waitForInform(20)
        self.assertEqual('4 VALUE CHANGE', informEnv['cwmp:Inform']['Event']['EventStruct']['EventCode'])
        for p in informEnv['cwmp:Inform']['ParameterList']['ParameterValueStruct']:
            if p['Name'] == 'Device.ManagementServer.ConnectionRequestURL':
                url=p['Value']
        self.assertNotEqual(url, '')


    def testReboot(self):
        self._startToInform()
        #cleanup shutdown event tracker
        resp = self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        reboot_response = resp.getElementsByTagName("cwmp:RebootResponse")
        self.assertNotEqual(reboot_response, [])
        self.cpe.close_conn()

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

    def testReset(self):
        actions = [('FormatDisk','FULL_SYSTEM_RESET','',''),
                   ('FormatDisk','FULL_SYSTEM_RESET','Current',''),
                   ('FormatDisk','FULL_SYSTEM_RESET','Default',''),
                   ('FactoryReset','FACTORY_RESET','Current','Current'),
                   ('FactoryReset','FACTORY_RESET','Default','Default'),
                   ('FactoryResetRetainingRecordings','FACTORY_RESET_RETAINING_CONTENT','Current','Current'),
                   ('FactoryResetRetainingRecordings','FACTORY_RESET_RETAINING_CONTENT','Default','Default')]
        self._startToInform()
        #cleanup shutdown event tracker
        rpc_node = doc.createElement('cwmp:X_NDS_COM_Reset')
        cmd_type_node = doc.createElement('CommandType')
        rpc_node.appendChild(cmd_type_node)
        cmd_type_node.appendChild(doc.createTextNode("FormatDisk"))
        resp = self.cpe.customRpc(rpc_node)
        reboot_response = resp.getElementsByTagName("cwmp:X_NDS_COM_ResetResponse")
        self.assertNotEqual(reboot_response, [])
        self.cpe.close_conn()



        
    @classmethod
    def tearDownClass(cls):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        sleep(10)

if __name__ == '__main__':
     unittest2.main(verbosity=2)

