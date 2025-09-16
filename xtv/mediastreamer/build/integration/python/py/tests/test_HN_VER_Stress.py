from connections import *
from connections.playback import BackgroundPositionGetter
from server import *
from nose.plugins.attrib import attr as test_attributes
from tests.test_WP1305 import WP1305_Tests
from tests.test_WP1365 import WP1365_Tests

HOUR = 60 * 60

class HN_VER_SND_Tests(MslTestCase):
    def __init__(self, *args, **kwargs):
        self.copy_method(WP1305_Tests,
            "test_HN_VER_0110_MSL_Live_TwoClients_GW_DifferentChannels", HN_VER_SND_Tests)
        self.copy_method(WP1305_Tests,
            "test_HN_VER_0101_MSL_Live_OneClient", HN_VER_SND_Tests)
        self.copy_method(WP1365_Tests,
            "test_03_Multiple_Live_Switches", HN_VER_SND_Tests)
        super(HN_VER_SND_Tests, self).__init__(*args, **kwargs)

    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\12_Stress_Durability"

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC;COGECO_GW;COGECO_IPC',
    )
    def test_HN_VER_1201_MSL_LongLive(self, time_in_sec=5*HOUR, service=None):
        '''
            live on one client for 5hours
        '''
        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("service"):
            service = self.get_parameter("service")

        self.test_HN_VER_0101_MSL_Live_OneClient(time_in_sec=time_in_sec, service=service)

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC;COGECO_GW;COGECO_IPC',
    )
    def test_HN_VER_1202_MSL_LongLive_GW_2Clients(self, time_in_sec=5*HOUR, services=None):
        '''
            live on different channel on 2 client and GW for 5 hours
        '''
        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("services"):
            services = self.get_parameter("services")
        self.test_HN_VER_0110_MSL_Live_TwoClients_GW_DifferentChannels(time_in_sec=time_in_sec, services=services)

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC;COGECO_GW;COGECO_IPC',
    )
    def test_HN_VER_1203_MSL_MultipleChannelChange(self, time_in_sec=5, iterations=100):
        '''
            100 channel changes for 5sec each.
        '''

        if self.get_parameter("time_in_sec"):
            time_in_sec = self.get_parameter("time_in_sec")
        if self.get_parameter("iterations"):
            iterations = self.get_parameter("iterations")
        self.test_03_Multiple_Live_Switches(time_in_sec=time_in_sec, iterations=iterations)

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC;COGECO_GW;COGECO_IPC',
    )
    def test_HN_VER_1204_MSL_Long_Playback(self, service=None, iterations=4):
        '''
            record a 3 hours event, and play it four times
        '''
        if self.get_parameter("iterations"):
            iterations = self.get_parameter("iterations")
        if self.get_parameter("service"):
            service = self.get_parameter("service")

        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")
        self.service_recording("3hrEvent", time_in_sec=3*HOUR, service=service)

        for i in range(iterations):
            play = RemotePlaybackConnection("3hrEvent", service,
                    client="CL1", cmd_id=0x1234, uri_tag=i)

            play.Prepare()
            play.Run()
            play.WaitForEOCI(3*HOUR + 30, "EOF")
            play.Stop()
            play.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC;COGECO_GW;COGECO_IPC',
    )
    def test_HN_VER_1206_MSL_PlaybackStress(self, service=None,
        rec_time_in_sec=30, iterations=100):
        '''
            Record 30 seconds and  play that content to EOF for 100.
        '''

        if self.get_parameter("iterations"):
            iterations = self.get_parameter("iterations")
        if self.get_parameter("service"):
            service = self.get_parameter("service")
        if self.get_parameter("rec_time_in_sec"):
            rec_time_in_sec = self.get_parameter("rec_time_in_sec")

        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")

        uri_tag = 0x0000
        for i in range(iterations):
            self.service_recording("30secEvent%d" % i, time_in_sec=rec_time_in_sec, service=service)

            uri_tag += 1
            play = RemotePlaybackConnection("30secEvent%d" % i, service,
                    client="CL1", cmd_id=0x1234, uri_tag=uri_tag)

            play.Prepare()
            play.Run()
            play.WaitForEOCI(rec_time_in_sec + 5, "EOF")
            play.Stop()
            play.Destroy()


    def test_HN_VER_1207_MSL_TrickModeStress(self, service=None,
        rec_time_in_sec=10*60, iteration_duration=1*HOUR, seed=1 ):
        '''
        Playback a 10min event for 1 hour in all Trickmodes 
        '''
        import random
        import time

        if self.get_parameter("rec_time_in_sec"):
            rec_time_in_sec = self.get_parameter("rec_time_in_sec")
        if self.get_parameter("service"):
            service = self.get_parameter("service")
        if self.get_parameter("iteration_duration"):
            iteration_duration = self.get_parameter("iteration_duration")

        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")
        self.service_recording("30minEvent", time_in_sec=rec_time_in_sec, service=service)

        play = RemotePlaybackConnection("30minEvent", service,
                    client="CL1", cmd_id=0x1234, uri_tag=0x0001)

        play.Prepare()
        play.Run()
        positioner = BackgroundPositionGetter(play)
        positioner.start()
        starttime = time.time()
        random.seed(seed)
        self.step("seed=%d"% seed)
        if MslSystem.UnitTest: iteration_duration = 0.5

        while time.time() - starttime < iteration_duration:
            ff_speed = [0, 500, 2000, 4000, 6000, 12000, 30000]
            rw_speed = [-2000, -4000, -6000, -12000, -30000]
            possible_times = [ 10, 30, 60, 120, 500 ]
            
            speed = random.choice(ff_speed)
            self.step("Change speed to %d" % speed)
            play.SetSpeed(speed)

            delay = random.choice(possible_times)
            self.step("Wait for %dsec" % delay)
            MslSystem.Wait(delay)

            speed = random.choice(rw_speed)
            self.step("Change speed to %d" % speed)
            play.SetSpeed(speed)

            delay = random.choice(possible_times)
            self.step("Wait for %dsec" % delay)
            MslSystem.Wait(delay)

        play.Stop()
        play.Destroy()
        
        positioner.stop()



