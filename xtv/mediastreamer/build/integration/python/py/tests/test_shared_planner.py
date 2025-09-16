
from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

class SharedPlanner_Tests(MslTestCase):

    def test_0001_Playback(self, service=None, time_in_sec=30):
        '''
        Playback of content from another shared planner box
        '''
        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        recording_time = self.get_parameter("recording_time", 60)

        MslSystem.SetActivityState("PVR")

        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", recording_time, service=service)

        self.step("Start Playback", "Video OK")
        play = SharedPlannerPlaybackConnection("EventA", service ,client="CL1")
        play.Run()
        MslSystem.Wait(time_in_sec)
        play.Stop()
        play.Destroy()

    def test_0002_WaitForEoci(self, service=None, time_in_sec=30):
        '''
        Playback of content from another shared planner box, and wait for the EOCI/EOF
        '''
        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        recording_time = self.get_parameter("recording_time", 60)

        MslSystem.SetActivityState("PVR")

        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", recording_time, service=service)

        self.step("Start Playback", "Video OK")
        play = SharedPlannerPlaybackConnection("EventA", service ,client="CL1")
        play.Run()
        
        self.step("Wait for EOCI/EOF")
        play.WaitForEOCI(65, "EOF")
        play.Stop()
        play.Destroy()

    def test_0003_Trickmodes(self, service=None, time_in_sec=30):
        '''
        Check that trickmodes on shared planner playback
        is working in all the supported speeds
        Wait for Edge Of Content Information (EOCI) EOF/BOF.
        '''

        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        
        MslSystem.SetActivityState("PVR")

        self.step("Make a 5min Recording", "Record is OK")
        self.service_recording("EventA", 5 * 60, service=service)

        self.step("Playback in all FF speeds")
        ff_speeds = [ 500, 2000, 6000, 12000, 30000 ]
        play = SharedPlannerPlaybackConnection("EventA", service ,client="CL1")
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
	
    def test_0004_WaitForBoci(self, service=None, time_in_sec=30):
	'''
        Playback of content from another shared planner box, rewind and wait for the EOCI/BOF
        '''
        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        recording_time = self.get_parameter("recording_time", 60)

        MslSystem.SetActivityState("PVR")

        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", recording_time, service=service)

        self.step("Start Playback", "Video OK")
        play = SharedPlannerPlaybackConnection("EventA", service ,client="CL1")
        play.Run()
        MslSystem.Wait(10)

        self.step("Playback in -2000 speeds")
        sp = -2000
        play.SetSpeed(sp)
        MslSystem.Wait(10)				
        
        self.step("Wait for EOCI/BOF")
        play.WaitForEOCI(500, "BOF")
        play.Stop()
        play.Destroy()
		
    def test_0005_SetPositions(self, service=None, time_in_sec=30):
        '''
        Check that set positions are working in 
        shared planner connection
        '''
        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        recording_time = self.get_parameter("recording_time", 20)

        MslSystem.SetActivityState("PVR")


        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", recording_time, service=service)

        self.step("Start Playback", "Video OK")
        play = SharedPlannerPlaybackConnection("EventA", service ,client="CL1")
        play.Run()
        MslSystem.Wait(10)


        self.step("Set positions to beginning of the playback")
        play.SetPosition(0,MSM_REF_POINT_VSTART)
        MslSystem.Wait(15)

        # In order to check that setPosition has worked we should receive the Edge Of Content event
        # The recording lasts 20 seconds.  We have played 15 and now we wait for the EOF event with 
        # a 10sec timeout that assures we will receive it
        self.step("Wait for the reception of first EOF")
        play.WaitForEOCI(10, "EOF")

        self.step("Set positions to 10 seconds from beginning of the playback")
        play.SetPosition(10000,MSM_REF_POINT_VSTART)
        MslSystem.Wait(5)

        self.step("Wait for the reception of second EOF")
        play.WaitForEOCI(10, "EOF")
        
        self.step("Set positions to beginning of the playback")
        play.SetPosition(0,MSM_REF_POINT_VSTART)
        MslSystem.Wait(15)

        self.step("Wait for the reception of third EOF")
        play.WaitForEOCI(10, "EOF")

        self.step("Set positions to 5 seconds from the end of the playback")
        play.SetPosition(-5000,MSM_REF_POINT_VEND)
        MslSystem.Wait(4)

        self.step("Wait for the reception of last EOF")
        play.WaitForEOCI(10, "EOF")

        play.Stop()
        play.Destroy()


    def test_0006_PlaybackGCRecording(self, service=None):
        '''
        Make a recording with a GC hole in the SP server and play it in the SP client box

        |--Shrec1-------------------------------------------------------------------|
        |-/R1/****/SR1/--------------------------------------------/R1.1/***/SR1.1/-|
        |---------/R2/*************************/SR2/--------------------------------|
		|---------------------------------/R3/********************/SR3/-------------|

        /R1/    - start record 1
		/R2/    - start record 2
        /SR1/   - stop record 1
		/R3/    - start record 3
		/SR2/   - stop record 2

		DELETE RECORD2 - will generate a GC hole in the shrec 

		/R1.1/  - append record 1
		/SR3/   - stop record 3
		/SR1.1/ - stop appending record

        '''
        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)

        MslSystem.SetActivityState("PVR")

        self.step("Make GC recoding")
        self.gc_recording("EventA", service=service)

        self.step("Start Playback", "Video OK")
        play = SharedPlannerPlaybackConnection("EventA", service ,client="CL1")
        play.Run()

        self.step("Wait for the reception of EOF")
        play.WaitForEOCI(180, "EOF")

        play.Stop()
        play.Destroy()


    def gc_recording(self, event_name="EventA", service=None):
        '''
		Make a recording with a gc hole. 
        It returns a reference to the recording object

		|--Shrec1-------------------------------------------------------------------|
        |-/R1/****/SR1/--------------------------------------------/R1.1/***/SR1.1/-|
        |---------/R2/*************************/SR2/--------------------------------|
        |---------------------------------/R3/********************/SR3/-------------|

        /R1/    - start record 1
        /R2/    - start record 2
        /SR1/   - stop record 1
        /R3/    - start record 3
        /SR2/   - stop record 2

        DELETE RECORD2 - will generate a GC hole in the shrec 

        /R1.1/  - append record 1
        /SR3/   - stop record 3
        /SR1.1/ - stop appending record
		   
		:param service: the service number to record from
        '''
        from connections import RecordConnection

        if service is None: service = MSL_MASTER_SRV_1

        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()

        self.step("Start first VFile")
        rec1.StartVFile(event_name)                  #Start the first VFile
        rec1.Run()                                 #Run the recording (shrec)
        rec1.StartDummyAssignments(delay=5000)
        MslSystem.Wait(20)

        self.step("Start second VFile")
        rec1.StartVFile("EventSecond")                  #Start the second VFile  

        self.step("Stop first VFile")
        rec1.StopVFile(event_name)                   #Stop first VFile
        MslSystem.Wait(35)

        self.step("Start third VFile")
        rec1.StartVFile("EventThird")                  #Start the third VFile
        MslSystem.Wait(10)

        self.step("Stop second VFile")
        rec1.StopVFile("EventSecond")                   #Stop second VFile
        MslSystem.Wait(30)

        self.step("Delete second VFile")
        rec1.DeleteVFile("EventSecond")                 #Delete second recoding will cause a GC hole in shrec
        MslSystem.Wait(2)

        self.step("Stop third VFile")
        rec1.StopVFile("EventThird")                   #Stop third VFile
        MslSystem.Wait(2)
        MslSystem.Wait(2)

        self.step("Append to the first VFile")
        rec1.AppendVFile(event_name)                 #Append recording to an existing VFile
        MslSystem.Wait(15)

        self.step("Stop recording")
        rec1.CancelDummyAssignments()
        rec1.Stop()                               #Stop recording seems to stop the existing active VFiles
        rec1.Destroy()

        return rec1
