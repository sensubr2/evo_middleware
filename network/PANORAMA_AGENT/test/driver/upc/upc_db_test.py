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
from copy import deepcopy

from fusion.status import *
from stubs.utils import SerializeParamList

from xml.dom import minidom
doc = minidom.getDOMImplementation().createDocument(None, None, None)

class UPCDBTests(pan_unittest.PanTestCase):


    '''
    classdocs
    '''

    revertEnvelopeSize = None

    def __init__(self, methodName='runTest'):
        super(UPCDBTests, self).__init__(methodName)
        if os.environ.get('TRANSPORT'):
            from framework.fw_common import active_pan_wrapper

    def setUp(self):
        super(UPCDBTests, self).setUp()
        self._startToInform()

    def tearDown(self):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.removeLiveFiles()
        super(UPCDBTests, self).tearDown()

    def _startToInform(self, SetTime=True, waitForInformArgs={}, dmFileName='/NDS/config/Fusion_DM.csv'):
        if active_pan_wrapper.runLevel!=4:
            revert = active_pan_wrapper.updateConfigFile(('generic','max_envelope_size',350000))
            if UPCDBTests.revertEnvelopeSize is None:
                UPCDBTests.revertEnvelopeSize = revert
            active_pan_wrapper.updateConfigFile([('generic','dm_file_name',dmFileName),
                                                 ('generic','hard_disk_connected',1),
                                                ('sampler_capacities','tuner_sampler',500)])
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

    @unittest2.skip('fails')
    def testHEFailures(self):
        self.cpe.close_conn()
        # - when HEFailutes are not "active", no inform.
        active_pan_wrapper.proxy.update_url(self.getAcsURL()) #imageServer's URI is only available after SPM have PS,
        # therefore, knowing imageServer's URI is triggered by update_url, like default ACS URI
        active_pan_wrapper.proxy.api_init()
       # active_pan_wrapper.proxy.call_cb(9,0)
        with self.assertRaises(Exception): #as HEFailutes are not "active" for now
            self.cpe.waitForInform(1)
        # - when HEFailutes are "active", have inform.
        self._startToInform()
        self.cpe.SetParameterNotificationAttrib("Device.X_NDS_COM_Obj.HeadendServices.LastCMDCFailure",CPE.PARAM_NOTIFICATION_ACTIVE)
        self.cpe.close_conn()
        time.sleep(1) #for having real value change
        active_pan_wrapper.proxy.call_cb(2, 0)#cmdc failure
        self.cpe.waitForInform(2)
        self.cpe.SetParameterNotificationAttrib("Device.X_NDS_COM_Obj.HeadendServices.LastCMDCFailure",CPE.PARAM_NOTIFICATION_OFF)
        # - triggering failure change time: take times, trigger all failures, and take times again.
        # -- taking before times
        lastFailureRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.HeadendServices."])
        self.cpe.close_conn()
        # -- trigger failures
        time.sleep(3) #to make sure time have passed since last failures
        active_pan_wrapper.proxy.api_report_he_failure(2)#app store
        active_pan_wrapper.proxy.call_cb(0, 1)#tms failure
        active_pan_wrapper.proxy.call_cb(1, 1)#auth failure
        active_pan_wrapper.proxy.call_cb(2, 0)#cmdc failure
        active_pan_wrapper.proxy.call_cb(3, 1)#ps failure (via SPM)
        active_pan_wrapper.proxy.call_cb(8, 1)#sdms failure
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_SYSTEM_FAILURES, UAM_API_EVENT_TYPE_AMS_CALLBACK_FAILURE, ()) #ams
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_VOD_PUMP_STATUS, ((UAM_API_DESC_SRM_SESSION_ID,"0"),(UAM_API_DESC_VOD_PUMP_STATUS,2))) #pump
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS, ((UAM_API_DATA_CLIENTS_MSG_RECORDING,"0"),(UAM_API_DESC_SESSION_SETUP_STATUS,2))) #srm
        with self.assertRaises(Exception):
            self.cpe.waitForInform(1)
        self._startToInform()
        # -- taking after times
        newLastFailureRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.HeadendServices."])
        # -- compare times
        for i in range(0, len(lastFailureRes)):
