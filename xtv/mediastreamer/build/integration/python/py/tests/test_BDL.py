import os.path
import calendar
import datetime
from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

import logging
logger = logging.getLogger("MSL")

#TODO: add scrmbled tests
#TODO: add playback to all tests
#TODO: add trickmodes tests

def get_index(content_id):
    return open(os.path.join(os.path.dirname(__file__), 'data', '%s.bin' % str(content_id)), "rb").read()
MINUTE=60
#below configuration valid for FDP-EG12-0201-082.ts stream file
'''
STREAM_LENGTH_TIME=31*MINUTE #stream file duration
STREAM_END_TIME="05/07/2011 14:31:00"

config = dict(
    BDL1=dict(start_time="05/07/2011 14:21:30", duration=60, content_id=1552481411, total_chunks=1),
    BDL2=dict(start_time="05/07/2011 14:09:20", duration=240, content_id=1552481414, total_chunks=7),
    BDL3=dict(start_time="05/07/2011 14:17:00", duration=240, content_id=1552481414, total_chunks=7),
)
'''

#below configuration valid for FDP-EG12-0201-081.ts stream file

STREAM_LENGTH_TIME=22*MINUTE #stream file duration
STREAM_END_TIME="13/12/2010 14:22:00"

config = dict(
    BDL1=dict(start_time="13/12/2010 14:13:00", duration=60, content_id=1565730723, total_chunks=1),
    BDL2=dict(start_time="13/12/2010 14:01:20", duration=240, content_id=1565730724, total_chunks=6, expected_size=0x17A3D6B3),
    BDL3=dict(start_time="13/12/2010 14:09:00", duration=240, content_id=1565730724, total_chunks=6, expected_size=0x17A3D6B3),
)

class BDL_Tests(MslTestCase):

    def test_0001_BDL_RecordingAndPlayback(self, live_service=None, bdl_service=None):
        '''
        Simple Recording of Broadcast Download (BDL), and playback of it.
        '''
        #TODO: better name for live_service
        if live_service is None: live_service = MSL_MASTER_SRV_1
        if bdl_service is None: bdl_service = MSL_MASTER_SRV_2
        bdl_event = config['BDL2']
        vfile_name="EventA"
        
        MslSystem.SetActivityState("PVR")
        self._wait_for_bdl_event_time(live_service, bdl_event['start_time'])

        self.step("Start BDL Recording", "Recording Starts")
        bdl = BDLRecordConnection("bdl1", bdl_service)
        bdl.Prepare()
        bdl.StartVFile(vfile_name)
        bdl.Run()
        self.step("Start Acquisition")
        bdl.StartAcquisition(vfile_name, bdl_event['content_id'])

        self.step("Wait for BDL Event to be fully recorded")
        bdl.WaitForEventFinish(10*MINUTE)

        bdl.StopAcquisition()

        bdl.Import(vfile_name, bdl_event['expected_size'])

        bdl.Stop()
        bdl.Destroy()
 
        self.step("Playback BDL Event", "Video OK")
        play = PlaybackConnection("EventA", MSL_MASTER_SRV_1)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(bdl_event['duration'] + 10, "EOF")
        play.Stop()
        play.Destroy()
        
    def test_0002_BDL_StopAndResumeRecording(self, service=None, time_in_sec=60):
        '''
        Start BDL recording from the top, stop it in the middle, resume it immediately.
        and waiting to the end of downlaod . then wait for re-transmition of 
        the BDL event, and resume recording from the top
        '''  
        if service is None: service = MSL_MASTER_SRV_1
        bdl_service = MSL_MASTER_SRV_2
        vfile_name = "EventA"
        bdl_event = config['BDL2']
        
        MslSystem.SetActivityState("PVR")
        self._wait_for_bdl_event_time(service, bdl_event['start_time'])
        
        #start BDL recording and stop it in the middle
        self.step("Start BDL Recording", "Recording Starts")
        bdl = BDLRecordConnection("bdl", bdl_service)
        bdl.Prepare()
        bdl.StartVFile(vfile_name)
        bdl.Run()
        self.step("Start Acquisition")
        bdl.StartAcquisition(vfile_name, bdl_event['content_id'])
        MslSystem.Wait(time_in_sec)
        self.step("Stopping Event Recording")
        bdl.StopAcquisition()
        bdl.WaitForEventPartial(MINUTE)
        bdl.Stop()
        bdl.Destroy()
        
        #resume recording from current position (expected to be partial)
        self.test_0003_BDL_ResumeRecording(service,bdl_service,vfile_name, bdl_event, False)
        
        
        #resume recording from the next transmition (ecpected to be full)
        bdl_event = config['BDL3']
        self.test_0003_BDL_ResumeRecording(service,bdl_service,vfile_name, bdl_event, True)
        
    def test_0003_BDL_ResumeRecording(self, live_service=None, bdl_service=None, vfile_name="EventA", bdl_event=config['BDL2'], resumedFromStart=True):
        '''
        Resume previously stopped BDL Recording. wait for BDL event start time 
        (if given param resumedFromStart is true)  and start recording
        '''       
        if live_service is None: live_service = MSL_MASTER_SRV_1
        if bdl_service is None: bdl_service = MSL_MASTER_SRV_2
        
        if resumedFromStart:
            self._wait_for_bdl_event_time(live_service, bdl_event['start_time'])
        
        self.step("Resume BDL Recording", "Recording Starts")
        bdl = BDLRecordConnection("bdl1", bdl_service,append_recording=vfile_name)
        bdl.Resume()
        self.step("Start Acquisition")
        bdl.StartAcquisition(vfile_name, bdl_event['content_id'])
        
        if resumedFromStart:
            self.step("Wait for BDL Event to be fully recorded")
            bdl.WaitForEventFinish(10*MINUTE)
        else:
            self.step("Wait for BDL Event to be partially recorded")
            bdl.WaitForEventPartial(10*MINUTE)

        bdl.StopAcquisition()
        bdl.Stop()
        bdl.Destroy()     
       
    def _wait_for_bdl_event_time(self, service, event_time):
        self.step("Start Live", "Video OK")
        live1 = LiveConnection("live1", service)
        live1.Prepare()
        live1.Run()
        self.step("Wait for BDL Event", "Event time Arrived")
        # TODO: get paramertes from config based on stream
        # should it have a time out ?
        streamEndTimeSec = int(calendar.timegm(datetime.datetime.strptime(STREAM_END_TIME, "%d/%m/%Y %H:%M:%S").timetuple()))
        live1.WaitForTime(event_time,STREAM_LENGTH_TIME,streamEndTimeSec)
        self.step("Stoping live")
        live1.Stop()
        live1.Destroy()

        
     


