from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import *
from framework.pan_const import *
import urllib2
import unittest2
from time import sleep
import time
from urlparse import urlparse
from Queue import Empty
from fusion.status import *

VOD_SUCCESS = 0
DESCRAMBLING_FAILURE = 1
TUNING_FAILURE = 2
SESSION_SETUP_FAILURE = 4
PUMP_FAILURE = 8


class TMDBTests(pan_unittest.PanTestCase):
    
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

    def report_osd(self, osd):
        active_pan_wrapper.proxy.reportEvent(3,int(osd))

    def report_recording(self, num4Strings, num):
        active_pan_wrapper.proxy.reportEvent(2,200 + num*10 + num4Strings)
    def report_part_rec(self, num4Strings, num):
        active_pan_wrapper.proxy.reportEvent(2,100 + num*10 + num4Strings)
    def report_fail_rec(self, num4Strings, num):
        active_pan_wrapper.proxy.reportEvent(2,000 + num*10 + num4Strings)
    
    def report_tuner(self, tunerIndex, bool1, bool2):
        active_pan_wrapper.proxy.reportEvent(1,tunerIndex*100 + bool2*10 + bool1)

    def report_success_vod(self, num4Strings, num):
        active_pan_wrapper.proxy.reportEvent(4,100 + num*10 + num4Strings)

    def report_failed_vod(self, num4Strings, num):
        active_pan_wrapper.proxy.reportEvent(4,200 + num*10 + num4Strings)


    def testRecordings(self):
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.RecordedEventTimeDepth','30'),
                                     ('Device.X_NDS_COM_Obj.History.PartialRecordingTimeDepth','30'),
                                     ('Device.X_NDS_COM_Obj.History.FailedRecordingTimeDepth','30')])
        self.cpe.close_conn()
        self.report_recording(4,3)
        time.sleep(1)
        self._startToInform()
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RecordedEventNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.PartialRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '0')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '0')
        recRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RecordedEvent.1.Data"])
        #self.assertEqual(recRes[0][1], 'cna="4",cnu=3,d=3,t="Psh",ena="4",sz=3,ast=1970-01-01T00:00:03Z') #stub is too stupid
        self.assertEqual(recRes[0][1], 'cna="4",cnu=3,d=3,t="Psh",ena="4",sz=3,sst=1970-01-01T00:00:03Z,ast=1970-01-01T00:00:03Z,r="4"')
        self.cpe.close_conn()
        self.report_part_rec(5,2)
        time.sleep(1)
        self._startToInform()
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RecordedEventNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.PartialRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '0')
        recRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.PartialRecording.1.Data"])
        self.assertEqual(recRes[0][1], 'cna="5",cnu=2,d=2,t="Psh",ena="5",sz=2,sst=1970-01-01T00:00:02Z,ast=1970-01-01T00:00:02Z,r="5"')
        self.cpe.close_conn()
        self.report_fail_rec(6,1)
        time.sleep(1)
        self._startToInform()
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RecordedEventNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.PartialRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '1')
        recRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecording.1.Data"])
        #self.assertEqual(recRes[0][1], 'cna="6",cnu=1,t="Psh",ena="6",sst=1970-01-01T00:00:01Z,r="6"') #stub is too stupid
        self.assertEqual(recRes[0][1], 'cna="6",cnu=1,d=1,t="Psh",ena="6",sz=1,sst=1970-01-01T00:00:01Z,ast=1970-01-01T00:00:01Z,r="6"')
        for i in range(0,104):
            self.report_fail_rec(8, 5)
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingNumberOfEntries"])
        self.assertEqual(numRecRes[0][1], '30')
        numRecRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecordingLastIndex"])
        self.assertEqual(numRecRes[0][1], '105')
        recRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.FailedRecording.105.Data"])
        #self.assertEqual(recRes[0][1], 'cna="8",cnu=5,t="Psh",ena="8",sst=1970-01-01T00:00:05Z,r="8"') #stub is too stupid
        self.assertEqual(recRes[0][1], 'cna="8",cnu=5,d=5,t="Psh",ena="8",sz=5,sst=1970-01-01T00:00:05Z,ast=1970-01-01T00:00:05Z,r="8"')

    def testHDSampler(self):
        #numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        #hdMaxTempRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.MaxRecordedTemperature"])
        #hdMaxTemp = hdMaxTempRes[0][1]
        #self.assertEqual(numHDRes[0][1], '0')