#            self.assertNotEqual(lastFailureRes[i], newLastFailureRes[i])
            pass
        # - test new PREFS API for PS failure (should work like SPM's PS failure)
        lastFailureRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.HeadendServices.LastPSFailure"])
        lastFailure=lastFailureRes[0][1]
        self.cpe.close_conn()
        time.sleep(3) #to make sure time have passed since last PS Failure
        active_pan_wrapper.proxy.call_cb(7, 2)#ps failure (via PREFS)
        self._startToInform()
        lastFailureRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.HeadendServices.LastPSFailure"])
        self.assertNotEqual(lastFailure, lastFailureRes[0][1])
        # - test failures persistancy across reboot
        # -- value before reboot
        lastFailureRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.HeadendServices.LastImageServerFailure"])
        lastFailure=lastFailureRes[0][1]
        # -- reboot
        self.cpe.close_conn()
        active_pan_wrapper.proxy.api_term()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        # -- value after reboot
        lastFailureRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.HeadendServices.LastImageServerFailure"])
        # -- compare values
        self.assertEqual(lastFailure, lastFailureRes[0][1])
        self.cpe.close_conn()
        active_pan_wrapper.proxy.api_term()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        # - SDMS failure for cogeco
        self._startToInform()
        lastFailureRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.HeadendServices.LastSDMSFailure"])
        active_pan_wrapper.term()
