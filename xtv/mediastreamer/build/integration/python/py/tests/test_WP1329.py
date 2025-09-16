from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes


class WP1329_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\02_WP1329_Trickmodes_On_Client"

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    def test_HN_VER_0201_basic_setspeed(self, service=None):
        '''
            based on  wp1329_basic_setspeed.lrs
        '''
        if service is None:
            service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="1min_Event", time_in_sec=60, service=service)
        play = RemotePlaybackConnection("1min_Event", service, client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        MslSystem.Wait(15)
        play.SetSpeed(2000)
        MslSystem.Wait(5)
        play.SetSpeed(1000)
        MslSystem.Wait(5)
        play.SetSpeed(-2000)
        MslSystem.Wait(5)
        play.SetSpeed(1000)
        MslSystem.Wait(40)

        play.Stop()
        play.Destroy()

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0201_basic_setspeed)
    def test_HN_VER_0201_basic_setspeed_MPEG4(self, service=None):
        '''{0}
        on MPEG4 Medium Bitrate channel'''
        self.test_HN_VER_0201_basic_setspeed(service=MSL_MASTER_SRV_31)

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    def test_HN_VER_0202_basic_eoci(self, service=None):
        ''' based on wp1329_basic_eoci.lrs '''
        if service is None:
            service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="1min_Event", time_in_sec=60, service=service)
        self.step("Start Playback of 1min event")
        play = RemotePlaybackConnection("1min_Event", service, client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        self.step("Wait for EOF", "EOF arrives")
        play.WaitForEOCI(70, "EOF")
        self.step("Rewind -2000 and Wait for BOF", "BOF arrives")
        play.SetSpeed(-2000)
        play.WaitForEOCI(40, "BOF")
        self.step("Play in normal speed and Wait EOF", "EOF arrives")
        play.SetSpeed(1000)
        play.WaitForEOCI(70, "EOF")

        play.Stop()
        play.Destroy()

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0202_basic_eoci)
    def test_HN_VER_0202_basic_eoci_MPEG4(self):
        '''{0}
        on MPEG4 Medium Bitrate channel'''
        self.test_HN_VER_0202_basic_eoci(service=MSL_MASTER_SRV_31)

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    def test_HN_VER_0203_smooth(self, service=None):
        ''' based on wp1329_smooth.lrs '''

        if service is None:
            service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="1min_Event", time_in_sec=60, service=service)
        play = RemotePlaybackConnection("1min_Event", service, client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        MslSystem.Wait(5)
        play.SetSpeed(2000)
        MslSystem.Wait(5)
        play.SetSpeed(1000)
        MslSystem.Wait(5)
        play.SetSpeed(500)
        MslSystem.Wait(5)
        play.SetSpeed(1000)
        MslSystem.Wait(5)

        play.Stop()
        play.Destroy()

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0203_smooth)
    def test_HN_VER_0203_smooth_MPEG4(self, service=None):
        '''{0}
        on MPEG4 Medium Bitrate channel'''
        self.test_HN_VER_0203_smooth(service=MSL_MASTER_SRV_31)
        
    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    def test_HN_VER_0204_i_frame(self, service=None):
        """ basesd on wp1329_i-frame.lrs """
        if service is None:
            service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="1min_Event", time_in_sec=60, service=service)
        play = RemotePlaybackConnection("1min_Event", service, client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        MslSystem.Wait(5)

        speeds = [6000, -2000, 6000, -6000, 12000, -12000, 30000, -30000, 1000]
        for speed in speeds:
            self.step("Set Speed to %d for 5sec" % speed, "Speed changed and Video OK")
            play.SetSpeed(speed)
            MslSystem.Wait(5)

        play.Stop()
        play.Destroy()
    
    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0204_i_frame)
    def test_HN_VER_0204_i_frame_MPEG4(self, service=None):
        '''{0}
        on MPEG4 Medium Bitrate channel'''
        self.test_HN_VER_0204_i_frame(service=MSL_MASTER_SRV_31)

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    def test_HN_VER_0205_pause(self, service=None):
        """ based on wp1329_pause.lrs """

        if service is None:
            service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="1min_Event", time_in_sec=60, service=service)
        play = RemotePlaybackConnection("1min_Event", service, client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        MslSystem.Wait(5)

        speeds = [0, 1000, 0, 1000]
        for speed in speeds:
            self.step("Set Speed to %d for 5sec" % speed, "Speed changed and Video OK")
            play.SetSpeed(speed)
            MslSystem.Wait(5)

        play.Stop()
        play.Destroy()

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0205_pause)
    def test_HN_VER_0205_pause_MPEG4(self, service=None):
        '''{0}
        on MPEG4 Medium Bitrate channel'''
        self.test_HN_VER_0205_pause(service=MSL_MASTER_SRV_31)
        
    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    def test_HN_VER_0206_setpos(self, service=None, wait_for_decoding=True):
        """  based on wp1329_setpos.lrs """
        if service is None:
            service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="1min_Event", time_in_sec=60, service=service)
        self.step("Start Playback of 1min event")
        play = RemotePlaybackConnection("1min_Event", service, client="CL1", cmd_id=0x1234, wait_for_decoding=wait_for_decoding)
        play.Prepare()
        play.Run()

        MslSystem.Wait(5)
        self.step("Set Position to BOF")
        play.SetPosition(0)
        MslSystem.Wait(5)

        self.step("Set Position to 5sec from BOF")
        play.SetPosition(5000)
        MslSystem.Wait(5)

        self.step("Set Position to BOF")
        play.SetPosition(0)
        MslSystem.Wait(5)

        self.step("Set Position to 0sec from current")
        play.SetPosition(0, relative_to=MSM_REF_POINT_CURRENT)
        MslSystem.Wait(5)

        self.step("Set Position to -5sec from current")
        play.SetPosition(-5000, relative_to=MSM_REF_POINT_CURRENT)
        MslSystem.Wait(5)

        self.step("Set Position to 5sec from current")
        play.SetPosition(5000, relative_to=MSM_REF_POINT_CURRENT)
        MslSystem.Wait(5)

        play.Stop()
        play.Destroy()

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0206_setpos)
    def test_HN_VER_0206_setpos_MPEG4(self, service=None):
        '''{0}
            on MPEG4 Medium Bitrate channel'''
        self.test_HN_VER_0206_setpos(service=MSL_MASTER_SRV_31)
        
    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0206_setpos)
    def test_HN_VER_0206_setpos_AudioOnly(self, service=None):
        '''{0}
            with Audio Only.
        '''
        service = MSL_MASTER_SRV_146
        self.test_HN_VER_0206_setpos(service=service, wait_for_decoding=False)

        
    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    def test_HN_VER_0207_eoci_fakerb(self, service=None):
        """ based on wp1329_eoci_fakerb.lrs """
        if service is None:
            service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="1min_Event", time_in_sec=60, service=service)
        self.step("Start Playback of 1min Event")
        play = RemotePlaybackConnection("1min_Event", service, client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        self.step("Wait for EOF")
        play.WaitForEOCI(70, "EOF")

        self.step("Set Speed to 0 and then to 1000")
        play.SetSpeed(0)
        play.SetSpeed(1000)

        self.step("Wait for EOF again")
        play.WaitForEOCI(5, "EOF")

        self.step("Set Speed to -2000")
        play.SetSpeed(-2000)

        self.step("Wait for BOF")
        play.WaitForEOCI(40, "BOF")

        self.step("Set Speed to -2000")
        play.SetSpeed(0)
        play.SetSpeed(-2000)

        self.step("Wait for BOF again")

        play.WaitForEOCI(5, "BOF")
        play.Stop()
        play.Destroy()

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0207_eoci_fakerb)
    def test_HN_VER_0207_eoci_fakerb_MPEG4(self, service=None):
        '''{0}
            on MPEG4 Medium Bitrate channel'''
        self.test_HN_VER_0207_eoci_fakerb(service=MSL_MASTER_SRV_31)
        
    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    def test_HN_VER_0208_advanced_eoci(self, service=None, wait_for_decoding=True):
        ''' based on wp1329_basic_eoci.lrs '''
        if service is None:
            service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="1min_Event", time_in_sec=60, service=service)
        self.step("Start Playback of 1min event")
        play = RemotePlaybackConnection("1min_Event", service, client="CL1", cmd_id=0x1234, wait_for_decoding=wait_for_decoding)
        play.Prepare()
        play.Run()
        speeds = [2000, -2000, 6000, -6000, 12000, -12000, 30000, -30000, 1000]
        for speed in speeds:
            self.step("Set Speed to %d until EOCI" % speed, "Speed changed and Video OK")
            play.SetSpeed(speed)
            play.WaitForEOCI(70, "EOF" if speed > 0 else "BOF")

        play.Stop()
        play.Destroy()

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0208_advanced_eoci)
    def test_HN_VER_0208_advanced_eoci_MPEG4(self, service=None):
        '''{0}
            on MPEG4 Medium Bitrate channel'''
        self.test_HN_VER_0208_advanced_eoci(service=MSL_MASTER_SRV_31)
        
    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=True
    )
    @extend_docstring(test_HN_VER_0208_advanced_eoci)
    def test_HN_VER_0208_advanced_eoci_AudioOnly(self, service=None):
        '''{0}
            with Audio Only. 
        '''
        service = MSL_MASTER_SRV_146
        self.test_HN_VER_0208_advanced_eoci(service=service, wait_for_decoding=False)


class WP1329_CQ_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\02_WP1329_Trickmodes_On_Client"

    @test_attributes(
        implemented=True,
        projects='UPC_IPCLIENT;COGECO_IPCLIENT',
        CI=False
    )
    def test_HN_VER_0260_MSCQ1064930_cant_resume_play_near_EOF(self, service=None):

        if service is None:
            service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="1minEvent", time_in_sec=60, service=service)
        self.step("Start Playback of 1min Event")
        play = RemotePlaybackConnection("1minEvent", service, client="CL1", cmd_id=0x1234, uri_tag=0x0001)
        play.Prepare()
        play.Run()

        MslSystem.Wait(5)
        play.SetSpeed(30000)
        MslSystem.Wait(18)
        play.SetSpeed(1000)

        MslSystem.Wait(60)

        play.Stop()
        play.Destroy()
