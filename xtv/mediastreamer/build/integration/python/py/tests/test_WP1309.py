from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

import logging
logger = logging.getLogger("MSL")

class WP1309_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\\WP1309_FastZapping"

    @test_attributes(implemented=True,
          projects='UPC_GW',
    )
    def test_FZ_0101_LiveViewing(self, service=None, time_in_sec=5):
        """ Simple Live Viewing with FastZapping connection in the background for 5 secs """

        time_in_sec = self.get_parameter("time_in_sec", time_in_sec)
        service = self.get_parameter("service", service)
        if service is None: service = MSL_MASTER_SRV_1

        self.step("Start Live Viewing", "Video OK")
        live1 = LiveConnection("live1", service)
        live1.Prepare()
        live1.Run()
        self.step("Start FastZapping Live Connection", "Connection Running")

        fz_live1 = LiveConnection("fz_live1", MSL_MASTER_SRV_2, display_target="FASTZAPPING")
        fz_live1.Prepare()
        fz_live1.Run()

        MslSystem.Wait(time_in_sec)
        self.step("Do Fast Zapping ", "Video Changes")        
        live1.FastZapping(fz_live1)
        MslSystem.Wait(time_in_sec)

        self.step("Stop Live Viewing", "Video Stops")
        live1.Stop()
        live1.Destroy()

        self.step("Stop FastZapping Live", "Connection Stops")
        fz_live1.Stop()
        fz_live1.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_GW',
    )
    def test_FZ_0102_ChannelChange(self, services=None, time_in_sec=5, iterations=30):
        """ Simple Channel Change with FastZapping 30 times"""

        time_in_sec = self.get_parameter("time_in_sec", time_in_sec)
        services = self.get_parameter("services", services)
        if services is None: 
            services = [MSL_MASTER_SRV_1, MSL_MASTER_SRV_2, MSL_MASTER_SRV_3, MSL_MASTER_SRV_4]

        self.step("Start Live Viewing", "Video OK")
        live = LiveConnection("live1", services[0])
        live.Prepare()
        live.Run()
        
        for i in range(iterations):
            
            self.step("Start FastZapping Live Connection (%d) " % i, "Connection Running")
            i = i % 4
            fz_live = LiveConnection("fz_live%d" % i, services[i], display_target="FASTZAPPING")
            fz_live.Prepare()
            fz_live.Run()

            MslSystem.Wait(time_in_sec)
            self.step("Do Fast Zapping Switch", "Video Changes")        
            live.FastZapping(fz_live)

            self.step("Stop Background Live", "Connection Stops")
            live.Stop()
            live.Destroy()

            live = fz_live

        self.step("Stop Live Viewing", "Video Stops")
        live.Stop()
        live.Destroy()


    def test_FZ_0201_B2B_ChannelChange(self, services=None, time_in_sec=10, iterations=30):

        time_in_sec = self.get_parameter("time_in_sec", time_in_sec)
        services = self.get_parameter("services", services)
        if services is None: 
            services = [MSL_MASTER_SRV_11, MSL_MASTER_SRV_12, MSL_MASTER_SRV_13, MSL_MASTER_SRV_14, MSL_MASTER_SRV_15, MSL_MASTER_SRV_16, MSL_MASTER_SRV_17, MSL_MASTER_SRV_18]    

        cmd_ids = [0x1234, 0x5678]
        old_live = RemoteLiveConnection("Live0", services[0], client="CL1",
                                        cmd_id=cmd_ids[0], uri_tag=0x3333)

        old_live.Prepare()
        old_live.Run()
        fz_live = RemoteLiveConnection("fz", services[1], client="CL1",
                                        cmd_id=cmd_ids[1], uri_tag=0x5555,  display_target="FASTZAPPING")

        fz_live.Prepare()
        fz_live.Run()

        MslSystem.Wait(time_in_sec)

        uri_tag = 0x4444
        live = None
        for i in range(2, iterations):

            self.step("Do Fast Zapping Switch", "Video Changes")        
            old_live.FastZapping(fz_live)

            self.step("Optimized Channel Change in the background", "Video OK")
            uri_tag += 1
            service = services[i % len(services)]
            live = RemoteLiveConnection("Live%d" % i, service, client="CL1",
                                        cmd_id=cmd_ids[i%2], uri_tag=uri_tag,  display_target="FASTZAPPING")
            live.PrepareSwitch(old_connection=old_live)
            del old_live
            live.Run()

            MslSystem.Wait(time_in_sec)
            old_live = fz_live
            fz_live = live

        old_live.Stop()
        old_live.Destroy()
        live.Stop()
        live.Destroy()

