from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

import logging
logger = logging.getLogger("MSL")

class WP1311_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\\WP1311_PictueInPicture(PiP)"

    @test_attributes(implemented=True,
          projects='UPC_GW',
    )
    def test_PIP_0101_LiveViewing(self, service=None, time_in_sec=30):
        """ Simple Live Viewing with PiP Live for 30 secs """

        time_in_sec = self.get_parameter("time_in_sec", time_in_sec)
        service = self.get_parameter("service", service)
        if service is None: service = MSL_MASTER_SRV_1

        self.step("Start Live Viewing", "Video OK")
        live1 = LiveConnection("live1", service)
        live1.Prepare()
        live1.Run()
        self.step("Start PiP Live Connection", "Video OK")

        pip_live1 = LiveConnection("pip_live1", MSL_MASTER_SRV_2, display_target="PIP")
        pip_live1.Prepare()
        pip_live1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop Live Viewing", "Video Stops")
        live1.Stop()
        live1.Destroy()

        self.step("Stop PiP Live", "Video Stops")
        pip_live1.Stop()
        pip_live1.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_GW',
    )
    def test_PIP_B2B_0102_LiveViewing(self, service=None, time_in_sec=30):
        """ Simple Live Viewing with PiP Live for 30 secs """

        time_in_sec = self.get_parameter("time_in_sec", time_in_sec)
        service = self.get_parameter("service", service)
        if service is None: service = MSL_MASTER_SRV_1

        self.step("Start Live Viewing", "Video OK")
        live1 = RemoteLiveConnection("live1", service, cmd_id=0x1234)
        live1.Prepare()
        live1.Run()
        self.step("Start PiP Live Connection", "Video OK")

        pip_live1 = RemoteLiveConnection("pip_live1",MSL_MASTER_SRV_2, cmd_id=0x5678, display_target="PIP")
        pip_live1.Prepare()
        pip_live1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop Live Viewing", "Video Stops")
        live1.Stop()
        live1.Destroy()

        self.step("Stop PiP Live", "Video Stops")
        pip_live1.Stop()
        pip_live1.Destroy()


