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
from kdgTestCase import KDGTestCase

from xml.dom import minidom
doc = minidom.getDOMImplementation().createDocument(None, None, None)

class KDGGeneralTests(KDGTestCase):
    
    '''
    classdocs
    '''

    def testMultipleActiveParams(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.proxy.setDefaultValues({'string':'val_1'})
        self._startToInform()
        self.cpe.SetParameterNotificationAttrib('Device.', CPE.PARAM_NOTIFICATION_OFF)
        self.cpe.SetParameterNotificationAttrib('Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SmartCard.Card.SerialNumber', CPE.PARAM_NOTIFICATION_ACTIVE)
        self.cpe.SetParameterNotificationAttrib('Device.X_KABELDEUTSCHLAND-COM_Data.LastEmmTriggeredCommandTimeStamp', CPE.PARAM_NOTIFICATION_ACTIVE)
        self.cpe.close_conn()
        active_pan_wrapper.proxy.setDefaultValues({'string':'val_2'})
        active_pan_wrapper.notifyValueChanged('PAN_PARAM_D_LAST_EMM_TRIGGERED_CMD_TIMESTAMP','val_2')
        inform = self.cpe.waitForInform()
        
        self.assertTrue('Device.X_KABELDEUTSCHLAND-COM_Data.LastEmmTriggeredCommandTimeStamp' in
                        (pv['Name'] for pv in inform['cwmp:Inform']['ParameterList']['ParameterValueStruct']))
        self.cpe.SetParameterNotificationAttrib('Device.', CPE.PARAM_NOTIFICATION_OFF)

    def testActiveToPassive(self):
        param='Device.X_KABELDEUTSCHLAND-COM_Data.LastEmmTriggeredCommandTimeStamp'
        val=1
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.proxy.setDefaultValues({'time':val})
        self._startToInform()
        self.cpe.SetParameterNotificationAttrib('Device.', CPE.PARAM_NOTIFICATION_OFF)
        self.cpe.SetParameterNotificationAttrib(param, CPE.PARAM_NOTIFICATION_ACTIVE)
        self.cpe.close_conn()
        val=2
        active_pan_wrapper.proxy.setDefaultValues({'time':val})
        active_pan_wrapper.notifyValueChanged('PAN_PARAM_D_LAST_EMM_TRIGGERED_CMD_TIMESTAMP',str(val))
        inform = self.cpe.waitForInform()
        self.cpe.SetParameterNotificationAttrib(param, CPE.PARAM_NOTIFICATION_PASSIVE)
        self.cpe.close_conn()
        val=3
        active_pan_wrapper.proxy.setDefaultValues({'time':val})
        active_pan_wrapper.notifyValueChanged('PAN_PARAM_D_LAST_EMM_TRIGGERED_CMD_TIMESTAMP',str(val))

        with self.assertRaises(Empty) as ex:
            inform = self.cpe.waitForInform(2)
        
        active_pan_wrapper.proxy.cnr('Yalla')
        inform = self.cpe.waitForInform()
        self.assertTrue(param in (pv['Name'] for pv in inform['cwmp:Inform']['ParameterList']['ParameterValueStruct']))
        self.cpe.SetParameterNotificationAttrib('Device.', CPE.PARAM_NOTIFICATION_OFF)
                
    def testSmartCardValChange(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        sc_serial_param='Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SmartCard.Card.SerialNumber'
        sc_serial_val='SC_(SERIAL_1'
        test_logger.debug('settings dict-before')
        active_pan_wrapper.proxy.setDefaultValues({'string':sc_serial_val})
        test_logger.debug('settings dict-after') 
        self._startToInform()
        test_logger.debug('test is starting') 
        self.assertEqual(self.cpe.GetParameterValues([sc_serial_param])[0][1], sc_serial_val)
        self.cpe.SetParameterNotificationAttrib(sc_serial_param, CPE.PARAM_NOTIFICATION_ACTIVE)
        self.cpe.close_conn()
        sc_serial_val='SC_SERIAL_2'
        active_pan_wrapper.proxy.setDefaultValues({'string':sc_serial_val})
        active_pan_wrapper.notifyValueChanged('PAN_PARAM_S_SMARTCARD_SERIAL_NUMBER',sc_serial_val)
        inform = self.cpe.waitForInform()
        self.assertEqual(inform['cwmp:Inform']['Event']['EventStruct']['EventCode'], '4 VALUE CHANGE')
        self.assertEqual(self.cpe.GetParameterValues([sc_serial_param])[0][1], sc_serial_val)
        self.cpe.close_conn()
        active_pan_wrapper.reboot()
        inform = self.cpe.waitForInform()
        self.cpe.close_conn()
        sc_serial_val='SC_SERIAL_3'
        active_pan_wrapper.proxy.setDefaultValues({'string':sc_serial_val})
        active_pan_wrapper.notifyValueChanged('PAN_PARAM_S_SMARTCARD_SERIAL_NUMBER',sc_serial_val)
        inform = self.cpe.waitForInform()
        self.assertEqual(inform['cwmp:Inform']['Event']['EventStruct']['EventCode'], '4 VALUE CHANGE')
        self.assertEqual(self.cpe.GetParameterValues([sc_serial_param])[0][1], sc_serial_val)

    def testSmartCardImmValChange(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        sc_serial_param='Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SmartCard.Card.SerialNumber'
        sc_serial_val='SC_SERIAL_1'
        test_logger.debug('settings dict-before')
        active_pan_wrapper.proxy.setDefaultValues({'string':sc_serial_val})
        test_logger.debug('settings dict-after') 
        self._startToInform()
        test_logger.debug('test is starting') 
        self.assertEqual(self.cpe.GetParameterValues([sc_serial_param])[0][1], sc_serial_val)
        self.cpe.SetParameterNotificationAttrib(sc_serial_param, CPE.PARAM_NOTIFICATION_OFF)
        self.cpe.close_conn()
        active_pan_wrapper.proxy.setErrParams('PAN_PARAM_S_SMARTCARD_SERIAL_NUMBER')
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        inform = self.cpe.waitForInform()
        self.cpe.SetParameterNotificationAttrib(sc_serial_param, CPE.PARAM_NOTIFICATION_ACTIVE)
        self.cpe.close_conn()
        sc_serial_val=''
        active_pan_wrapper.proxy.setDefaultValues({'string':sc_serial_val})
        active_pan_wrapper.proxy.setErrParams()
        active_pan_wrapper.notifyValueChanged('PAN_PARAM_S_SMARTCARD_SERIAL_NUMBER',sc_serial_val)
        inform = self.cpe.waitForInform()
        self.assertEqual(inform['cwmp:Inform']['Event']['EventStruct']['EventCode'], '4 VALUE CHANGE')

    def _verifyAttribSet(self, param, notification):
        self.cpe.SetParameterNotificationAttrib(param, notification)
        self.assertEqual(self.cpe.GetParameterNotificationAttrib(param),notification)
        self.cpe.close_conn()
        active_pan_wrapper.sendDict({'CONN_REQUEST':'walla'})
        self.cpe.waitForInform()
        self.assertEqual(self.cpe.GetParameterNotificationAttrib(param),notification)
        
    def testSetAttrib(self):
        sc_serial_param='Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SmartCard.Card.SerialNumber'
        self._startToInform()
        self._verifyAttribSet(sc_serial_param, CPE.PARAM_NOTIFICATION_OFF)
        self._verifyAttribSet(sc_serial_param, CPE.PARAM_NOTIFICATION_ACTIVE)
        self._verifyAttribSet(sc_serial_param, CPE.PARAM_NOTIFICATION_PASSIVE)
        self._verifyAttribSet(sc_serial_param, CPE.PARAM_NOTIFICATION_OFF)

    def testSupportedRpc(self):
        self._startToInform()
        exp_methods = '''GetParameterAttributes GetParameterNames GetParameterValues 
        GetRPCMethods SetParameterAttributes SetParameterValues Reboot X_KABELDEUTSCHLAND-COM_Command Upload Download'''.split()
        exp_methods.sort()
        rep_methods = self.cpe.GetRpcMethods()
        rep_methods.sort()
        self.assertEqual(rep_methods, exp_methods)

    def testCOMCommand(self):
        self._startToInform()
        self.cpe.KDGCommand()
        self.cpe.close_conn()
        self.cpe.waitForInform()
        
    def testUpdateCnrUserPasswd(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.updateConfigFile([('cwmp_conn_req','username','alice'),('cwmp_conn_req','password','andorra')])
        pre='Device.ManagementServer.ConnectionRequest'
        l=len(pre)
        self._startToInform()
        new_user='alice'
        new_pass='avocado'
        self.cpe.SetParameterValues([(pre+'Username', new_user), (pre+'Password', new_pass)])
        url = values=self.cpe.GetParameterValues([pre+'URL'])[0][1]
        self.cpe.close_conn()
        self._triggerCNR(url, new_user, new_pass)
        self.cpe.waitForInform()
        new_user='bob'
        new_pass='banana'
        self.cpe.SetParameterValues([(pre+'Username', new_user), (pre+'Password', new_pass)])
        self.cpe.close_conn()
        self._triggerCNR(url, new_user, new_pass)
        self.cpe.waitForInform()
                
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

    def testGetParamValFault(self):
        #arbitrarily using PAN_PARAM_S_SMARTCARD_CA_NUID since recently added to the data model
        self._startToInform()
        param='Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SmartCard.CA.NUID'
        # first trial - verify param is read OK
        self.cpe.GetParameterValues([param])

        # now on this param reports error
        active_pan_wrapper.proxy.setErrParams('PAN_PARAM_S_SMARTCARD_CA_NUID')
        fault=None
        try:
            self.cpe.GetParameterValues([param])
        except Exception as e:
            fault=e[1]
        self.assertNotEqual(fault, None)
        #validate the name of the param is in the fault - if not found exception will be raised
        fault['cwmp:Fault']['FaultString'].index(param)

        # do it again with the containing object
        fault=None
        try:
            self.cpe.GetParameterValues(['Device.X_KABELDEUTSCHLAND-COM_Data.Settings.'])
        except Exception as e:
            fault=e[1]
        self.assertNotEqual(fault, None)
        #validate the name of the param is in the fault - if not found exception will be raised
        fault['cwmp:Fault']['FaultString'].index(param)
        
    def testPeriodicInformTime(self):
        self._startToInform()
        p='Device.ManagementServer.PeriodicInformTime'
        oldVal = self.cpe.GetParameterValues([p])[0][1]
        testVal='2004-02-21T21:03:35Z'
        self.cpe.SetParameterValues([(p,testVal)])
        self.assertEqual(self.cpe.GetParameterValues([p])[0][1], testVal)
        self.cpe.SetParameterValues([(p,oldVal)])
        
    def testTemperatureMaximumValueTimeSec(self):
        p='Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Temperature.MaximumValueTimeSec'
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.removeLiveFiles()
        self._startToInform()
        active_pan_wrapper.proxy.setDefaultValues({'int':66})
        sleep(5)
        #allow difference with a delta that equals the interval between two samples
        #since the timing isn't accurate
        self.assertAlmostEqual(4, int(self.cpe.GetParameterValues([p])[0][1]), delta=2)
        active_pan_wrapper.proxy.setDefaultValues({'int':45})
        sleep(4)
        self.assertAlmostEqual(4, int(self.cpe.GetParameterValues([p])[0][1]), delta=2)
        active_pan_wrapper.proxy.setDefaultValues({'int':-1})
        sleep(4)
        self.assertAlmostEqual(4, int(self.cpe.GetParameterValues([p])[0][1]), delta=2)
        active_pan_wrapper.proxy.setDefaultValues({'int':17})

    def testLanAvailableDuringWait(self):
        #make PAN_PARAM_B_ACTIVE_LAN_AVAILABLE return false so pan will retry connecting
        active_pan_wrapper.proxy.setDefaultValues({'bool':0}) 
        from framework.pan_const import getDefaultCfg
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.updateConfigFile(("cwmp_acs", "discovery_retries", 5))
        active_pan_wrapper.updateConfigFile(("cwmp_acs", "discovery_interval", 60))
        active_pan_wrapper.init(self.acs.url)
        self.cpe.ignoreInform()
        #panorama will schedule to retry after 60 seconds
        with self.assertRaises(Empty) as ex:
            self.cpe.waitForInform(50)
        active_pan_wrapper.proxy.setDefaultValues({'bool':1})
        self.cpe.ignoreInform(11)
        with self.assertRaises(Empty) as ex:
            self.cpe.waitForInform(40)
        #60 seconds wait will be shortened because of parameter notification
        active_pan_wrapper.notifyValueChanged('PAN_PARAM_B_ACTIVE_LAN_AVAILABLE','true')
        self.cpe.waitForInform(3)
        

    def testActiveAcsURLAttr(self):
        self._startToInform()
        attrD=active_pan_wrapper.proxy.get_attributes()
        active_pan_wrapper.proxy.setAttrNotification(attrD['PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL'], 1)
        #wait for PAN to notify
        sleep(0.5)
        self.assertEqual(active_pan_wrapper.proxy.getReportedAttr(attrD['PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL']),self.acs.url)
        self.cpe.close_conn()
        active_pan_wrapper.reboot()
        inform = self.cpe.waitForInform()
        active_pan_wrapper.proxy.setAttrNotification(attrD['PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL'], 1)
        #wait for PAN to notify
        sleep(0.5)
        self.assertEqual(active_pan_wrapper.proxy.getReportedAttr(attrD['PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL']),self.acs.url)

    def testAsyncResp(self):
        p='Device.X_KABELDEUTSCHLAND-COM_Data.CurrentState.Channel'
        self._startToInform()
        active_pan_wrapper.proxy.setAsyncResp(2)
        self.cpe.GetParameterValues([p])
        active_pan_wrapper.proxy.setAsyncResp(-1)

    def testSamplerStringParamsIn(self):
        prefix='Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.'
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.removeLiveFiles()    
        self._startToInform()
        self.cpe.SetParameterValues([(prefix+'LoggingInterval',str(2)),
                                     (prefix+'LoggingIntervalFallbackDuration','3600')])
        self.cpe.close_conn()
        self._waitSamplersToFill(inverval=1,fromVal=0,toVal=4)
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        test_logger.debug('sent connection request')
        self.cpe.waitForInform()
        test_logger.debug('connection recieved')
        self.cpe.close_conn()
        active_pan_wrapper.term()

        

    def testQOE(self):
        prefix='Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.'
        #reset
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.removeLiveFiles()    
        self._startToInform()
        #set logging interval to other then default.
        self.cpe.SetParameterValues([(prefix+'LoggingInterval','2')])
        sleep(10)
        #expect fallback and end time to remain 0
        fallback = self.cpe.GetParameterValues([(prefix+'LoggingIntervalFallbackDuration')])
        self.assertEqual(fallback[0][1], '0')
        endtime = self.cpe.GetParameterValues([(prefix+'LoggingIntervalEndDate')])
        self.assertEqual(endtime[0][1], '0001-01-01T00:00:00Z')
        #expect to have at least 5 samplings by now
        timestamp = self.cpe.GetParameterValues([('Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.Log.5.Tuner.1.TimeStamp')])
        #set active notification for Logging Interval parameter
        self.cpe.SetParameterNotificationAttrib(prefix+'LoggingInterval',CPE.PARAM_NOTIFICATION_ACTIVE)
        #set fallback to be 5 seconds
        self.cpe.SetParameterValues([(prefix+'LoggingIntervalFallbackDuration',str(5))])
        endtime = self.cpe.GetParameterValues([(prefix+'LoggingIntervalEndDate')])
        sleep(2)
        #change fallback duration again
        self.cpe.SetParameterValues([(prefix+'LoggingIntervalFallbackDuration',str(5))])
        newendtime = self.cpe.GetParameterValues([(prefix+'LoggingIntervalEndDate')])
        self.assertNotEqual(endtime[0][1], newendtime[0][1])
        self.cpe.close_conn()
        with self.assertRaises(Exception) as F:
            self.cpe.waitForInform(3) #still not getting active notification as fllback was changed
        self.cpe.waitForInform(3) #now getting active notification
        #check if reboot happens during qoe and ends, qoe restores when comes up.
        self.cpe.SetParameterValues([(prefix+'LoggingInterval',str(3)),
                                     (prefix+'LoggingIntervalFallbackDuration','5')])
        newendtime = self.cpe.GetParameterValues([(prefix+'LoggingIntervalEndDate')])
        self.cpe.close_conn()
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        sleep(10)
        self._startToInform()
        #make sure all parameters restored
        interval = self.cpe.GetParameterValues([(prefix+'LoggingInterval')])
        self.assertEqual(interval[0][1], '3600')
        fallback = self.cpe.GetParameterValues([(prefix+'LoggingIntervalFallbackDuration')])
        self.assertEqual(fallback[0][1], '0')
        endtime = self.cpe.GetParameterValues([(prefix+'LoggingIntervalEndDate')])
        self.assertEqual(newendtime[0][1], endtime[0][1])
        
        

        
    def testSingalMonitorLoggingParams1(self):
        prefix='Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.'
        rev=None
        rev = self._resetSamplingTest(defInterval=1000,defVal=99, reverseOld=rev)
        #Base case, validate logging interval and fallback duration out of range
        with self.assertRaises(Exception) as F:
           self._setLoggingIntervalSignal(0, None)
        with self.assertRaises(Exception) as F:
            self._setLoggingIntervalSignal(None, 864012)
        with self.assertRaises(Exception) as F:
            self._setLoggingIntervalSignal(0, 864012)    
        # Base case, set fallback, interval - and it will use that interval
        self._setLoggingIntervalSignal(None, 1000)
        self._setLoggingIntervalSignal(1,None)
        self.cpe.close_conn()
        self._waitSamplersToFill(inverval=1,fromVal=1,toVal=4)
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.waitForInform()
        self._verifyLoggingIntervalSignal(fallBack=1000,interval=1) #check getting Interval/Fallback
        self._setLoggingIntervalSignal(2,2)
        self._verifyLoggingIntervalSignal(fallBack=2,interval=2) #check getting Interval/Fallback
        self.cpe.close_conn()
        # Set interval & fallback together case
        rev = self._resetSamplingTest(defInterval=1000,defVal=99,reverseOld=rev)
        self.cpe.SetParameterValues([(prefix+'LoggingInterval','1'),
                                     (prefix+'LoggingIntervalFallbackDuration','1000')])
        self.cpe.close_conn()
        self._waitSamplersToFill(inverval=1,fromVal=1,toVal=4)
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.waitForInform()
        self._setLoggingIntervalSignal(1,0)
        self.cpe.close_conn()
        # Check fallbackDuration works
        rev = self._resetSamplingTest(defInterval=1000,defVal=99,reverseOld=rev)
        self._setLoggingIntervalSignal(None,3)
        self._setLoggingIntervalSignal(1,None)
        tmp=self.cpe.GetParameterValues([prefix+'LoggingIntervalEndDate'])[0][1]
        self._setLoggingIntervalSignal(None,300) #fallback should stay 3 seconds from now
        tmp2=self.cpe.GetParameterValues([prefix+'LoggingIntervalEndDate'])[0][1]
        self.assertNotEqual(tmp,tmp2) # changing fallback after interval should not change endDate
        self.cpe.close_conn()
        self._waitSamplersToFill(inverval=1,fromVal=1,toVal=5)
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.waitForInform(1)
        with self.assertRaises(Exception) as F:
            self._validateSamplersToFilled(param=prefix+'Log.',
                intParam='Frequency',stringParam='Modulation',
                fromIndex=temp+1, fromVal=4, toVal=5, tolorate= 3)
        self._verifyLoggingIntervalSignal(fallBack=300,interval=1) #check getting Interval/Fallback
        self._setLoggingIntervalSignal(1,0)
        self.cpe.close_conn()
        # Check LoggingInterval active
        rev = self._resetSamplingTest(defInterval=1000,defVal=99,reverseOld=rev)
        self._setLoggingIntervalSignal(fallBack=3,interval=1341)
        self.cpe.SetParameterNotificationAttrib(prefix+'LoggingInterval',CPE.PARAM_NOTIFICATION_ACTIVE)
        self.cpe.close_conn()
        self.cpe.waitForInform(4) # 3 secs for fallback
        self.cpe.close_conn()
        ## check active not triggered again
        with self.assertRaises(Exception) as F:
            self.cpe.waitForInform(4) # make sure will not trigger active again!
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.waitForInform()
        self.cpe.SetParameterNotificationAttrib(prefix+'LoggingInterval',CPE.PARAM_NOTIFICATION_OFF)
        self._setLoggingIntervalSignal(1321,None)
        self.cpe.close_conn()
        with self.assertRaises(Exception) as F:
            self.cpe.waitForInform(4) # make sure will not trigger active again!
        ## reset notification to OFF
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.waitForInform()
        self.cpe.close_conn()


    def testSingalMonitorLoggingParams2(self):
        active_pan_wrapper.term()
        
        prefix='Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.'
        rev = self._resetSamplingTest(defInterval=1000,defVal=99)
        active_pan_wrapper.updateConfigFile(revert=rev)
        self._setLoggingIntervalSignal(fallBack=30,interval=9)
        tmp=self.cpe.GetParameterValues([prefix+'LoggingIntervalEndDate'])[0][1]
        sleep(4)
        self._setLoggingIntervalSignal(fallBack=25,interval=3)
        tmpM1=self.cpe.GetParameterValues([prefix+'LoggingIntervalEndDate'])[0][1]
        self._setLoggingIntervalSignal(fallBack=26,interval=4)
        tmpP0=self.cpe.GetParameterValues([prefix+'LoggingIntervalEndDate'])[0][1]
        self._setLoggingIntervalSignal(fallBack=27,interval=5)
        tmpP1=self.cpe.GetParameterValues([prefix+'LoggingIntervalEndDate'])[0][1]
        self._setLoggingIntervalSignal(fallBack=0,interval=1)
        self.cpe.close_conn()
        active_pan_wrapper.term()
        active_pan_wrapper.updateConfigFile(revert=rev)
        
    def testSingalMonitorLoggingParams3(self):
        prefix='Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.'        
        rev = self._resetSamplingTest(defInterval=1000,defVal=99, capacity=3)
        self._setLoggingIntervalSignal(fallBack=1000,interval=1) # +1 sample
        tmp0=self.cpe.GetParameterValues([prefix+'RFLoggingWindowFullCounter'])[0][1]
        self._waitSamplersToFill(inverval=1,fromVal=1,toVal=3) # +3 samples
        tmp1=self.cpe.GetParameterValues([prefix+'RFLoggingWindowFullCounter'])[0][1]
        self.cpe.SetParameterNotificationAttrib(prefix+'LoggingInterval',CPE.PARAM_NOTIFICATION_ACTIVE)
        self.cpe.SetParameterNotificationAttrib(prefix+'RFLoggingWindowFullCounter',CPE.PARAM_NOTIFICATION_ACTIVE)
        self.cpe.close_conn()
        self._waitSamplersToFill(inverval=1,fromVal=1,toVal=3) # +3 samples
        self.cpe.waitForInform(1)
        self.cpe.SetParameterNotificationAttrib(prefix+'RFLoggingWindowFullCounter',CPE.PARAM_NOTIFICATION_OFF)
        tmp2=self.cpe.GetParameterValues([prefix+'RFLoggingWindowFullCounter'])[0][1]
        self.cpe.close_conn()
        self._waitSamplersToFill(inverval=1,fromVal=1,toVal=3) # +3 samples
        with self.assertRaises(Exception) as F:
            self.cpe.waitForInform(1)
        self.assertEqual(int(tmp0)+1,int(tmp1))
        self.assertEqual(int(tmp1)+1,int(tmp2))    
        active_pan_wrapper.term()
        active_pan_wrapper.updateConfigFile(revert=rev)
        
    def _setLoggingIntervalSignal(self,interval=None,fallBack=None):
        if interval is not None and fallBack is not None:
            self.cpe.SetParameterValues([('Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.LoggingInterval',str(interval)),
                                          ('Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.LoggingIntervalFallbackDuration',str(fallBack))])
            return
        if interval is not None:
            self.cpe.SetParameterValues([('Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.LoggingInterval',str(interval))])
        if fallBack is not None:
            self.cpe.SetParameterValues([('Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.LoggingIntervalFallbackDuration',str(fallBack))])
    def _verifyLoggingIntervalSignal(self,interval=None,fallBack=None):
        if interval is not None:
            tmp=self.cpe.GetParameterValues(['Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.LoggingInterval'])[0][1]
            self.assertEqual(int(tmp),interval)
        if fallBack is not None:
            tmp=self.cpe.GetParameterValues(['Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.LoggingIntervalFallbackDuration'])[0][1]
            self.assertEqual(int(tmp),fallBack)
    
    def _resetSamplingTest(self, defInterval=None, defVal = 0, capacity=None, reverseOld=None):
        updateList=[]
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        if defInterval is not None:
            updateList.append(('sampler','interval',defInterval))
        if capacity is not None:
            updateList.append(('sampler','capacity',capacity))
        if list(updateList)>0:
            reverse=active_pan_wrapper.updateConfigFile(updateList,reverseOld)        
        active_pan_wrapper.updateConfigFile([('qoe_sampler','logging_interval',defInterval),('cwmp_periodic_inform','interval',6000)])
        active_pan_wrapper.proxy.setDefaultValues({'int':defVal,'string':'VAL_'+str(defVal)})
        self._startToInform()
        return reverse

    
    def _waitSamplersToFill(self, inverval, fromVal=1, toVal=4, defValueAtEnd=-1):
        for v in range(fromVal,toVal+1):
            active_pan_wrapper.proxy.setDefaultValues({'int':v,'string':'VAL_%d'%v})
            sleep(inverval)
        if defValueAtEnd>0:
            active_pan_wrapper.proxy.setDefaultValues({'int':defValueAtEnd,'string':'VAL_%d'%defValueAtEnd})
    def _validateSamplersToFilled(self, param, intParam, stringParam, fromIndex=1, fromVal=1, toVal=4, tolorate= -1):
        intTypedSampledParam = intParam
        stringTypedSampledParam = stringParam
        # Note: stringTypedSampledParam must be after intTypedSampledParam
        i=1 #the first log index should be 1
        toIndex=fromIndex+toVal-fromVal
        nowVal=fromVal
        for vStruct in self.cpe.GetParameterValues([param]):            
            if i>=fromIndex and i<=toIndex:
                if vStruct[0].endswith(intTypedSampledParam):
                    freq = vStruct[1]
                    freqInt = int(freq)
                    if freqInt==nowVal:
                        continue
                    elif freqInt==tolorate and nowVal==fromVal: #tolorate first sample
                        tolorate = -1 # tolorate only once
                        fromIndex=fromIndex+1
                        toIndex=toIndex+1
                    else:
                        raise Exception('index should be {0} got {1}'.format(nowVal,freqInt))
                elif vStruct[0].endswith(stringTypedSampledParam):
                    self.assertEqual(freq, vStruct[1][-len(freq):]) #if fails here, there is problem with strings
                    nowVal=nowVal+1
                    i=i+1
            elif vStruct[0].endswith(stringTypedSampledParam):
                i=i+1 # uses
        return toIndex

    def testUnsupportedActiveParam(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.removeLiveFiles()    
        self._startToInform()
        self.cpe.resetParamAttributes()
        active_pan_wrapper.proxy.setValChangeSupport(0)
        with self.assertRaises(CWMP_Fault) as fault:
            self.cpe.SetParameterNotificationAttrib('Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SmartCard.CA.NUID', CPE.PARAM_NOTIFICATION_ACTIVE)
        self.assertEqual(fault.exception.code(), 9009)
        active_pan_wrapper.proxy.setValChangeSupport(1)

    def testErrorLanIP(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.proxy.setErrParams('PAN_PARAM_S_ACTIVE_LAN_IP')        
        self._startToInform()
        url = self.cpe.GetParameterValues(['Device.ManagementServer.ConnectionRequestURL'])[0][1]
        parsed_url=urlparse(url)
        self.assertEqual('127.0.0.1',parsed_url.hostname)
        active_pan_wrapper.proxy.setErrParams()
        url = self.cpe.GetParameterValues(['Device.ManagementServer.ConnectionRequestURL'])[0][1]
        parsed_url=urlparse(url)
        self.assertNotEqual('127.0.0.1',parsed_url.hostname)



    def testReboot(self):
        self._startToInform()
        #cleanup shutdown event tracker
        resp = self.cpe.customRpc(doc.createElement('cwmp:Reboot'))
        reboot_response = resp.getElementsByTagName("cwmp:RebootResponse")
        self.assertNotEqual(reboot_response, [])
        self.cpe.close_conn()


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
        
    def testSettingEmptyAcsURL(self):
        self._startToInform()
        attrD=active_pan_wrapper.proxy.get_attributes()
        active_pan_wrapper.proxy.setAttrNotification(attrD['PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL'], 1)
        pre='Device.ManagementServer.ConnectionRequest'
        l=len(pre)
        new_user, new_pass = ('alice', 'avocado')
        self.cpe.SetParameterValues([(pre+'Username', new_user), (pre+'Password', new_pass)])
        sleep(1)
        cnr_url=self.cpe.GetParameterValues([pre+'URL'])[0][1]
        self.cpe.close_conn()
        # checking that CNR works
        self._triggerCNR(cnr_url, new_user, new_pass)
        informEnv = self.cpe.waitForInform()
        active_pan_wrapper.proxy.setAttrValue(attrD['PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL'], '')
        sleep(1)
        self.assertIsNone(self.cpe.GetParameterValues(['Device.ManagementServer.URL'])[0][1])
        self.cpe.close_conn()
        # making sure CNR does not work, CNR event is not expected
        self._triggerCNR(cnr_url, new_user, new_pass)
        self.assertEqual('', active_pan_wrapper.proxy.getReportedAttr(attrD['PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL']))
        active_pan_wrapper.proxy.setAttrValue(attrD['PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL'], self.cpe.acs.url)
        informEnv = self.cpe.waitForInform()
        self.assertEqual(informEnv['cwmp:Inform']['Event']['EventStruct']['EventCode'], '0 BOOTSTRAP')
        
if __name__ == '__main__':
     unittest2.main(verbosity=2)