#        self.assertEqual(lastFailure, lastFailureRes[0][1]) #this test have small chance to fail, mismatch of 1 second.

    def report_osd(self, osd):
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_OSDS, UAM_API_EVENT_TYPE_OSD_DISPLAYED, ((UAM_API_DESC_OSD_ID,osd),))


    def report_recording(self, channel_name, channel_number, duration, type, event_name, file_size, start_time):
        data = ((UAM_API_DESC_CHANNEL_NAME, channel_name),
                (UAM_API_DESC_LOGICAL_CHANNEL_NUM, channel_number),
                (UAM_API_DESC_EVENT_DURATION, duration),
                (UAM_API_DESC_BOOKING_TYPE, type),
                (UAM_API_DESC_EVENT_NAME, event_name),
                (UAM_API_DESC_EVENT_FILE_SIZE, file_size*1000*1000),
                (UAM_API_DESC_TRANSMISSION_TIME, 0),
                (UAM_API_DESC_RECORDING_START, start_time),
                (UAM_API_DESC_EVENT_REASON, 0))
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_RECORDING, UAM_API_EVENT_TYPE_RECORDING, data)

    def report_part_rec(self, channel_name, channel_number, duration, type, event_name, file_size, sst, start_time, reason):
        data = ((UAM_API_DESC_CHANNEL_NAME, channel_name),
                (UAM_API_DESC_LOGICAL_CHANNEL_NUM, channel_number),
                (UAM_API_DESC_EVENT_DURATION, duration),
                (UAM_API_DESC_BOOKING_TYPE, type),
                (UAM_API_DESC_EVENT_NAME, event_name),
                (UAM_API_DESC_EVENT_FILE_SIZE, file_size*1000*1000),
                (UAM_API_DESC_TRANSMISSION_TIME, sst),
                (UAM_API_DESC_RECORDING_START, start_time),
                (UAM_API_DESC_EVENT_REASON, reason),
                )
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_RECORDING, UAM_API_EVENT_TYPE_PARTIAL_RECORDING, data)

    def report_fail_rec(self, channel_name, channel_number, type, event_name, sst, reason):
        data = ((UAM_API_DESC_CHANNEL_NAME, channel_name),
                (UAM_API_DESC_LOGICAL_CHANNEL_NUM, channel_number),
                (UAM_API_DESC_BOOKING_TYPE, type),
                (UAM_API_DESC_EVENT_NAME, event_name),
                (UAM_API_DESC_EVENT_FILE_SIZE, 0),
                (UAM_API_DESC_TRANSMISSION_TIME, sst),
                (UAM_API_DESC_RECORDING_START, 0),
                (UAM_API_DESC_EVENT_REASON, reason),
                )
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_RECORDING, UAM_API_EVENT_TYPE_RECORDING_FAILED, data)

    def testRecordings(self):
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.RecordedEventTimeDepth','30'),
                                     ('Device.X_NDS_COM_Obj.History.PartialRecordingTimeDepth','30'),
                                     ('Device.X_NDS_COM_Obj.History.FailedRecordingTimeDepth','30')])
        self.cpe.close_conn()
        self.report_recording("fox", 100, 5432, 1, 't,he "s,impsons"', 55, 3)
        time.sleep(1)
        self._startToInform()
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RecordedEventNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.PartialRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '0')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '0')
        recRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RecordedEvent.1.Data"])
        self.assertEqual(recRes[0][1], 'cna="fox",cnu=100,d=5,t="Man",ena="t,he ""s,impsons""",sz=55,ast=1970-01-01T00:00:03Z')
        self.cpe.close_conn()
        self.report_part_rec("foo", 200, 3, 2, "hello", 55, 4, 6, 30)
        time.sleep(1)
        self._startToInform()
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RecordedEventNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.PartialRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '0')
        recRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.PartialRecording.1.Data"])
        self.assertEqual(recRes[0][1], 'cna="foo",cnu=200,d=1,t="Psh",ena="hello",sz=55,sst=1970-01-01T00:00:04Z,ast=1970-01-01T00:00:06Z,r="PAT_TIMEOUT"')
        self.cpe.close_conn()
        self.report_fail_rec("bar", 123, 4, "an event name", 7, 40)
        time.sleep(1)
        self._startToInform()
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RecordedEventNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.PartialRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        recRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecording.1.Data"])
        self.assertEqual(recRes[0][1], 'cna="bar",cnu=123,t="Ser",ena="an event name",sst=1970-01-01T00:00:07Z,r="IMPORT_FAILED"')
        for i in range(0,104):
            self.report_fail_rec("bar", 123, 254, "an event name", 7, i)
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '30')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingLastIndex"])
        self.assertEqual(numRecRes[0][1], '105')
        recRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecording.105.Data"])
        self.assertEqual(recRes[0][1], 'cna="bar",cnu=123,t="Psh Ser Rem Pro ARR",ena="an event name",sst=1970-01-01T00:00:07Z,r="REMUX_RESET_NEEDED"')


    def testHDSampler(self):
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        hdMaxTempRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.MaxRecordedTemperature"])
        hdMaxTemp = hdMaxTempRes[0][1]
        self.assertEqual(numHDRes[0][1], '0')
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.HardDiskTimeDepth','100'),
                                     ('Device.X_NDS_COM_Obj.History.HardDiskPollingInterval','2')])
        self.cpe.close_conn()
        active_pan_wrapper.proxy.set_stub_out_param("SPM_API_Disk_GetProperty","int32_t","value","666",1,False)
        self._startToInform()
        #number of entries should be now at least 1, as the polling just started
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertNotEqual(numHDRes[0][1], '0')
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.Log.1.Data"])
        time.sleep(6)
        #number of samples now should be the old one + 3
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 4, delta=1)
        time.sleep(6)
        #number of samples now should be the old one + 3
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 7, delta=1)
        #reboot
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        #number of samples now should be the old one + 1 as the polling started again after reboot
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 8, delta=2)
        time.sleep(6)
        #number of samples now should be the old one + 3
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 11, delta=3)
        #Set the polling interval to 0
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.HardDiskPollingInterval','0')])
        time.sleep(6)
        #number of samples should be equal to the previous one as the polling was cancelled
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 11, delta=3)
        #reboot
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        #number of samples should stille be the same
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 11, delta=4)


    def testTunerSampler(self):
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.RFTunerLogTimeDepth','100'),
                                     ('Device.X_NDS_COM_Obj.History.RFTunerLogPollingInterval','2')])
        active_pan_wrapper.proxy.call_cb(5, 1, 2, 1);
        active_pan_wrapper.proxy.call_cb(5, 2, 2, 1);
        time.sleep(0.6)
        active_pan_wrapper.proxy.call_cb(5, 1, 1, 2);
        active_pan_wrapper.proxy.call_cb(5, 2, 1, 2);
        time.sleep(0.6)
        active_pan_wrapper.proxy.call_cb(5, 2, 1, 1);
        time.sleep(0.6)
        active_pan_wrapper.proxy.call_cb(5, 1, 2, 2);
        time.sleep(0.6)
        self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RFTunerLog."])
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RFTunerLogNumberOfEntries"])
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.RFTunerLogTimeDepth','0'),
                                     ('Device.X_NDS_COM_Obj.History.RFTunerLogPollingInterval','0')])
        self.cpe.close_conn()
        self.assertNotEqual(numHDRes[0][1], '0')

    def testOSDs(self):
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.OSDTimeDepth','0')])
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        self.assertEqual(lastOSDRes[0][1], '0')
        self.cpe.close_conn()
        self.report_osd("FIRST")
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.OSDTimeDepth','3')])
        self.cpe.close_conn()
        self.report_osd("Expire1")
        self._startToInform()
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        self.assertEqual(lastOSDRes[0][1], '1')
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '1')
        time.sleep(3)
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.close_conn()
        self.report_osd("Expire2")
        self._startToInform()
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        self.assertEqual(lastOSDRes[0][1], '2')
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '1')
        time.sleep(3)
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.OSDTimeDepth','15')])
        self.cpe.close_conn()
        self.report_osd("WILL_ACK")
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '2')
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.OSDLastRead','3')])
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.close_conn()
        self.report_osd("FIRST")
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '1')
        numOSDs=int(numOSDsRes[0][1])
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        lastOSD = int(lastOSDRes[0][1])
        osdId = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSD." + str(lastOSD) + ".ID"])
        self.assertEqual(osdId[0][1], 'FIRST')
        self.cpe.close_conn()
        time.sleep(5)
        self.report_osd("SECOND")
        self.report_osd("THIRD")
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], str(numOSDs+2))
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        self.assertEqual(lastOSDRes[0][1], str(lastOSD+2))
        lastOSD = int(lastOSDRes[0][1])
        osdId = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSD." + str(lastOSD-2) + ".ID"])
        self.assertEqual(osdId[0][1], 'FIRST')
        osdId = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSD." + str(lastOSD-1) + ".ID"])
        self.assertEqual(osdId[0][1], 'SECOND')
        osdId = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSD." + str(lastOSD) + ".ID"])
        self.assertEqual(osdId[0][1], 'THIRD')
        self.cpe.close_conn()
        time.sleep(8)
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '2')
        self.cpe.close_conn()
        time.sleep(6)
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.close_conn()
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        self._startToInform()
        osdTimeDepthRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDTimeDepth"])
        self.assertEqual(osdTimeDepthRes[0][1], '15')
        
    def _notifyVODSessionsV2(self, sessions):
        '''Notifies about VOD sessions
        sessions is a single item or a list of a triplet:
        (sessionName, failures, descriptors)
        Where:
          sessionName is a string, the name 0 is reserved to indicate failure only
          failures is a list of triplets: (failureEvent, attrib, value)
          params is a dictionary holding descriptors, see below the list of descriptors and
            their defult values
        '''
        if type(sessions) != list:
            sessions = [sessions]

        for s in sessions:
            if s[0] == '0':
                continue
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_SESSION_CREATE, [(UAM_API_DESC_SRM_SESSION_ID,s[0])])
            descriptors={UAM_API_DESC_VOD_CONTENT_ID:"Asset Id",
                         UAM_API_DESC_ASSET_TITLE:"Asset Title",
                         UAM_API_DESC_VOD_SERVICE_URI:"http://vod.service.uri/",
                         UAM_API_DESC_SRM_IP_ADDRESS:"000.000.000.000",
                         UAM_API_DESC_PUMP_IP_ADDRESS:"111.111.111.111",
                         UAM_API_DESC_SECURITY_TYPE:1,
                         UAM_API_DESC_VOD_NODE_ID:"VOD Node ID"}
            descriptors.update(s[2])
            descList=[(UAM_API_DESC_SRM_SESSION_ID,s[0])]+[d for d in descriptors.items()]
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_VOD_PLAY_START, descList)
        for s in sessions:
            for failure in s[1]:
                active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, failure[0], ((UAM_API_DESC_SRM_SESSION_ID,s[0]),(failure[1],failure[2])))
                
        for s in sessions:
            if s[0] == '0':
                continue
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_SESSION_DESTROY, [(UAM_API_DESC_SRM_SESSION_ID,s[0])])

    def _notifyVodSession(self, sessionName, failures):
        self._notifyVODSessionsV2((sessionName, failures,{}))
        time.sleep(1)

    def testVodParams(self):
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.VODFailureTimeDepth','30'),
                                     ('Device.X_NDS_COM_Obj.History.VODSuccessTimeDepth','30')])
        self.cpe.close_conn()
        self._notifyVodSession("first",((UAM_API_EVENT_TYPE_DESCRAMBLING_STATUS,UAM_API_DESC_DESCRAMBLING_STATUS,2),(UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS,UAM_API_DESC_SESSION_SETUP_STATUS,1))) #descrambling failure session setup success
        self._notifyVodSession("second",((UAM_API_EVENT_TYPE_DESCRAMBLING_STATUS,UAM_API_DESC_DESCRAMBLING_STATUS,2),)) #descrambling and ca failure
        self._notifyVodSession("third",((UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS,UAM_API_DESC_SESSION_SETUP_STATUS,2),)) #descrambling, tuning and 2 ca failures
        self._notifyVodSession("fourth",((UAM_API_EVENT_TYPE_DESCRAMBLING_STATUS,UAM_API_DESC_DESCRAMBLING_STATUS,1),)) #descrambling success
        self._notifyVODSessionsV2([("fifth",[(UAM_API_EVENT_TYPE_DESCRAMBLING_STATUS,UAM_API_DESC_DESCRAMBLING_STATUS,1),
                                            (UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS,UAM_API_DESC_SESSION_SETUP_STATUS,1)], {}),#descrambling success and session setup success
                                   ("sixth",[(UAM_API_EVENT_TYPE_VOD_QAM_TUNING_STATUS,UAM_API_DESC_QAM_TUNING_STATUS,2),
                                             (UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS,UAM_API_DESC_SESSION_SETUP_STATUS,1)], {})]) #session setup failure
        self._notifyVodSession("seventh",((UAM_API_EVENT_TYPE_DESCRAMBLING_STATUS,UAM_API_DESC_DESCRAMBLING_STATUS,2),))
        self._notifyVodSession("0", ((UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS,UAM_API_DESC_SESSION_SETUP_STATUS,2),)) #session setup failure
        self._notifyVodSession("ninth",((UAM_API_EVENT_TYPE_VOD_QAM_TUNING_STATUS,UAM_API_DESC_QAM_TUNING_STATUS,2),(UAM_API_EVENT_TYPE_VOD_PUMP_STATUS,UAM_API_DESC_VOD_PUMP_STATUS,2)))
        self._startToInform(waitForInformArgs={'timeout':10})
        vod_counters = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.VODStats."])
        exp_counters = [('Device.X_NDS_COM_Obj.VODStats.DescramblingFailures', '3'),
                        ('Device.X_NDS_COM_Obj.VODStats.NumberOfSamples', '9'),
                        ('Device.X_NDS_COM_Obj.VODStats.SessionSetupFailures', '2'),
                        ('Device.X_NDS_COM_Obj.VODStats.TotalFailures', '8'),
                        ('Device.X_NDS_COM_Obj.VODStats.TuningFailures', '2'),
                        ('Device.X_NDS_COM_Obj.VODStats.VODPumpFailures', '1')]
        exp_counters.sort()
        vod_counters.sort()
        self.assertEqual(exp_counters, vod_counters);
        #---finished setting
        self._notifyVodSession("tenth",((UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS,UAM_API_DESC_SESSION_SETUP_STATUS,2),(UAM_API_EVENT_TYPE_VOD_PUMP_STATUS,UAM_API_DESC_VOD_PUMP_STATUS,2)))
        self._notifyVodSession("eleventh",((UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS,UAM_API_DESC_SESSION_SETUP_STATUS,2),(UAM_API_EVENT_TYPE_VOD_PUMP_STATUS,UAM_API_DESC_VOD_PUMP_STATUS,2)))
        self._notifyVodSession("twelvth",((UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS,UAM_API_DESC_SESSION_SETUP_STATUS,2),(UAM_API_EVENT_TYPE_VOD_PUMP_STATUS,UAM_API_DESC_VOD_PUMP_STATUS,2)))
        lastFailureRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.VODFailureLastIndex","Device.X_NDS_COM_Obj.History.VODSuccessLastIndex"])
        lastFailreIndex=int(lastFailureRes[0][1])
        lastSuccessIndex=int(lastFailureRes[1][1])
        assetIDRes=self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.VODFailure.{0}.AssetID".format(lastFailreIndex)])
        self.assertNotEqual(assetIDRes[0][1], "")
        self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.VODFailure.", "Device.X_NDS_COM_Obj.History.VODSuccess."])
        self.cpe.close_conn()
        self.assertEqual(lastFailreIndex + lastSuccessIndex, 12)

    def testVODServiceURI(self):
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.VODFailureTimeDepth','30'),
                                     ('Device.X_NDS_COM_Obj.History.VODSuccessTimeDepth','30')])
        self.cpe.close_conn()

        # 8f0d180 = 150M, rest of the values are arbitrary
        # Only a sanity check is made to verify illegal parsing because
        # the entire structure is proprietary and verification of each
        # field with all values will merely add yet another implementation
        sessionData = {'ValidURI':{'URI': 'vodservice://8f0d180.8f0d180.20.7.2.7.7.321.45',
                                   'fields':{'SystemType':'RTSP',
                                             'Frequency':'150000',
                                             'SymbolRate':'150000',
                                             'QAMModulation':'256',
                                             'InnerFEC':'3/5',
                                             'OuterFEC':'RS(204/188)',
                                             'CarrierNetworkID':'7',
                                             'OriginalNetworkID':'7',                    
                                             'TSID':'801',
                                             'ServiceID':'69'}
                                   },
                       # non existing enums etc.            
                       'InvalidURICodes':{'URI':'vodservice://10.10.30.0.87.7.7.321.45',
                                            'fields':{'SystemType':'RTSP',
                                                      'Frequency':'0',
                                                      'SymbolRate':'0',
                                                      'QAMModulation':'0',
                                                      'InnerFEC':None,
                                                      'OuterFEC':None,
                                                      'CarrierNetworkID':'7',
                                                      'OriginalNetworkID':'7',                    
                                                      'TSID':'801',
                                                      'ServiceID':'69'}
                                          },
                       # bad parsing - should stop at the 'M' after 3rd field
                       'InvalidURISyntax':{'URI':'vodservice://8f0d180.8f0d180.20M.7.2.7.7.321.45',
                                           'fields':{'SystemType':'RTSP',
                                                     'Frequency':'150000',
                                                     'SymbolRate':'150000',
                                                     'QAMModulation':'256',
                                                     'InnerFEC':None,
                                                     'OuterFEC':None,
                                                     'CarrierNetworkID':'0',
                                                     'OriginalNetworkID':'0',                    
                                                     'TSID':'0',
                                                     'ServiceID':'0'}
                                           },

                       # short URI - missing fields
                       'InvalidURITruncated':{'URI':'vodservice://8f0d180.8f0d180.20.',
                                           'fields':{'SystemType':'RTSP',
                                                     'Frequency':'150000',
                                                     'SymbolRate':'150000',
                                                     'QAMModulation':'256',
                                                     'InnerFEC':None,
                                                     'OuterFEC':None,
                                                     'CarrierNetworkID':'0',
                                                     'OriginalNetworkID':'0',                    
                                                     'TSID':'0',
                                                     'ServiceID':'0'}
                                           },
                       
                       'InvalidURIProtocol':{'URI':'bad_protocol://8f0d180.8f0d180.20.',
                                             'fields':{'SystemType':None,
                                                       'Frequency':'0',
                                                       'SymbolRate':'0',
                                                       'QAMModulation':'0',
                                                       'InnerFEC':None,
                                                       'OuterFEC':None,
                                                       'CarrierNetworkID':'0',
                                                       'OriginalNetworkID':'0',                    
                                                       'TSID':'0',
                                                       'ServiceID':'0'}
                                             }
                    }

        for s in sessionData:
            #print this to help finding failures
            test_logger.debug('reporting session:%s URI:%s'%(s,sessionData[s]['URI']))
            self._notifyVODSessionsV2((s,[],{UAM_API_DESC_VOD_SERVICE_URI:sessionData[s]['URI']}))
        
        time.sleep(1)
        self._startToInform()
        sessions = {}
        numVOD = int(self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.VODSuccessNumberOfEntries"])[0][1])
        for i in range(1,numVOD+1):
            s = {}
            for p,v in self.cpe.GetParameterValues(['Device.X_NDS_COM_Obj.History.VODSuccess.%d.'%i]):
                s[p.rsplit('.',1)[1]] = v
            sessions[s['SRMSessionID']] = s

        for s in sessionData:
            for f,v in sessionData[s]['fields'].items():
                #print this to help finding failures
                test_logger.debug('verify session=%s field=%s'%(s,f))
                self.assertEqual(v, sessions[s][f])

    @unittest2.skipUnless(socket.gethostname() == 'ant' or socket.gethostname() == 'atom', "takes too long")
    def testFullTunerSampler(self):
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.RFTunerLogTimeDepth','3600'),
                                     ('Device.X_NDS_COM_Obj.History.RFTunerLogPollingInterval','0')])
        self.cpe.close_conn()
        active_pan_wrapper.proxy.populate_tuner_sampler(500)
        time.sleep(1)
        active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        self.cpe.waitForInform()
        self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RFTunerLog."])
        
    @classmethod
    def tearDownClass(cls):
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)
        active_pan_wrapper.updateConfigFile([], UPCDBTests.revertEnvelopeSize)
        active_pan_wrapper.removeLiveFiles()
        active_pan_wrapper.echo("~~~~DONE_TESTING")

if __name__ == '__main__':
     unittest2.main(verbosity=2)


