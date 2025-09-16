from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

class WP571_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\WP571"

    @test_attributes(implemented=True,
        projects='UPC_GW;SKYD;BSKYB'
    )
    def test_MSL_WP571_001_1(self ,service=None,duration=30, time_from_live=1.5):
        """Perform playback of clear mpeg2 content close to recording position 1.5 sec"""
        if not service: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")
        self.step("Start Recording", "Recording OK")
        record = RecordConnection("rec1", service)

        # Update to move the StartVFile before the call to Run
        record.Prepare()
        record.StartVFile("EventA")
        record.Run()
        self.step("Wait %0.2f secs" % duration)
        MslSystem.Wait(time_from_live)

        self.step("Start playback on current Recording", "EOCI not Arriving")
        playback = PlaybackConnection("EventA", service)
        playback.Prepare()
        playback.Run()

        playback.CheckEOCINotArriving(duration)

        record.StopVFile("EventA")
        record.Stop()
        record.Destroy()
        playback.Stop()
        playback.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_GW;SKYD;BSKYB'
    )
    def test_MSL_WP571_001_1a(self, services=None, duration=120, time_from_live=1.5):
        """ Perform playback of clear mpeg2 content close to
            recording position 1.5 sec with BG Recording """
        if not services: services = [ MSL_MASTER_SRV_1, MSL_MASTER_SRV_2 ]
        MslSystem.SetActivityState("PVR")
        self.step("Start Background Recording", "Recording OK")
        record = RecordConnection("BG_Rec1", services[0])
        record.Prepare()
        record.StartVFile("BG_Event")
        record.Run()

        self.test_MSL_WP571_001_1(services[1],duration, time_from_live)

        self.step("Stop Background Recording", "Recording OK")
        record.StopVFile("BG_Event")
        record.Stop()
        record.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_GW;SKYD;BSKYB'
    )
    def test_MSL_WP571_001_1b(self):
        """ Perform playback of clear mpeg2 content close
            to recording position 4 sec with BG recording """
        self.test_MSL_WP571_001_1a(time_from_live=4)

    @test_attributes(implemented=True,
        projects='UPC_GW;SKYD;BSKYB'
    )
    def test_MSL_WP571_001_2(self):
        """ Perform playback of clear mpeg2 content close to recording position 3 sec """
        self.test_MSL_WP571_001_1(time_from_live=3)

    @test_attributes(implemented=True,
        projects='UPC_GW;SKYD;BSKYB'
    )
    def test_MSL_WP571_001_3(self):
        """ Perform playback of clear mpeg2 content close to recording position 5 sec """
        self.test_MSL_WP571_001_1(time_from_live=5)

    @test_attributes(implemented=True,
        projects='UPC_GW;SKYD;BSKYB'
    )
    def test_MSL_WP571_002(self):
        """Perform playback of scrambled mpeg2 content close to recording position 4 sec"""
        self.test_MSL_WP571_001_1(service=MSL_MASTER_SRV_4, time_from_live=4)

    @test_attributes(implemented=True,
        projects='UPC_GW;SKYD;BSKYB'
    )
    def test_MSL_WP571_002_1(self):
        """Perform playback of scrambled mpeg2 content close to recording position 1.5 sec"""
        self.test_MSL_WP571_001_1(service=MSL_MASTER_SRV_4, time_from_live=1.5)