#        active_pan_wrapper.proxy.set_stub_out_param("SPM_API_Disk_GetProperty","int32_t","value","666",1,False)
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.HardDiskTimeDepth','100'),
                                    ('Device.X_NDS_COM_Obj.History.HardDiskPollingInterval','2')])
        time.sleep(1)
        #number of entries should be now at least 1, as the polling just started
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertNotEqual(numHDRes[0][1], '0')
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
        active_pan_wrapper.term()
        self._startToInform()
        #number of samples now should be the old one + 1 as the polling started again after reboot
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 8, delta=1)
        time.sleep(6)
        #number of samples now should be the old one + 3
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 11, delta=1)
        #Set the polling interval to 0
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.HardDiskPollingInterval','0')])
        time.sleep(6)
        #number of samples should be equal to the previous one as the polling was cancelled
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 11, delta=1)
        #reboot
        self.cpe.close_conn()
        active_pan_wrapper.term()
        self._startToInform()
        #number of samples should stille be the same
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.HardDisk.1.LogNumberOfEntries"])
        self.assertAlmostEqual(int(numHDRes[0][1]), 11, delta=1)

    def testTunerSampler(self):
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.RFTunerLogTimeDepth','100'),
                                     ('Device.X_NDS_COM_Obj.History.RFTunerLogPollingInterval','2')])
        self.report_tuner(1, 1, 0);
        self.report_tuner(2, 1, 1);
        time.sleep(0.6)
        self.report_tuner(1, 0, 1);
        self.report_tuner(2, 0, 1);
        time.sleep(0.6)
        self.report_tuner(2, 0, 0);
        time.sleep(0.6)
        self.report_tuner(1, 1, 1);
        time.sleep(0.6)
        self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RFTunerLog."])
        numHDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.RFTunerLogNumberOfEntries"])
        self.cpe.close_conn()
        self.assertNotEqual(numHDRes[0][1], '0')
        time.sleep(30)

    def testOSDs(self):
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.OSDTimeDepth','0')])
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        self.assertEqual(lastOSDRes[0][1], '0')
        self.cpe.close_conn()
        self.report_osd("100")
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.OSDTimeDepth','2')])
        self.cpe.close_conn()
        self.report_osd("101")
        self._startToInform()
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        self.assertEqual(lastOSDRes[0][1], '1')
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '1')
        time.sleep(3)
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.close_conn()
        self.report_osd("102")
        self._startToInform()
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        self.assertEqual(lastOSDRes[0][1], '2')
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '1')
        time.sleep(3)
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.close_conn()
        self.report_osd("103")
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.OSDTimeDepth','15')])
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '1')
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.OSDLastRead','3')])
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.close_conn()
        self.report_osd("100")
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '1')
        numOSDs=int(numOSDsRes[0][1])
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        lastOSD = int(lastOSDRes[0][1])
        osdId = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSD." + str(lastOSD) + ".ID"])
        self.assertEqual(osdId[0][1], '100')
        self.cpe.close_conn()
        time.sleep(5)
        self.report_osd("112")
        self.report_osd("113")
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], str(numOSDs+2))
        lastOSDRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDLastIndex"])
        self.assertEqual(lastOSDRes[0][1], str(lastOSD+2))
        lastOSD = int(lastOSDRes[0][1])
        osdId = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSD." + str(lastOSD-2) + ".ID"])
        self.assertEqual(osdId[0][1], '100')
        osdId = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSD." + str(lastOSD-1) + ".ID"])
        self.assertEqual(osdId[0][1], '112')
        osdId = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSD." + str(lastOSD) + ".ID"])
        self.assertEqual(osdId[0][1], '113')
        self.cpe.close_conn()
        time.sleep(11)
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '2')
        self.cpe.close_conn()
        time.sleep(6)
        self._startToInform()
        numOSDsRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDNumberOfEntries"])
        self.assertEqual(numOSDsRes[0][1], '0')
        self.cpe.close_conn()
        active_pan_wrapper.term()
        self._startToInform()
        osdTimeDepthRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.OSDTimeDepth"])
        self.assertEqual(osdTimeDepthRes[0][1], '15')

    def _notifyVodSession(self, sessionName, failures):
        if sessionName!="0":
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_SESSION_CREATE, ((UAM_API_DESC_SRM_SESSION_ID,sessionName),))
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_VOD_PLAY_START, ((UAM_API_DESC_SRM_SESSION_ID,sessionName),
                                                                (UAM_API_DESC_VOD_CONTENT_ID,"Asset Id"),
                                                                #(UAM_API_DESC_ASSET_TITLE, "Asset Title"),
                                                                (UAM_API_DESC_VOD_SERVICE_URI, "http://vod.service.uri/"),
                                                                (UAM_API_DESC_SRM_IP_ADDRESS, "000.000.000.000"),#srm ip address
                                                                (UAM_API_DESC_PUMP_IP_ADDRESS, "111.111.111.111"),#pump ip address
                                                                (UAM_API_DESC_SECURITY_TYPE, 1), #security type
                                                                (UAM_API_DESC_VOD_NODE_ID, "VOD Node ID"),
                                                                ))
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_PLAY_ON, ((UAM_API_DESC_SRM_SESSION_ID,sessionName),))
        for failure in failures:
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, failure[0], ((UAM_API_DESC_SRM_SESSION_ID,sessionName),(failure[1],failure[2])))
        if sessionName!="0":
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_SESSION_DESTROY, ((UAM_API_DESC_ASSET_TITLE, "Asset Title"),(UAM_API_DESC_SRM_SESSION_ID,sessionName),))
        time.sleep(1)

    def _notify2VodSessions(self, sessionName, failures, sessionName2, failures2):
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_SESSION_CREATE, ((UAM_API_DESC_SRM_SESSION_ID,sessionName),))
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_VOD_PLAY_START, ((UAM_API_DESC_SRM_SESSION_ID,sessionName),
                                                            (UAM_API_DESC_VOD_CONTENT_ID,"Asset Id"),
                                                            (UAM_API_DESC_ASSET_TITLE, "Asset Title"),
                                                            (UAM_API_DESC_VOD_SERVICE_URI, "http://vod.service.uri/"),
                                                            (UAM_API_DESC_SRM_IP_ADDRESS, "000.000.000.000"),#srm ip address
                                                            (UAM_API_DESC_PUMP_IP_ADDRESS, "111.111.111.111"),#pump ip address
                                                            (UAM_API_DESC_SECURITY_TYPE, 1), #security type
                                                            (UAM_API_DESC_VOD_NODE_ID, "VOD Node ID"),
                                                            ))
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_SESSION_CREATE, ((UAM_API_DESC_SRM_SESSION_ID,sessionName2),))
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_VOD_PLAY_START, ((UAM_API_DESC_SRM_SESSION_ID,sessionName2),
                                                            (UAM_API_DESC_ASSET_TITLE,"Asset Id"),
                                                            (UAM_API_DESC_ASSET_TITLE, "Asset Title"),
                                                            (UAM_API_DESC_VOD_SERVICE_URI, "http://vod.service.uri/"),
                                                            (UAM_API_DESC_SRM_IP_ADDRESS, "000.000.000.000"),#srm ip address
                                                            (UAM_API_DESC_PUMP_IP_ADDRESS, "111.111.111.111"),#pump ip address
                                                            (UAM_API_DESC_SECURITY_TYPE, 1), #security type
                                                            (UAM_API_DESC_VOD_NODE_ID, "VOD Node ID"),
                                                            ))
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_PLAY_ON, ((UAM_API_DESC_SRM_SESSION_ID,sessionName),))
        for failure in failures:
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, failure[0], ((UAM_API_DESC_SRM_SESSION_ID,sessionName),(failure[1],failure[2])))
        for failure in failures2:
            active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, failure[0], ((UAM_API_DESC_SRM_SESSION_ID,sessionName2),(failure[1],failure[2])))
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_SESSION_DESTROY, ((UAM_API_DESC_SRM_SESSION_ID,sessionName),))
        active_pan_wrapper.proxy.raise_uam_event(UAM_API_DATA_CLIENTS_MSG_VOD, UAM_API_EVENT_TYPE_SESSION_DESTROY, ((UAM_API_DESC_SRM_SESSION_ID,sessionName2),))

    def testAVodParams(self):
        self._startToInform()
        self.cpe.SetParameterValues([('Device.X_NDS_COM_Obj.History.VODFailureTimeDepth','30'),
                                     ('Device.X_NDS_COM_Obj.History.VODSuccessTimeDepth','30')])
        self.cpe.close_conn()
        self.report_failed_vod(1, DESCRAMBLING_FAILURE | PUMP_FAILURE) 
        self.report_failed_vod(2, DESCRAMBLING_FAILURE | TUNING_FAILURE)
        self.report_failed_vod(3, SESSION_SETUP_FAILURE)
        self.report_failed_vod(4, TUNING_FAILURE | DESCRAMBLING_FAILURE)
        self.report_success_vod(5, 0)
        self._startToInform()
        vod_counters = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.VODStats."])
        exp_counters = [('Device.X_NDS_COM_Obj.VODStats.DescramblingFailures', '3'),
                        ('Device.X_NDS_COM_Obj.VODStats.NumberOfSamples', '5'),
                        ('Device.X_NDS_COM_Obj.VODStats.SessionSetupFailures', '1'),
                        ('Device.X_NDS_COM_Obj.VODStats.TotalFailures', '7'),
                        ('Device.X_NDS_COM_Obj.VODStats.TuningFailures', '2'),
                        ('Device.X_NDS_COM_Obj.VODStats.VODPumpFailures', '1')]
        exp_counters.sort()
        vod_counters.sort()
        self.assertEqual(exp_counters, vod_counters);
        #---finished setting
        lastFailureRes = self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.VODFailureLastIndex","Device.X_NDS_COM_Obj.History.VODSuccessLastIndex"])
        lastFailreIndex=int(lastFailureRes[0][1])
        lastSuccessIndex=int(lastFailureRes[1][1])
        assetIDRes=self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.VODFailure.{0}.AssetID".format(lastFailreIndex)])
        self.assertNotEqual(assetIDRes[0][1], "")
        self.cpe.GetParameterValues(["Device.X_NDS_COM_Obj.History.VODFailure.", "Device.X_NDS_COM_Obj.History.VODSuccess."])
        self.cpe.close_conn()
        self.assertEqual(lastFailreIndex, 4)
        self.assertEqual(lastSuccessIndex, 1)

    @classmethod
    def tearDownClass(cls):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        sleep(10)

if __name__ == '__main__':
     unittest2.main(verbosity=2)
        
                    
