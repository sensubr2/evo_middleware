from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

class GWP_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\15_GWP_Tests"

    @test_attributes(implemented=True,
        projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1501_MSL_GWP_XSR(self, time_in_sec=60, number_of_rec=8):
        '''
        TODO: document
        '''
        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("number_of_rec"):
            number_of_rec = self.get_parameter("number_of_rec")

        MslSystem.SetActivityState("PVR")

        self.step("Make a 60sec Recording %dSR" % number_of_rec, "Record is OK")

        records = []
        channels = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12, MSL_MASTER_SRV_13, MSL_MASTER_SRV_14, MSL_MASTER_SRV_15, MSL_MASTER_SRV_16, MSL_MASTER_SRV_17, MSL_MASTER_SRV_18]
        for i in xrange(number_of_rec):
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        MslSystem.Wait(time_in_sec)

        for i, record in enumerate(records):
            record.StopVFile("Event%d" % i)
            record.Stop()
            record.Destroy()


        self.step("Playback all the Recording in Client1", "Video is OK")
        for i in range(len(records)):
            play = RemotePlaybackConnection("Event%d" % i, channels[i] ,client="CL1", cmd_id=0x1234)
            play.Prepare()
            play.Run()
            MslSystem.Wait(time_in_sec)
            play.Stop()
            play.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1502_MSL_GWP_XSR_Plus_Max_lives_diffChannels(self, time_in_sec=120, number_of_rec=8, num_of_clients=4):

        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("number_of_rec"):
            number_of_rec = self.get_parameter("number_of_rec")
        if self.get_parameter("num_of_clients"):
            number_of_rec = self.get_parameter("num_of_clients")
        
        MslSystem.SetActivityState("PVR")
        
        self.step("Start Recording %dSR" % number_of_rec, "Record is OK")

        records = []
        playbacks = []
        lives = []

        channels = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12, MSL_MASTER_SRV_13, MSL_MASTER_SRV_14, MSL_MASTER_SRV_15, MSL_MASTER_SRV_16, MSL_MASTER_SRV_17, MSL_MASTER_SRV_18]
        for i in xrange(number_of_rec):
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()            
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        MslSystem.Wait(20)

        cmd_id = 0x1234
        uri_tag = 0x1111
        for i in xrange(num_of_clients):
            self.step("Start Live on client %d" % (i+1),  "Video Running OK")
            live = RemoteLiveConnection("CL_live%d" % i, channels[i] ,client="CL%d" % (i+1), cmd_id=cmd_id, uri_tag=uri_tag)
            live.Prepare()
            cmd_id += 1
            uri_tag += 1
            live.Run()
            lives.append( live )
            
        MslSystem.Wait(time_in_sec)
        
        self.step("Stop all lives")
        for i, live in enumerate(lives):
            live.Stop()
            live.Destroy()
            
        self.step("Stop all recordings")
        for i, record in enumerate(records):
            record.Stop()
            record.Destroy()
          
    @test_attributes(implemented=True,
        projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1503_MSL_GWP_XSR_Plus_Max_lives_SameChannel(self, time_in_sec=120, number_of_rec=8, num_of_clients=4):

        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("number_of_rec"):
            number_of_rec = self.get_parameter("number_of_rec")
        if self.get_parameter("num_of_clients"):
            number_of_rec = self.get_parameter("num_of_clients")

        MslSystem.SetActivityState("PVR")

        self.step("Start Recording %dSR" % number_of_rec, "Record is OK")

        records = []
        playbacks = []
        lives = []

        channels = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12, MSL_MASTER_SRV_13, MSL_MASTER_SRV_14, MSL_MASTER_SRV_15, MSL_MASTER_SRV_16, MSL_MASTER_SRV_17, MSL_MASTER_SRV_18]
        for i in xrange(number_of_rec):
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        MslSystem.Wait(20)

        cmd_id = 0x1234
        uri_tag = 0x1111
        for i in xrange(num_of_clients):
            self.step("Start Live on client %d" % (i+1),  "Video Running OK")
            live = RemoteLiveConnection("CL_live%d" % i, channels[1] ,client="CL%d" % (i+1), cmd_id=cmd_id, uri_tag=uri_tag)
            live.Prepare()
            cmd_id += 1
            uri_tag += 1
            live.Run()
            lives.append( live )
            
        MslSystem.Wait(time_in_sec)
        
        self.step("Stop all lives")
        for i, live in enumerate(lives):
            live.Stop()
            live.Destroy()
            
        self.step("Stop all recordings")
        for i, record in enumerate(records):
            record.Stop()
            record.Destroy()
            
    @test_attributes(implemented=True,
        projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1504_MSL_GWP_XSR_Plus_Max_playbacks(self, time_in_sec=50, number_of_rec=8, num_of_clients=4):

        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("number_of_rec"):
            number_of_rec = self.get_parameter("number_of_rec")
        if self.get_parameter("num_of_clients"):
            number_of_rec = self.get_parameter("num_of_clients")

        MslSystem.SetActivityState("PVR")

        self.step("Start Recording %dSR" % number_of_rec, "Record is OK")

        records = []
        playbacks = []
        lives = []

        channels = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12, MSL_MASTER_SRV_13, MSL_MASTER_SRV_14, MSL_MASTER_SRV_15, MSL_MASTER_SRV_16, MSL_MASTER_SRV_17, MSL_MASTER_SRV_18]
        for i in xrange(number_of_rec):
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        MslSystem.Wait(300)

            
        cmd_id = 0x1234
        uri_tag = 0x1111
        for i in xrange(num_of_clients):
            self.step("Start Playback on client %d" % (i+1),  "Video Running OK")
            play = RemotePlaybackConnection("Event%d" % i, channels[i] ,client="CL%d" % (i+1), cmd_id=cmd_id, uri_tag=uri_tag)
            play.Prepare()
            cmd_id += 1
            uri_tag += 1
            play.Run()
            playbacks.append( play )

        MslSystem.Wait(time_in_sec)

        self.step("Start TM all playbacks")
        
        #speeds = [-1000, 2000, -2000, 6000, -6000, 12000, -12000, 30000, -30000]
        speeds = [-2000, 1000, 2000, -2000, 6000, -6000, 12000, -12000, 30000, -30000]
        for speed in speeds:
            self.step("Set Speed to %d for 20sec"% speed, "Speed changed and Video OK")
            for i, play in enumerate(playbacks):
                play.SetSpeed(speed)
            MslSystem.Wait(10)
            
       
        self.step("Stop all Playbacks")
        for i, play in enumerate(playbacks):
            play.Stop()
            play.Destroy()

        self.step("Stop all recordings")
        for i, record in enumerate(records):
            record.Stop()
            record.Destroy()
            
    @test_attributes(implemented=True,
        projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1505_MSL_GWP_XSR_Plus_Max_playbacks_same_rec(self, time_in_sec=50, number_of_rec=8, num_of_clients=4):

        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("number_of_rec"):
            number_of_rec = self.get_parameter("number_of_rec")
        if self.get_parameter("num_of_clients"):
            number_of_rec = self.get_parameter("num_of_clients")

        MslSystem.SetActivityState("PVR")
        self.step("Start Recording %dSR" % number_of_rec, "Record is OK")

        records = []
        playbacks = []
        lives = []

        channels = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12, MSL_MASTER_SRV_13, MSL_MASTER_SRV_14, MSL_MASTER_SRV_15, MSL_MASTER_SRV_16, MSL_MASTER_SRV_17, MSL_MASTER_SRV_18]
        for i in xrange(number_of_rec):
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        MslSystem.Wait(200)

            
        cmd_id = 0x1234
        uri_tag = 0x1111
        for i in xrange(num_of_clients):
            self.step("Start Playback on client %d" % (i+1),  "Video Running OK")
            play = RemotePlaybackConnection("Event1", channels[1] ,client="CL%d" % (i+1), cmd_id=cmd_id, uri_tag=uri_tag)
            play.Prepare()
            cmd_id += 1
            uri_tag += 1
            play.Run()
            playbacks.append( play )

        MslSystem.Wait(time_in_sec)

        self.step("Start TM all playbacks")
        
        #speeds = [-1000, 2000, -2000, 6000, -6000, 12000, -12000, 30000, -30000]
        speeds = [-2000, 1000, 2000, -2000, 6000, -6000, 12000, -12000, 30000, -30000]
        for speed in speeds:
            self.step("Set Speed to %d for 20sec"% speed, "Speed changed and Video OK")
            for i, play in enumerate(playbacks):
                play.SetSpeed(speed)
            MslSystem.Wait(10)
            
       
        self.step("Stop all Playbacks")
        for i, play in enumerate(playbacks):
            play.Stop()
            play.Destroy()

        self.step("Stop all recordings")
        for i, record in enumerate(records):
            record.Stop()
            record.Destroy()
            
    @test_attributes(implemented=True,
        projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1506_MSL_GWP_XSR_Plus_Max_playbacks_TM_with_pause(self, time_in_sec=50, number_of_rec=8, num_of_clients=4):

        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("number_of_rec"):
            number_of_rec = self.get_parameter("number_of_rec")
        if self.get_parameter("num_of_clients"):
            number_of_rec = self.get_parameter("num_of_clients")

        MslSystem.SetActivityState("PVR")
        self.step("Start Recording %dSR" % number_of_rec, "Record is OK")

        records = []
        playbacks = []
        lives = []

        channels = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12, MSL_MASTER_SRV_13, MSL_MASTER_SRV_14, MSL_MASTER_SRV_15, MSL_MASTER_SRV_16, MSL_MASTER_SRV_17, MSL_MASTER_SRV_18]
        for i in xrange(number_of_rec):
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        MslSystem.Wait(100)

            
        cmd_id = 0x1234
        uri_tag = 0x1111
        for i in xrange(num_of_clients):
            self.step("Start Playback on client %d" % (i+1),  "Video Running OK")
            play = RemotePlaybackConnection("Event1", channels[1] ,client="CL%d" % (i+1), cmd_id=cmd_id, uri_tag=uri_tag)
            play.Prepare()
            cmd_id += 1
            uri_tag += 1
            play.Run()
            playbacks.append( play )

        MslSystem.Wait(time_in_sec)

        self.step("Start TM all playbacks")
        
        #speeds = [-1000, 2000, -2000, 6000, -6000, 12000, -12000, 30000, -30000]
        speeds = [-2000, 0, 1000, 0, 2000, 0, -2000, 0, 6000, 0, -6000, 0, 12000, 0, -12000, 0, 30000, 0, -30000]
        for speed in speeds:
            self.step("Set Speed to %d for 20sec"% speed, "Speed changed and Video OK")
            for i, play in enumerate(playbacks):
                play.SetSpeed(speed)
            MslSystem.Wait(15)
            
       
        self.step("Stop all Playbacks")
        for i, play in enumerate(playbacks):
            play.Stop()
            play.Destroy()

        self.step("Stop all recordings")
        for i, record in enumerate(records):
            record.Stop()
            record.Destroy()
            
    @test_attributes(implemented=True,
        projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1507_MSL_GWP_XSR_with_Append_Plus_Max_playbacks_TM(self, time_in_sec=50, number_of_rec=8, num_of_clients=1):

        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("number_of_rec"):
            number_of_rec = self.get_parameter("number_of_rec")
        if self.get_parameter("num_of_clients"):
            number_of_rec = self.get_parameter("num_of_clients")
        
        MslSystem.SetActivityState("PVR")
        self.step("Start Recording %dSR" % number_of_rec, "Record is OK")

        records = []
        appendRecords = []
        playbacks = []
        lives = []

        channels = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12, MSL_MASTER_SRV_13, MSL_MASTER_SRV_14, MSL_MASTER_SRV_15, MSL_MASTER_SRV_16, MSL_MASTER_SRV_17, MSL_MASTER_SRV_18]
        for i in xrange(number_of_rec):
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        MslSystem.Wait(50)

        self.step("Stop all recordings")
        for i, record in enumerate(records):
            record.Stop()
            record.Destroy()
          
        MslSystem.Wait(10)
        
        self.step("Start Append recordings")
        for i, rec_append in enumerate(records):
            rec_append = RecordConnection("rec%d" % i, channels[i], append_recording="Event%d" % i)
            rec_append.Prepare()
            rec_append.AppendVFile("Event%d" % i)
            rec_append.Run()
            appendRecords.append( rec_append )
            
        MslSystem.Wait(20)
        
        cmd_id = 0x1234
        uri_tag = 0x1111
        for i in xrange(num_of_clients):
            self.step("Start Playback on client %d" % (i+1),  "Video Running OK")
            play = RemotePlaybackConnection("Event1", channels[1] ,client="CL%d" % (i+1), cmd_id=cmd_id, uri_tag=uri_tag)
            play.Prepare()
            cmd_id += 1
            uri_tag += 1
            play.Run()
            playbacks.append( play )

        MslSystem.Wait(time_in_sec)

        self.step("Start TM all playbacks")
        
        #speeds = [-1000, 2000, -2000, 6000, -6000, 12000, -12000, 30000, -30000]
        speeds = [-2000, 0, 1000, 0, 2000, 0, -2000]
        for speed in speeds:
            self.step("Set Speed to %d for 20sec"% speed, "Speed changed and Video OK")
            for i, play in enumerate(playbacks):
                play.SetSpeed(speed)
            MslSystem.Wait(20)
            
       
        self.step("Stop all Playbacks")
        for i, play in enumerate(playbacks):
            play.Stop()
            play.Destroy()

        self.step("Stop all recordings")
        for i, rec_append in enumerate(appendRecords):
            rec_append.Stop()
            rec_append.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1508_XSR_MaxClients_Live_Plus_PIP(self, time_in_sec=120, number_of_rec=8, num_of_clients=4):

        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("number_of_rec"):
            number_of_rec = self.get_parameter("number_of_rec")
        if self.get_parameter("num_of_clients"):
            number_of_rec = self.get_parameter("num_of_clients")
        
        MslSystem.SetActivityState("PVR")
        
        self.step("Start Recording %dSR" % number_of_rec, "Record is OK")

        records = []
        playbacks = []
        lives = []

        channels = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12, MSL_MASTER_SRV_13, MSL_MASTER_SRV_14, MSL_MASTER_SRV_15, MSL_MASTER_SRV_16, MSL_MASTER_SRV_17, MSL_MASTER_SRV_18]
        for i in xrange(number_of_rec):
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()            
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        MslSystem.Wait(20)

        cmd_id = 0x1234
        uri_tag = 0x1111
        for i in xrange(num_of_clients):
            self.step("Start Live on client %d" % (i+1),  "Video Running OK")
            live = RemoteLiveConnection("CL_live%d" % i, channels[i] ,client="CL%d" % (i+1), cmd_id=cmd_id, uri_tag=uri_tag)
            live.Prepare()
            cmd_id += 1
            uri_tag += 1
            live.Run()
            lives.append( live )

            
            self.step("Start PiP Live on client %d" % (i+1),  "Video Running OK")
            pip = RemoteLiveConnection("pip_%d" % i, channels[i+3] ,client="CL%d" % (i+1), cmd_id=cmd_id, uri_tag=uri_tag, display_target="PIP")
            pip.Prepare()
            cmd_id += 1
            uri_tag += 1
            pip.Run()
            lives.append( pip )

        MslSystem.Wait(time_in_sec)
        
        self.step("Stop all lives")
        for i, live in enumerate(lives):
            live.Stop()
            live.Destroy()
            
        self.step("Stop all recordings")
        for i, record in enumerate(records):
            record.Stop()
            record.Destroy()
