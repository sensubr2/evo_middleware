from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import CPE
import urllib2
import unittest2
from time import sleep
from kdgTestCase import KDGTestCase

class KDGDataModelTests(KDGTestCase):
    
    '''
    classdocs
    '''
    
    def testGetEPGObj(self):
        '''Test to verify the data model after a bug found'''
        self._startToInform()
        obj='Device.X_KABELDEUTSCHLAND-COM_Data.Services.EPG.'
        param_l=self.cpe.GetParameterNames(obj, False)
        names = [param[0][len(obj):] for param in param_l]
        names.sort()
        '''expected list - the empty string is there since 'obj' is also returned and the stripping makes it look like empty '''
        expected=[u'', u'Data.', u'Data.NumberOfDays', u'Data.NumberOfServices', u'Data.TestDate', u'Status', u'TestDate', u'Data.Availability', u'Data.Version']
        expected.sort()
        self.assertEqual(names, expected)

    def testVerifyPCR79762(self):
        '''Verify P/CR 79762: Missing parameters in PAN DM'''
        self._startToInform()
        params=['Device.X_KABELDEUTSCHLAND-COM_Data.LastEmmTriggeredCommand',
                'Device.X_KABELDEUTSCHLAND-COM_Data.LastEmmTriggeredCommandTimeStamp',
                'Device.X_KABELDEUTSCHLAND-COM_Data.Settings.NetworkInformation.ServiceGroupID',
                'Device.X_KABELDEUTSCHLAND-COM_Data.IPSpeedtest',
                'Device.X_KABELDEUTSCHLAND-COM_Data.IP_Connectivity_Available',
                'Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SmartCard.CA.SerialNumber',
                'Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SmartCard.CA.NUID',
                'Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SystemInformation.LastSWUpdate']
        resp=self.cpe.GetParameterValues(params)

    def testVerifyPCR92588(self):
        self._startToInform()
        self.cpe.GetParameterValues(['Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.NumberOfTuner'])

    def testVerifyPCR95886(self):
        self._startToInform()
        self.cpe.GetParameterValues(['Device.X_KABELDEUTSCHLAND-COM_Data.CurrentState.HDD.1.ErrorsCountAlarm'])

    def testVerifyPCR91909(self):
        self._startToInform()
        pre='Device.X_KABELDEUTSCHLAND-COM_Data.Settings.NetworkInformation.VODFrequency.1.'
        params='BER Frequency Modulation SignalLevel'.split()
        params.sort()
        reported=[x[0][len(pre):] for x in self.cpe.GetParameterNames(pre, False)]
        reported.remove('')
        reported.sort()
        self.assertEqual(params, reported)

    def testWLANparams(self):
        prefix = 'Device.X_KABELDEUTSCHLAND-COM_Data.WLAN.'
        #reset
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.removeLiveFiles()    
        self._startToInform()
        paramsList = 'MonitorTestDate Monitor.%u.SSID Monitor.%u.BSSID Monitor.%u.SignalStrength Monitor.%u.WPSSupport Monitor.%u.EncryptionType Monitor.%u.ChannelNumber'.split()
        params=[ prefix+x for x in paramsList ]
        #for param in params:
        #    print param
        self.cpe.GetParameterValues(['Device.X_KABELDEUTSCHLAND-COM_Data.WLAN.MonitorTestDate'])    

    def testVerifyPCR99980(self):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        active_pan_wrapper.updateConfigFile(('qoe_sampler','logging_interval',2))
        active_pan_wrapper.proxy.setDefaultValues({'num_instances':2})
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.LoggingInterval',str(2))])
        sleep(2)
        self.cpe.GetParameterValues(['Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.Log.2.Tuner.1.'])
        with self.assertRaises(Exception) as ex:
            self.cpe.GetParameterValues(['Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.Log.2.Tuner.100.'])
        self.assertEqual(ex.exception[1]['cwmp:Fault']['FaultCode'], '9005')
        with self.assertRaises(Exception) as ex:
            self.cpe.GetParameterValues(['Device.X_KABELDEUTSCHLAND-COM_Data.Monitor.Signal.Log.100.Tuner.1.'])
        self.assertEqual(ex.exception[1]['cwmp:Fault']['FaultCode'], '9005')
        active_pan_wrapper.updateConfigFile(('qoe_sampler','logging_interval',3600))

    def testManagmentServerParams(self):
        '''Verifies the list of child nodes under Device.ManagementServer.'''
        self._startToInform()
        expected='''URL Username Password PeriodicInformEnable PeriodicInformInterval
        PeriodicInformTime ParameterKey ConnectionRequestURL ConnectionRequestUsername
        ConnectionRequestPassword'''.split()
        prefix='Device.ManagementServer.'
        expected=[ prefix+x for x in expected ]
        expected.append(prefix)
        expected.sort()
        actual=self.cpe.GetParameterNames(prefix, 0)
        actual=[ x[0] for x in actual ]
        actual.sort()
        self.assertEqual(actual,expected)

    def testForceInformParams(self):
        active_pan_wrapper.updateConfigFile(("generic", "device_summary", ""))
        inform=self._startToInform()
        expectedParams = '''Device.DeviceInfo.HardwareVersion
        Device.DeviceInfo.ProvisioningCode
        Device.DeviceInfo.SoftwareVersion
        Device.DeviceSummary
        Device.ManagementServer.ConnectionRequestURL
        Device.ManagementServer.ParameterKey
        Device.X_KABELDEUTSCHLAND-COM_Data.ActiveIPAddress
        Device.X_KABELDEUTSCHLAND-COM_Data.ActiveMACAddress
        Device.X_KABELDEUTSCHLAND-COM_Data.Settings.SmartCard.Card.SerialNumber'''.split()
        expectedParams.sort()
        reportedParams = [x['Name'] for x in inform['cwmp:Inform']['ParameterList']['ParameterValueStruct']]
        reportedParams.sort()
        self.assertEqual(expectedParams, reportedParams)
        #test device summary is returning an empty string
        devSum = self.cpe.GetParameterValues(['Device.DeviceSummary'])
        self.assertEqual(devSum[0][1], None)

if __name__ == '__main__':
     unittest2.main(verbosity=2)
        
        
        
 
     
        
        
        
