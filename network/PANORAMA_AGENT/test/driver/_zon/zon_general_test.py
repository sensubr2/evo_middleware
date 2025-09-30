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

class ZONGeneralTests(pan_unittest.PanTestCase):
    
    '''
    classdocs
    '''
    
    def _startToInform(self):
        active_pan_wrapper.updateConfigFile(('files','default_storage_dir','/NDS/config/'))
        if active_pan_wrapper.isInit:
            active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        else:
            active_pan_wrapper.init(self.acs.url)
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
                     'SoftwareVersion','UpTime']
        expected_param_names.sort()

        self.assertEqual(expected_param_names, recieved_param_names)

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
        GetRPCMethods SetParameterAttributes SetParameterValues Reboot'''.split()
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
        
    @classmethod
    def tearDownClass(cls):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        sleep(10)

if __name__ == '__main__':
     unittest2.main(verbosity=2)

