from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes
from tests.test_LegacyATP import LegacyATP_Tests

class WP1301_Tests(MslTestCase):
    def __init__(self, *args, **kwargs):
        self.copy_method(LegacyATP_Tests,
            "test_0005_Append", WP1301_Tests)
        self.copy_method(LegacyATP_Tests,
            "test_0009_RecordingHolyVfile", WP1301_Tests)
        super(WP1301_Tests, self).__init__(*args, **kwargs)

    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\00_WP1301_Playback_On_Client"

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_0001_MSL_Playback_OneClient(self, time_in_sec=60, service=None, wait_for_decoding=True):
        if service is None: service = MSL_MASTER_SRV_1
        
        MslSystem.SetActivityState("PVR")

        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234, wait_for_decoding=wait_for_decoding)
        play.Prepare()
        play.Run()
        MslSystem.Wait(time_in_sec)
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_IPC',
    )
    
    @extend_docstring(test_HN_VER_0001_MSL_Playback_OneClient)
    def test_HN_VER_0001A_MSL_Playback_OneClient_MPEG2_HighBitrate(self):
        '''{0}
        on MPEG2 High Bitrate channel'''
        service = MSL_MASTER_SRV_11
        self.test_HN_VER_0001_MSL_Playback_OneClient(service=service)
    
    @extend_docstring(test_HN_VER_0001_MSL_Playback_OneClient)
    def test_HN_VER_0001B_MSL_Playback_OneClient_MPEG4_MediumBitrate(self):
        '''{0}
        on MPEG4 Medium Bitrate channel'''
        service = MSL_MASTER_SRV_31
        self.test_HN_VER_0001_MSL_Playback_OneClient(service=service)

    @extend_docstring(test_HN_VER_0001_MSL_Playback_OneClient)
    def test_HN_VER_0001C_MSL_Playback_OneClient_AudioOnly(self):
        '''{0}
        on MPEG4 Medium Bitrate channel'''
        service = MSL_MASTER_SRV_146
        self.test_HN_VER_0001_MSL_Playback_OneClient(service=service, wait_for_decoding=False)
        
    def test_HN_VER_0002_MSL_Playback_OneClient_Gateway_Same_Content(self, time_in_sec=60, service=None):
        
        if service is None: service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.step("Make a Recording", "Record is OK")
        self.service_recording("EventA", time_in_sec, service=service)

        self.step("Playback the recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", MSL_MASTER_SRV_1 ,client="CL1", cmd_id=132)
        play.Prepare()

        self.step("Playback the recording in Gateway", "Video is OK")
        play_gw = PlaybackConnection("EventA", MSL_MASTER_SRV_1)
        play_gw.Prepare()

        play_gw.Run()
        play.Run()

        MslSystem.Wait(time_in_sec)

        play.Stop()
        play_gw.Stop()

        play.Destroy()
        play_gw.Destroy()


    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_0003_MSL_Playback_OneClient_AudioOnly(self, time_in_sec=60, service=None):
        if service is None: service = MSL_MASTER_SRV_17
        self.test_HN_VER_0001_MSL_Playback_OneClient(time_in_sec, service)

    @extend_docstring(LegacyATP_Tests.test_0005_Append)
    def test_HN_VER_0005_Append(self,service = None, wait_for_decoding=True):
        '''{0}
        on Home Network Client.
        '''
        self.test_0005_Append(service, wait_for_decoding=wait_for_decoding, playbackClass=RemotePlaybackConnection)  
    @extend_docstring(test_HN_VER_0005_Append)
    def test_HN_VER_0005A_Append_MPEG4_MediumBitrate(self):
        '''{0}
        with MPEG4 and Medium Bitrate channel. '''
        service = MSL_MASTER_SRV_31
        self.test_HN_VER_0005_Append(service=service)

    @extend_docstring(test_HN_VER_0005_Append)
    def test_HN_VER_0005B_Append_MPEG2_HighBitrate(self):
        '''{0}
        with MPEG2 and High Bitrate channel. '''
        service = MSL_MASTER_SRV_11
        self.test_HN_VER_0005_Append(service=service)

    @extend_docstring(test_HN_VER_0005_Append)
    def test_HN_VER_0005C_Append_AudioOnly(self):
        '''{0}
        with Audio Only channel. '''
        service = MSL_MASTER_SRV_146
        self.test_HN_VER_0005_Append(service=service, wait_for_decoding=False)

    @extend_docstring(LegacyATP_Tests.test_0009_RecordingHolyVfile)
    def test_HN_VER_0009_RecordingHolyVfile(self, service=None):
        '''{0}
        on Home Network Client
        '''
        self.test_0009_RecordingHolyVfile(service=service, playbackClass=RemotePlaybackConnection)

    @extend_docstring(test_HN_VER_0009_RecordingHolyVfile)
    def test_HN_VER_0009A_RecordingHolyVfile_MPEG4_MediumBitrate(self):
        '''{0}
        with MPEG4 and Medium Bitrate channels. '''

        service = MSL_MASTER_SRV_31
        self.test_HN_VER_0009_RecordingHolyVfile(service=service)


    @extend_docstring(test_HN_VER_0009_RecordingHolyVfile)
    def test_HN_VER_0009B_RecordingHolyVfile_MPEG2_HighBitrate(self):
        '''{0}
        with MPEG2 and High Bitrate channels. '''
        service = MSL_MASTER_SRV_11
        print service
        self.test_HN_VER_0009_RecordingHolyVfile(service=service)

