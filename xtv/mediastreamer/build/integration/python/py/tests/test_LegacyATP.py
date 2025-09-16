from connections import *
from connections.record import BackgroundRecording
from server import *
from nose.plugins.attrib import attr as test_attributes

class LegacyATP_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\LegacyATP"

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0001_live(self, service=None, time_in_sec=30):        
        """ Simple Live Viewing for 30 secs """
        
        time_in_sec = self.get_parameter("time_in_sec", time_in_sec)
        service = self.get_parameter("service", service) 
        if service is None: service = MSL_MASTER_SRV_1
                                                     
        self.step("Start Live Viewing", "Video OK")
        live1 = LiveConnection("live1", service)
        live1.Prepare()
        live1.Run()
        MslSystem.Wait(time_in_sec)
        
        self.step("Stop Live Viewing", "Video Stops")
        live1.Stop()
        live1.Destroy()
            
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0001_live)
    def test_0001A_live_MPEG4_MediumBitrate(self):
        '''{0}
        on MPEG4 Medium Bitrate channel'''
        service = MSL_MASTER_SRV_31
        self.test_0001_live(service=service)
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0001_live)
    def test_0001B_live_MPEG2_HighBitrate(self):
        '''{0}
        on MPEG2 High Bitrate channel'''
        service = MSL_MASTER_SRV_11
        self.test_0001_live(service=service)
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0001_live)
    def test_0001C_live_Scrambled(self):
        '''{0}
        on a scrambled channel'''
        service = MSL_MASTER_SRV_61
        self.test_0001_live(service=service)
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0003_QuickLiveRecPlay(self, service=None, wait_for_decoding=True):
        '''
        Live viewing and recording on the same channel, also plays the recorded content
        
        |---/L/----/R/----/SL/---/SR/----/P/----|

        /L/ - Start Live Viewing
        /R/ - start Recording
        /SL/ - Stop Liveviewing
        /SR/ - Stop Recording
        /P/ - Playback the recored content

        '''
        
        if service is None:
             service = MSL_MASTER_SRV_1
        
        self.step("Start live", "Video OK")
        live1 = LiveConnection("live1", service, wait_for_decoding=wait_for_decoding)
        live1.Prepare()
        live1.Run()
        MslSystem.Wait(40)
        MslSystem.SetActivityState("PVR")

        
        self.step("Start Recording", "Record starts OK")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()
        
        MslSystem.Wait(5)
        
        self.step("Stop live", "Video Stops")
        live1.Stop()
        live1.Destroy()
                
        self.step("Start Playback")
        play = PlaybackConnection("EventA", service, wait_for_decoding=wait_for_decoding)
        play.Prepare()
        play.Run()
        MslSystem.Wait(40)
        
        self.step("Stop Recording")
        rec1.StopVFile("EventA")
        rec1.Stop()
        rec1.Destroy()
        
        MslSystem.Wait(5)
        self.step("Stop Playback")
        play.Stop()
        play.Destroy()
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0003_QuickLiveRecPlay)
    def test_0003A_QuickLiveRecPlay_MPEG2_HighBitrate(self):
        '''{0}
        with MPEG2 and High Bitrate'''
        service = MSL_MASTER_SRV_11
        self.test_0003_QuickLiveRecPlay(service = service)
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0003_QuickLiveRecPlay)    
    def test_0003B_QuickLiveRecPlay_MPEG4_MediumBitrate(self):
        '''{0}
        with MPEG4 and Medium Bitrate. '''
        service = MSL_MASTER_SRV_31
        self.test_0003_QuickLiveRecPlay(service = service)

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0003_QuickLiveRecPlay)
    def test_0003C_QuickLiveRecPlay_AudioOnly(self):
        '''{0}
        with Audio Only. '''
        service = MSL_MASTER_SRV_146
        self.test_0003_QuickLiveRecPlay(service = service, wait_for_decoding=False)

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0003_QuickLiveRecPlay)
    def test_0003D_QuickLiveRecPlay_Scrambled(self):
        '''{0}
        on a scrambled channel'''
        service = MSL_MASTER_SRV_61
        self.test_0003_QuickLiveRecPlay(service=service)
        
    def test_0006_Channel_Change_RB(self, services=[]):
        ''' Channel Change during Recording (i.e. RB) '''
        if services == []:
             services = [MSL_MASTER_SRV_1, MSL_MASTER_SRV_2]
        
        MslSystem.SetActivityState("PVR")
        self.step("Start live", "Video OK")
        live1 = LiveConnection("live1", services[0])
        live1.Prepare()
        live1.Run()
        MslSystem.Wait(10)
        
        self.step("Start Recording", "Record starts OK")
        rec1 = RecordConnection("rec1", services[0])
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()
        
        MslSystem.Wait(30)
        
        self.step("Stop live", "Video Stops")
        live1.Stop()
        live1.Destroy()
        
        self.step("Start live", "Video OK")
        live2 = LiveConnection("live2", services[1]) 
        live2.Prepare()       
        live2.Run()
        MslSystem.Wait(30)
        
        self.step("Stop live", "Video Stops")
        live2.Stop()
        live2.Destroy()
        
        self.step("Playback the RB", "Video OK")
        play = PlaybackConnection("EventA", services[0])
        play.Prepare()
        play.Run()
        MslSystem.Wait(40)
        play.Stop()
        play.Destroy()
        
        self.step("Stop Recording", "Record Stops")
        rec1.Stop()
        rec1.Destroy()
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0006_Channel_Change_RB)
    def test_0006A_Channel_Change_RB_MPEG4_MediumBitrate(self):
        '''{0}, on MPEG4 Medium Bitrate channel.'''
        services = [MSL_MASTER_SRV_31, MSL_MASTER_SRV_32]
        self.test_0006_Channel_Change_RB(services=services)
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0006_Channel_Change_RB)
    def test_0006B_Channel_Change_RB_MPEG2_HighBitrate(self):
        '''{0}, on MPEG2 High Bitrate channel.'''
        services = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12]
        self.test_0006_Channel_Change_RB(services=services)
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0007_Set_Get_Positions(self, service=None, rec_time_in_sec=5*60):
        '''
        Playback to, set position and get positions while playback
        '''

        rec_time_in_sec = self.get_parameter("rec_time_in_sec", rec_time_in_sec)
        service = self.get_parameter("service", service)

        MslSystem.SetActivityState("PVR")

        self.step("Make a 5min Recording", "Record is OK")
        record = self.service_recording("EventA", rec_time_in_sec, service=service)
        
        self.step("Start Playback", "Video OK")
        play = PlaybackConnection("EventA", service)
        play.Prepare()
        play.Run()
        postion_list = [ 50 , 90, 10, 0, 90 ]
        for position_precent in postion_list:
            position = (position_precent * rec_time_in_sec * 1000) / 100
            self.step("Set Position to %d%%[%d milisec]" % (position_precent, position), "Video OK")
            play.SetPosition( position)
            MslSystem.Wait(5)

        trickmodes = [0, 2000, 12000, 6000, -2000, -6000]
        for speed in trickmodes:
            play.SetPosition(0) # go to BOF
            self.step("Set Speed to %d" % speed, "Speed Changed")
            play.SetSpeed(speed)
            for position_precent in postion_list:
                position = (position_precent * rec_time_in_sec * 1000) / 100
                self.step("Set Position to %d%%[%d milisec]" % (position_precent, position), "Video OK")
                play.SetPosition( position)
                MslSystem.Wait(5)

        play.Stop()
        play.Destroy()
    
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0004_Simultaneous_Recordings(self, number_of_rec=2, time_in_sec=60, channels=[]):
        '''
        Start Simultaneous Recordings, and playback each one of them. 
        '''
        # TODO make it a class for doing 2SR and 5SR
        
        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("number_of_rec"):
            number_of_rec = self.get_parameter("number_of_rec")
        
        MslSystem.SetActivityState("PVR")                                              
        
        records = []
        if channels == []: #use default values
            channels = [MSL_MASTER_SRV_1, MSL_MASTER_SRV_2, MSL_MASTER_SRV_3, MSL_MASTER_SRV_4]
        for i in xrange(number_of_rec):
            self.step("Start Recording Event%d" % i)
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        self.step("Wait for %d secoands" % time_in_sec)
        MslSystem.Wait(time_in_sec)

        for i, record in enumerate(records):
            self.step("Stop Event%d Recording " % i)
            record.StopVFile("Event%d" % i)
            record.Stop()
            record.Destroy()
            
        for i in range(len(records)):
            self.step("Playback Event%d" % i)
            play = PlaybackConnection("Event%d" % i, channels[i])
            play.Prepare()
            play.Run()
            play.WaitForEOCI(time_in_sec + 15, "EOF")
            play.Stop()
            play.Destroy()
            
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0004_Simultaneous_Recordings)
    def test_0004A_Simultaneous_Recordings_2SR_MPEG4_MediumBitrate(self):
        '''{0}
        with MPEG4 and Medium Bitrate channels. '''
        channels = [MSL_MASTER_SRV_31, MSL_MASTER_SRV_32]
        self.test_0004_Simultaneous_Recordings(number_of_rec=2, time_in_sec=60, channels=channels)
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0004_Simultaneous_Recordings)
    def test_0004B_Simultaneous_Recordings_2SR_MPEG2_HighBitrate(self):
        '''{0} 
        with MPEG2 and High Bitrate channels. '''
        channels = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12]
        self.test_0004_Simultaneous_Recordings(number_of_rec=2, time_in_sec=60, channels=channels)
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0005_Append(self, service = None, wait_for_decoding=True, playbackClass=PlaybackConnection, target="GW", client="CL1"):
        '''
        2 partial recordings of the same event with a time interval between them
        
        |--Shrec1------------------------|
        |-/R1/---/SR1/------/R2/---/SR2/-|
        
        /R1/ - start record 1
        /SR1/ - stop record 1
        Here comes the part which doesn't appear in the Vfile
        /R2/ - start record 2
        /SR2/ - stop record 2
        '''
        
        if service is None: service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")
        rec = RecordConnection("rec1", service)
        rec.Prepare()
        rec.StartVFile("EventA")
        rec.Run()
        rec.StartDummyAssignments(delay=5000)
        MslSystem.Wait(20)
        rec.CancelDummyAssignments()

        rec.Stop()
        rec.Destroy()

        MslSystem.Wait(20)

        rec_append = RecordConnection("rec1", service, append_recording="EventA")
        rec_append.Prepare()
        rec_append.AppendVFile("EventA")
        rec_append.Run()
        MslSystem.Wait(20)
        rec_append.Stop()
        rec_append.Destroy()

        play = playbackClass("EventA", service, wait_for_decoding=wait_for_decoding, target=target, gateway=target, client=client)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(50, "EOF")
        play.Stop()
        play.Destroy()

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0005_Append_msm_indexer(self, service = None, wait_for_decoding=True, playbackClass=PlaybackConnection, target="GW", client="CL1"):
        '''
        2 partial recordings of the same event with a time interval between them
        
        |--Shrec1------------------------|
        |-/R1/---/SR1/------/R2/---/SR2/-|
        
        /R1/ - start record 1
        /SR1/ - stop record 1
        Here comes the part which doesn't appear in the Vfile
        /R2/ - start record 2
        /P1/  - start playblack
        /SR2/ - stop record 2
        /P1/ - stop playback
        '''
        
        if service is None: service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")
        self.step("Start record")
        rec = RecordConnection("rec1", service)
        rec.Prepare()
        rec.MSMinit()
        rec.StartVFile("EventA")
        rec.Run()
        rec.CreateDummyAssignmentHandle()
        rec.RegisterAssignCloseListener()
        rec.SetAssignment("assignA")
        rec.unimplemented()
        rec.setAssignmentsAtLastStart("theLastAssignmentA")
        rec.setDummyAssignmentCallback()
        #rec.SetNewAssignmentByPacket("AssignmentByPacket",1000)
        rec.CancelDummyAssignments()
        rec.isSameHandle()
        rec.GetLastStartPosition()
        rec.Stop()
        rec.Terminate()
        rec.Destroy()
        self.step("Finish record")

        MslSystem.Wait(20)
        self.step("Start append record")
        rec_append = RecordConnection("rec1", service, append_recording="EventA")
        rec_append.Prepare()
        rec_append.AppendVFile("EventA")
        rec_append.Run()
        rec_append.CreateDummyAssignmentHandle()
        rec_append.RegisterAssignCloseListener()
        rec_append.setAssignmentsAtLastStart("theLastAssignmentB")
        rec_append.GetLastStartPosition()
        rec_append.UnRegisterAssignCloseListener()

        self.step("Start playback")
        play = playbackClass("EventA", service, wait_for_decoding=wait_for_decoding, target=target, gateway=target, client=client)
        play.Prepare()
        play.Run()
        play.OpenIndexByMCMHandle()
        play.RegisterNewAssignmentStoredListener()
        play.RegisterAssignCloseListener()
        play.registerCacheWindowListener()

        self.step("Stop append record")
        rec_append.SetAssignment("assignB")
        MslSystem.Wait(4)
        rec_append.CloseIndex()
        rec_append.Stop()
        rec_append.Destroy()
        MslSystem.Wait(4) 
        
        play.GetCurrentAssignment()
        #play.GetLastAssignment()
        play.GetFirstAssignment()
        MslSystem.Wait(2)
        play.GetAssignmentByPacket()
        play.GetMCMHandleFromIndexHandle()
        play.GetAssignmentByLocatorByTime()
        MslSystem.Wait(2)
        play.CACHEGetLastAvailAssignDataByHandle()
        play.CACHEGetCurrentAssignDataByHandle()
        play.GetNextAssignmentsFromPacket()
        play.GetNextAssigFromPktOptTime()
        MslSystem.Wait(2)
        play.GetNextAssigAfterPktOptTime()
        play.GetPrevAssigFromPktOptTime()
        play.GetPreviousAssignmentsFromPacket()
        play.GetPrevAssigBeforePktOptTime()
        play.CACHEGetPrevAssignDataByHandle()
        play.CACHEGetAssignDataAtTime()
        play.UnRegisterNewAssignmentStoredListener()
        play.UnRegisterCacheWindowListener()
        MslSystem.Wait(5)
        play.WaitForEOCI(50, "EOF")
        self.step("Stop playback")
        play.CloseIndex()
        play.Stop()
        play.Destroy()
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0005_Append)
    def test_0005A_Append_MPEG4_MediumBitrate(self):
        '''{0} 
        with MPEG4 and Medium Bitrate channel. '''
        service = MSL_MASTER_SRV_31
        self.test_0005_Append(service=service)

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0005_Append)
    def test_0005B_Append_MPEG2_HighBitrate(self):
        '''{0} 
        with MPEG2 and High Bitrate channel. '''
        service = MSL_MASTER_SRV_11
        self.test_0005_Append(service=service)

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0005_Append)
    def test_0005C_Append_AudioOnly(self):
        '''{0} 
        with Audio Only channel. '''
        service = MSL_MASTER_SRV_146
        self.test_0005_Append(service=service, wait_for_decoding=False)

    ''' These tests are not currently in CI '''
    def test_06_trickmodes_back_recording(self):
        """ Background Recording """
        MslSystem.SetActivityState("PVR")
        bg_rec = BackgroundRecording(service=MSL_MASTER_SRV_1,event_duration_sec=30)
        bg_rec.start()
        try:
            play = PlaybackConnection("EventA", MSL_MASTER_SRV_1)
            play.Prepare()
            play.Run()
            MslSystem.Wait(5)
            play.SetSpeed(2000)
            play.SetSpeed(30000)
            MslSystem.Wait(3)
            play.SetSpeed(-30000)
            play.Stop()
            play.Destroy()
        finally:
            bg_rec.stop()

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0009_RecordingHolyVfile(self, service=None, playbackClass=PlaybackConnection, target="GW", client="CL1"):
        '''
        Test that vfile can be deleted and append
        and that GC is throwing the unneeded content.

        |--Shrec1-|-GC-|-----------------|
        |---A-----|           /----A-----|
               |----B-------|
                        |---C------------|
        '''
        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)

        MslSystem.SetActivityState("PVR")

        rec = RecordConnection("rec1", service)
        
        self.step("Start Recording Event A")
        rec.Prepare()
        rec.StartVFile("EventA")
        rec.Run()
        rec.StartDummyAssignments(delay=5000)

        MslSystem.Wait(20)
        self.step("Start Recording Event B")
        rec.StartVFile("EventB")
        self.step("Stop Recording Event A")
        rec.StopVFile("EventA")

        MslSystem.Wait(35)
        self.step("Start Recording Event C")
        rec.StartVFile("EventC")

        MslSystem.Wait(10)
        self.step("Stop Recording Event B")
        rec.StopVFile("EventB")

        MslSystem.Wait(30)
        self.step("Delete Event B Vfile ")
        rec.DeleteVFile("EventB")

        MslSystem.Wait(4)
        self.step("Append Event A") 
        rec.AppendVFile("EventA")
        MslSystem.Wait(15)
        #rec.StopVFile("EventA")
        
        rec.CancelDummyAssignments()
        #rec.StopVFile("EventC")
        rec.Stop()
        rec.Destroy()
        
        self.step("Playback Event A", "Video OK")
        play = playbackClass("EventA", service, target=target, gateway=target, client=client)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(125, "EOF")
        play.Stop()
        play.Destroy()

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0009_RecordingHolyVfile)
    def test_0009A_RecordingHolyVfile_MPEG4_MediumBitrate(self):
        '''{0} 
        with MPEG4 and Medium Bitrate channels. '''
        
        service = MSL_MASTER_SRV_31
        self.test_0009_RecordingHolyVfile(service=service)
    
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0009_RecordingHolyVfile)
    def test_0009B_RecordingHolyVfile_MPEG2_HighBitrate(self):
        '''{0} 
        with MPEG2 and High Bitrate channels. '''
        service = MSL_MASTER_SRV_11
        print service
        self.test_0009_RecordingHolyVfile(service=service)
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0012_TrickModes(self, service=None, wait_for_decoding=True):
        '''
        Check that trickmodes is working in all the supported speeds
        Wait for Edge Of Content Information (EOCI) EOF/BOF.
        '''
        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)

        MslSystem.SetActivityState("PVR")

        self.step("Make a 5min Recording", "Record is OK")
        self.service_recording("EventA", 5 * 60, service=service)

        self.step("Playback in all FF speeds")
        ff_speeds = [ 0, 500, 2000, 6000, 12000, 30000 ]
        play = PlaybackConnection("EventA", service=service, wait_for_decoding=wait_for_decoding)
        play.Prepare()
        play.Run()
        MslSystem.Wait(2)
        for speed in ff_speeds:
            self.step("Set Speed to %d" % speed)
            play.SetSpeed(speed)
            MslSystem.Wait(3)
        
        self.step("Wait for EOCI/EOF")
        play.WaitForEOCI(500, "EOF")
        
        self.step("Playback in all REW speeds")
        rw_speeds = [ -2000, -6000, -12000, -30000 ]
        for speed in rw_speeds:
            self.step("Set Speed to %d" % speed)
            play.SetSpeed(speed)
            MslSystem.Wait(3)

        self.step("Wait for EOCI/BOF")
        play.WaitForEOCI(500, "BOF")

        play.Stop()
        play.Destroy()
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0012_TrickModes)
    def test_0012A_TrickModes_MPEG4_MediumBitrate(self, service=None):
        '''{0} 
        with MPEG4 and Medium Bitrate channels. '''
        self.test_0012_TrickModes(service = MSL_MASTER_SRV_31)
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0012_TrickModes)
    def test_0012B_TrickModes_MPEG2_HighBitrate(self, service=None):
        '''{0} 
        with MPEG2 and High Bitrate channels. '''
        self.test_0012_TrickModes(service = MSL_MASTER_SRV_11)

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0012_TrickModes)
    def test_0012C_TrickModes_AudioOnly(self, service=None):
        '''{0} 
        with Audio Only channels. '''
        self.test_0012_TrickModes(service = MSL_MASTER_SRV_146, wait_for_decoding=False)
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0014_TrickPlay_Start_with_Speeds(self, service=None):
        '''
        Check that setting speed from beging of playback work on all speeds 
        Wait for Edge Of Content Information (EOCI) EOF.
        '''

        if service is None: service = MSL_MASTER_SRV_1        
        service = self.get_parameter("service", service)
        recording_time = self.get_parameter("recording_time", 60)

        MslSystem.SetActivityState("PVR")
      
        self.step("Make a 60min Recording", "Record is OK")
        self.service_recording("EventA", recording_time, service=service)
        speeds = [500, 2000, 6000, 12000, 30000]
        
        for speed in speeds:
            self.step("Start Playback in Speed %d" % speed)
            play = PlaybackConnection("EventA", MSL_MASTER_SRV_1, initial_speed = speed)
            play.Prepare()
            play.Run()

            self.step("Wait for EOCI/EOF")
            # 1000.0 / speed * record_time + 5 sec 
            # 1000.0 / 500 * 60 + 5 = 125 sec
            # 1000.0 is on purpse, for generateing double number, and that's way int() is used
            # to convert it back to uint32 for the call to C
            play.WaitForEOCI( int(1000.0 / speed * recording_time + 5), "EOF")
            play.Stop()
            play.Destroy()

    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0014_TrickPlay_Start_with_Speeds)
    def test_0014A_TrickPlay_Start_with_Speeds_MPEG4_MediumBitrate(self):
        '''{0} 
        with MPEG4 and Medium Bitrate channels. '''
        self.test_0014_TrickPlay_Start_with_Speeds(service = MSL_MASTER_SRV_31)
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0014_TrickPlay_Start_with_Speeds)    
    def test_0014B_TrickPlay_Start_with_Speeds_MPEG2_HighBitrate(self):
        '''{0} 
        with MPEG2 and High Bitrate channels. '''
        self.test_0014_TrickPlay_Start_with_Speeds(service = MSL_MASTER_SRV_11)
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0015_ChannelChange(self, services=None, timeout=0, iterations=600):
        '''
        Check that Channel Change is working for a long duration
        '''

        if services is None: services = [ MSL_MASTER_SRV_1, MSL_MASTER_SRV_2 ]
        services = self.get_parameter("services", services)
        timeout = self.get_parameter("timeout", timeout)
        self.step("Channel Change %d times every %dsecs" % (iterations, timeout))
        for i in range(iterations):

            try:
                live = LiveConnection("live%d" %i , services[i % 2])
                live.Prepare()
                live.Run()
                self.step("Live Viewing")
                MslSystem.Wait(timeout)
                live.Stop()
                live.Destroy()

            except Exception as ex:
                self.step("Failing in iteration=%d" % i)
                raise ex    
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0015_ChannelChange)    
    def test_0015A_600_ChannelChange_NoSleep_MPEG4_MediumBitrate(self):    
        '''{0} 
        600 times without "sleeping" between changes
        with MPEG4 and Medium Bitrate channels. '''
        services = [ MSL_MASTER_SRV_31, MSL_MASTER_SRV_32 ]
        self.test_0015_ChannelChange(timeout=0, services=services, iterations=600)
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0015_ChannelChange)    
    def test_0015B_600_ChannelChange_NoSleep_MPEG2_HighBitrate(self):    
        '''{0} 
        600 times without "sleeping" between changes
        with MPEG2 and High Bitrate channels. '''
        services = [ MSL_MASTER_SRV_11, MSL_MASTER_SRV_12 ]
        self.test_0015_ChannelChange(timeout=0, services=services, iterations=600)
    
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0015_ChannelChange)    
    def test_0015C_100_ChannelChange_10SecSleep_MPEG4_MediumBitrate(self):    
        '''{0} 
        100 times with 10 seconds between changes
        with MPEG4 and Medium Bitrate channels. '''
        services = [ MSL_MASTER_SRV_31, MSL_MASTER_SRV_32 ]
        self.test_0015_ChannelChange(timeout=10, services=services, iterations=100)
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0015_ChannelChange)    
    def test_0015D_100_ChannelChange_10SecSleep_MPEG2_HighBitrate(self):    
        '''{0} 
        100 times with 10 seconds between changes
        with MPEG2 and High Bitrate channels. '''
        services = [ MSL_MASTER_SRV_11, MSL_MASTER_SRV_12 ]
        self.test_0015_ChannelChange(timeout=10, services=services, iterations=100)
        
    
    #test 0016 is available (the original one is now attached to test 0015 as 0015C/D)
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    def test_0017_Playback_of_ongoing_recording(self, service=None):
        ''' Goal: test playback of an ongoing record '''
        if service is None: 
            service = MSL_MASTER_SRV_1
            
        self.step("Start Recording", "Record starts OK")
        rec1 = RecordConnection("rec1", service=service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()
        
        #let the record gain some "for" before the playback starts
        MslSystem.Wait(10)
        
        self.step("Start Playabck of ongoing Recording", "Video OK")
        play = PlaybackConnection("EventA", service)
        play.Prepare()
        play.Run()
        MslSystem.Wait(60)

        self.step("Stop Playabck And Recording")
        play.Stop()
        play.Destroy()
        rec1.Stop()
        rec1.Destroy()
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )    
    @extend_docstring(test_0017_Playback_of_ongoing_recording)    
    def test_0017A_Playback_of_ongoing_recording_MPEG4_MediumBitrate(self):
        '''{0} 
        with MPEG4 and Medium Bitrate channels. '''
        service = MSL_MASTER_SRV_31
        self.test_0017_Playback_of_ongoing_recording(service=service)
        
    @test_attributes(   
          implemented=True,
          projects='ALL', 
          CI=True
    )
    @extend_docstring(test_0017_Playback_of_ongoing_recording)        
    def test_0017B_Playback_of_ongoing_recording_MPEG2_HighBitrate(self):
        '''{0} 
        with MPEG2 and High Bitrate channels. '''
        service = MSL_MASTER_SRV_11
        self.test_0017_Playback_of_ongoing_recording(service=service)
