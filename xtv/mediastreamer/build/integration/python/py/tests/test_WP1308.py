from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

class WP1308_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\03_WP1308_RB_On_Client"
    
    @test_attributes(implemented=True,
          projects='UPC_IPCLIENT;COGECO_IPCLIENT;',
    )
    def test_HN_VER_0301_PlaybackWhileRecording(self, service=None):
        '''
        Check that Network Playback can happen while recording
        '''

        if service is None: service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.step("Start Recording", "Record starts OK")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(30)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        self.step("Stop Recording", "Record stops OK")
        rec1.Stop()
        rec1.Destroy()
        
        self.step("Wait for EOCI/EOF", "EOCI arrives")
        play.WaitForEOCI(35, "EOF")

        play.Stop()
        play.Destroy()


    @test_attributes(implemented=True,
          projects='UPC_IPCLIENT;COGECO_IPCLIENT;',
    )
    def test_HN_VER_0302_PlaybackNearLive(self, service=None, time_from_live=1):
        '''
        Check that Network Playback can happen while playing near live
        '''

        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        time_from_live = self.get_parameter("time_from_live", time_from_live)

        MslSystem.SetActivityState("PVR")

        self.step("Start Recording", "Record starts OK")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(time_from_live)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        MslSystem.Wait(25)

        self.step("Stop Recording", "Record stops OK")
        rec1.Stop()
        rec1.Destroy()
        
        self.step("Wait for EOCI/EOF", "EOCI arrives")
        play.WaitForEOCI(time_from_live + 5, "EOF")

        play.Stop()
        play.Destroy()

    
    @test_attributes(implemented=True,
          projects='UPC_IPCLIENT;COGECO_IPCLIENT;',
    )
    def test_HN_VER_0303_PlaybackNearLive_4sec(self, service=None, time_from_live=4):
        '''
        Check that Network Playback can happen while playing near live
        '''
        
        self.test_HN_VER_0302_PlaybackNearLive(service=service, time_from_live=time_from_live)


    @test_attributes(implemented=True,
          projects='UPC_IPCLIENT;COGECO_IPCLIENT;',
    )
    def test_HN_VER_0304_TrickModesWhileRecording(self, service=None):
        '''
        Check that Network Tricknmodes work on ongoing Recording
        and Touch EOF 4 times in the process.
        '''

        if service is None: service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.step("Start Recording", "Record starts OK")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(30)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        for i in range(4):
            self.step("Set Speed to 2000")
            play.SetSpeed(2000)

            if i == 0: 
                timeout = 90 # in first loop we have 30sec of recording to wait for
            else: 
                timeout = 15 # now we have only 5 of recording
            self.step("Wait for EOCI/EOF for %dsec" % timeout, "EOCI arrives")
            play.WaitForEOCI(timeout, "EOF")
            play.SetSpeed(0)
            MslSystem.Wait(5)
    
        self.step("Stop Recording", "Record stops OK")
        rec1.Stop()
        rec1.Destroy()
        
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_IPCLIENT;COGECO_IPCLIENT;',
    )
    def test_HN_VER_0305_TrickModesWhileRecording_BOF(self, service=None):
        '''
        Check that Network Tricknmodes work on ongoing Recording
        and Touch BOF 4 times
        '''

        if service is None: service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.step("Start Recording", "Record starts OK")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(30)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        self.step("Set Speed to 2000")
        play.SetSpeed(2000)
        self.step("Wait for EOCI/EOF", "EOCI arrives")
        play.WaitForEOCI(70, "EOF")
        play.SetSpeed(0)
        MslSystem.Wait(5)

        self.step("Set Speed to -2000")
        play.SetSpeed(-2000)
        self.step("Wait for EOCI/BOF", "EOCI arrives")
        play.WaitForEOCI(70, "BOF")
        play.SetSpeed(0)
        MslSystem.Wait(5)

        self.step("Set Speed to 6000")
        play.SetSpeed(6000)
        MslSystem.Wait(5)
        self.step("Set Speed to -2000")
        play.SetSpeed(-2000)
        self.step("Wait for EOCI/BOF", "EOCI arrives")
        play.WaitForEOCI(40, "BOF")

        self.step("Set Speed to 6000")
        play.SetSpeed(6000)
        MslSystem.Wait(5)
        self.step("Set Speed to -6000")
        play.SetSpeed(-6000)
        self.step("Wait for EOCI/BOF", "EOCI arrives")
        play.WaitForEOCI(40, "BOF")

        self.step("Stop Recording", "Record stops OK")
        rec1.Stop()
        rec1.Destroy()
        
        self.step("Stop Playback", "Playback Stops")
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_IPCLIENT;COGECO_IPCLIENT;',
    )
    def test_HN_VER_0306_TrickModesWhileRecording_EOF(self, service=None):
        '''
        Check that Network Tricknmodes work on ongoing Recording
        and Touch EOF 4 times
        '''

        if service is None: service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.step("Start Recording", "Record starts OK")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(30)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        speeds = [ 2000, 6000, 2000, 12000 ]
        for speed in speeds:
            self.step("Set Speed to %d" % speed)
            play.SetSpeed(speed)

            if speed == 2000:
                timeout = 90 # in first loop we have 30sec of recording to wait for
            else:
                timeout = 15 # now we have only 5 of recording
            self.step("Wait for EOCI/EOF for %dsec" % timeout, "EOCI arrives")
            play.WaitForEOCI(timeout, "EOF")
            play.SetSpeed(0)
            MslSystem.Wait(5)
    
        self.step("Stop Recording", "Record stops OK")
        rec1.Stop()
        rec1.Destroy()
        
        self.step("Stop Playback", "Playback Stops")
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_IPCLIENT;COGECO_IPCLIENT;',
    )
    def test_HN_VER_0350_CQ1093704(self, service=None):
        '''
        Reproducing CQ1093704

        1. tune to clear channel
        2. press pause
        3. wait 3 minure
        back to live
        4. play the RB with speed X-2 till BOF
        5. play the RB with speed X2 till EOF
        6. press pause key
        '''

        if service is None: service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
                                     cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        self.step("Start RB Recording", "Record starts OK")
        rb_rec = RecordConnection("rb_rec", service)
        rb_rec.Prepare()
        rb_rec.StartVFile("RB")
        rb_rec.Run()

        self.step("Live Pause")
        play = RemotePlaybackConnection("RB", client="CL1", service=service, initial_speed=0, 
            initial_position=(MSM_REF_POINT_VSTART, rb_rec.GetVFileEnd().offset ),
            cmd_id=0x0001, uri_tag=0x1112)
        play.PrepareSwitch(old_connection=live1)
        play.Run()
        MslSystem.Wait(30)
        
        self.step("Back to Live")
        live1 = RemoteLiveConnection("CL1_Live2", client="CL1", service=service, cmd_id=0x0001, uri_tag=0x1113)
        live1.PrepareSwitch(old_connection=play)
        live1.Run()
                      
        self.step("Rewind -2000 into RB")
        play = RemotePlaybackConnection("RB", client="CL1", service=service, initial_speed=-2000, 
            initial_position=(MSM_REF_POINT_VSTART, rb_rec.GetVFileEnd().offset ),
            cmd_id=0x0001, uri_tag=0x1114)
        play.PrepareSwitch(old_connection=live1)
        play.Run()
        play.WaitForEOCI(3 * 60 + 10, "BOF")

        self.step("FF 2000 till EOF")        
        play.SetSpeed(2000)
        play.WaitForEOCI(3 * 60 + 2 * 60, "EOF") 
         
        self.step("Back to Live")
        live1 = RemoteLiveConnection("CL1_Live3", client="CL1", service=service, cmd_id=0x0001, uri_tag=0x1115)
        live1.PrepareSwitch(old_connection=play)
        live1.Run()

        
        self.step("Live Pause")
        play = RemotePlaybackConnection("RB", client="CL1", service=service, initial_speed=0, 
            initial_position=(MSM_REF_POINT_VSTART, rb_rec.GetVFileEnd().offset ),
            cmd_id=0x0001, uri_tag=0x1116)
        play.PrepareSwitch(old_connection=live1)
        play.Run()
        MslSystem.Wait(60)

        play.Stop()
        play.Destroy()
        rb_rec.Stop()
        rb_rec.Destroy()
    
    def test_RB_TrickModes_Stress(self, services=None, seed=1):
        '''
            Test Trickmodes and Catch-up-to live on ongoing recording for 1 hour
        '''

        def calc_timeout(speed, size_in_ms):
            '''
                calculate the time to wait for EOF on an ongoing recording
            '''
            if size_in_ms < 1: return 0
            timout_until_now = float(size_in_ms) / float(speed) * 1000
            return timout_until_now + (calc_timeout(speed, timout_until_now))
        
        import time
        import random

        if services is None:
            services = {
                1: MSL_MASTER_SRV_2,
                0: MSL_MASTER_SRV_1,
                3: MSL_MASTER_SRV_4,
                2: MSL_MASTER_SRV_3,
            }
        
        total_duration = 60 * 60 # one hour
        trickmode_duration = 5 * 60 # 5min        
        
        if MslSystem.UnitTest:
            total_duration = 0.10
            trickmode_duration = 0.005
        
        MslSystem.SetActivityState("PVR")

        random.seed(seed)
        self.step("seed=%d"% seed)

        ff_speeds = [ 2000, 6000, 12000, 30000 ]
        rew_speeds = [ -2000, -6000, -12000, -30000]
        pause_times = [ 1, 5, 10, 30] # secs
        tolerence_time = 10 # secs
        starttime = time.time()
        uri_tag = 0x0001
        start = True
        old_live = None 
        live = None
        index = 0 
        while time.time() - starttime < total_duration:
            service = services[(index % 4)] 
            index += 1
            self.step("Start Live on Client1", "Video is OK")
            live = RemoteLiveConnection("live%x" % uri_tag, service=service, client="CL1",
                                     uri_tag=uri_tag)
            uri_tag += 1

            # optimized channel change if not the first time
            if start:
                start = False
                live.Prepare()
            else:
                live.PrepareSwitch(old_connection=old_live)
            live.Run()
            MslSystem.Wait(10)

            self.step("Start RB Recording", "Record starts OK")
            rb_rec = RecordConnection("rb_rec%x" % uri_tag, service)
            rb_rec.Prepare()
            rb_rec.StartVFile("RB")
            rb_rec.Run()
            MslSystem.Wait(10)
    
            trickmode_starttime = time.time()
    
            while time.time() - trickmode_starttime < trickmode_duration:
                pause_first = random.choice([ True, False ])    
                rewind_first = random.choice([ True, False ])

                if pause_first:
                    self.step("Live Pasue")
                    play = RemotePlaybackConnection("RB", client="CL1", service=service, initial_speed=0,
                        initial_position=(MSM_REF_POINT_VSTART, rb_rec.GetVFileEnd().offset ),
                        uri_tag=uri_tag)
                    uri_tag += 1
                    play.PrepareSwitch(old_connection=live)
                    play.Run()

                    pause_time = random.choice(pause_times)
                    self.step("Wait for %dsec" % pause_time)
                    MslSystem.Wait(pause_time)
    
                    if rewind_first:
                        speed = random.choice(rew_speeds)
                        self.step("Rewind at speed %d" % speed)
                        play.SetSpeed(speed)
                        # (VFile Size - Pause time) / speed + tolerence
                        timeout = int(( rb_rec.GetVFileEnd().offset / 1000.0 - pause_time ) / ( abs(speed)/1000.0 ) + tolerence_time)
                        self.step("Wait %dsec for EOCI/BOF" % timeout)
                        play.WaitForEOCI(timeout, "BOF")
                    else: 
                        pass # fall-throw to start in FF
                else:
                    speed = random.choice(rew_speeds)
                    self.step("Start in Rewind in speed %d" % speed)
                    play = RemotePlaybackConnection("RB", client="CL1", service=service, initial_speed=speed,
                        initial_position=(MSM_REF_POINT_VSTART, rb_rec.GetVFileEnd().offset ),
                        uri_tag=uri_tag)
                    uri_tag += 1
                    play.PrepareSwitch(old_connection=live)
                    play.Run()

                    # (VFile Size / speed) + tolerence
                    timeout = int(( rb_rec.GetVFileEnd().offset / 1000.0 ) / ( abs(speed)/1000.0 ) + tolerence_time)
                    self.step("Wait %dsec for EOCI/BOF" % timeout)
                    play.WaitForEOCI(timeout, "BOF")
    
                speed = random.choice(ff_speeds)
                self.step("FF at speed %d" % speed)
                play.SetSpeed(speed)

                timeout = int(calc_timeout(speed, rb_rec.GetVFileEnd().offset - play.GetPosition()) + tolerence_time)
                self.step("Wait for EOCI/EOF")
                play.WaitForEOCI(timeout, "EOF")                
                self.step("Catch Up to Live")
                live = RemoteLiveConnection("live%x" % uri_tag, client="CL1", service=service, uri_tag=uri_tag)
                uri_tag += 1
                live.PrepareSwitch(old_connection=play)
                live.Run()
                

                live_time = random.choice(pause_times)
                self.step("Wait for %dsec" % live_time)
                MslSystem.Wait(live_time)

            old_live = live
            rb_rec.Stop()
            rb_rec.Destroy()

        live.Stop()
        live.Destroy()
