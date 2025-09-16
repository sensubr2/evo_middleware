from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

import logging
logger = logging.getLogger("MSL")

#TODO: audio only test, when we'll add 2 radio channel to all the config files

class WP1365_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\05_WP1365_Transitions_Optimization"

    @test_attributes(implemented=True,
          projects='UPC_IPC',
    )
    def test_HN_VER_0501_Play_Switch(self):
        
        MslSystem.SetActivityState("PVR")

        self.service_recording(event_name="EventA")
        self.service_recording(event_name="EventB")

        playback1 = RemotePlaybackConnection("EventA" ,client="CL1",
                                       cmd_id=0x1234, uri_tag=0x1111)

        playback2 = RemotePlaybackConnection("EventB" ,client="CL1",
                                           cmd_id=0x1234, uri_tag=0x2222)

        playback1.Prepare()
        playback1.Run()

        playback2.PrepareSwitch(old_connection=playback1)
        playback2.Run()

        playback2.Stop()
        playback2.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_02_Live_Switch(self):

        live1 = RemoteLiveConnection("Live1", MSL_MASTER_SRV_1, client="CL1",
                                        cmd_id=0x1234, uri_tag=0x3333)

        live2 = RemoteLiveConnection("Live2", MSL_MASTER_SRV_2, client="CL1",
                                        cmd_id=0x1234, uri_tag=0x4444)

        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        live2.PrepareSwitch(old_connection=live1)
        live2.Run()
        MslSystem.Wait(5)
        
        live2.Stop()
        live2.Destroy()


    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_03_Multiple_Live_Switches(self, time_in_sec=5, iterations=10, services=None):

        if services is None:
            services = {
                1: MSL_MASTER_SRV_2,
                0: MSL_MASTER_SRV_1,
                3: MSL_MASTER_SRV_4,
                2: MSL_MASTER_SRV_3,
            }
        old_live = RemoteLiveConnection("Live0", services[0], client="CL1",
                                        cmd_id=0x1234, uri_tag=0x3333)

        old_live.Prepare()
        old_live.Run()
        MslSystem.Wait(5)

        uri_tag = 0x3333
        index = 0
        live = None
        for i in xrange(iterations):
            index = i + 1
            uri_tag += 1
            service = services[(index % 4)]
            live = RemoteLiveConnection("Live%d" % index, service, client="CL1",
                                        cmd_id=0x1234, uri_tag=uri_tag)
            self.step("Channel Change", "Video OK")

            live.PrepareSwitch(old_connection=old_live)
            del old_live
            live.Run()
            MslSystem.Wait(time_in_sec)
            old_live = live
        live.Stop()
        live.Destroy()

    def test_03_Channel_Change_RB_Rewind(self, time_in_sec=5, iterations=30, services=None):
        if services is None:
            services = {
                1: MSL_MASTER_SRV_2,
                0: MSL_MASTER_SRV_1,
                3: MSL_MASTER_SRV_4,
                2: MSL_MASTER_SRV_3,
            }

        MslSystem.SetActivityState("PVR")

        old_live = RemoteLiveConnection("Live0", services[0], client="CL1",
                                        cmd_id=0x1234, uri_tag=0x3333)

        old_live.Prepare()
        old_live.Run()

        rec = RecordConnection("rec0", service = services[0])
        rec.Prepare()
        rec.StartVFile("GatewayRB")
        rec.Run()

        MslSystem.Wait(5)

        uri_tag = 0x3333
        index = 0
        live = None
        playback = None
        for i in xrange(iterations):
            index = i + 1
            uri_tag += 1
            
            self.step("Stop RB")
            rec.Stop()
            rec.Destroy()

            service = services[(index % 4)]
            live = RemoteLiveConnection("Live%d" % index, service, client="CL1",
                                        cmd_id=0x1234, uri_tag=uri_tag)
            self.step("Channel Change", "Video OK")
            live.PrepareSwitch(old_connection=old_live)
            
            del old_live
            
            live.Run()
            MslSystem.Wait(time_in_sec)
            rec = RecordConnection("rec%d" %index, service = service)
            rec.Prepare()
            rec.StartVFile("GatewayRB")
            rec.Run()
            '''
            MslSystem.Wait(time_in_sec)
            self.step("Start RB playback", "Video OK")
            uri_tag += 1
            playback = RemotePlaybackConnection("GatewayRB" ,service,client="CL1", 
                cmd_id=0x1234, uri_tag=uri_tag)
            playback.PrepareSwitch(old_connection=live)
            playback.Run()
            '''
            old_live = live
        old_live.Stop()
        old_live.Destroy()
        #playback.Stop()
        #playback.Destroy()

    def test_03_Recording_get_current(self, time_in_sec=5, iterations=50, services=None):
        if services is None:
            services = {
                1: MSL_MASTER_SRV_2,
                0: MSL_MASTER_SRV_1,
                3: MSL_MASTER_SRV_4,
                2: MSL_MASTER_SRV_3,
            }

        MslSystem.SetActivityState("PVR")

        old_live = RemoteLiveConnection("Live0", service=services[0], client="CL1",
                                        cmd_id=0x1234, uri_tag=0x3333)

        old_live.Prepare()
        old_live.Run()
        MslSystem.Wait(5)

        rec = RecordConnection("rec0", service = services[0])
        rec.Prepare()
        rec.StartVFile("GatewayRB")
        rec.Run()
        
        self.step("Check POINT_POSITION")
        position = rec.GetVFileEnd()
        logger.fatal("pos=%s" % str(position.offset))

        MslSystem.Wait(time_in_sec)

        MslSystem.Wait(5)

        uri_tag = 0x3333
        index = 0
        live = None
        playback = None
        for i in xrange(iterations):
            index = i + 1
            uri_tag += 1

            self.step("Stop RB")
            rec.Stop()
            rec.Destroy()

            service = services[(index % 4)]
            live = RemoteLiveConnection("Live%d" % index, service, client="CL1",
                                        cmd_id=0x1234, uri_tag=uri_tag)
            self.step("Channel Change", "Video OK")
            live.PrepareSwitch(old_connection=old_live)

            del old_live

            live.Run()
            MslSystem.Wait(time_in_sec)
            rec = RecordConnection("rec%d" %index, service = service)
            rec.Prepare()
            rec.StartVFile("GatewayRB")
            rec.Run()
            
            self.step("Check POINT_POSITION")
            position = rec.GetVFileEnd()
            logger.fatal("pos=%s" % str(position.offset))
            MslSystem.Wait(time_in_sec)

            old_live = live
        old_live.Stop()
        old_live.Destroy()
            
    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_04_RB_LivePause_MSCQ1076139(self, time_in_sec=5, iterations=10):
        '''
        This test attempts to reproduce MSCQ1076139. Scenario should be done on HD channels.
        |---(L1_GW)--(R1_GW)--(L1_CL)--(L2_CL)--(R2)--(LP2)--(P2)---|
        '''
        MslSystem.SetActivityState("PVR")

        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start Live Gateway", "Video OK")
        live_gw = LiveConnection("live1", service = channels[0])
        live_gw.Run()
        MslSystem.Wait(10)

        self.step("Start RB on Gateway", "Record starts OK")
        rec_gw = RecordConnection("rec1", service = channels[0])
        rec_gw.StartVFile("GatewayRB")
        rec_gw.Run()

        MslSystem.Wait(30)

        # cmd_id must be unique and identified with each client.
        # uri_tag must be different for every new connection.

        self.step("Start Live on Client1", "Video OK")
        live1_ipc = RemoteLiveConnection("Live1", service=channels[0], client="CL1",
            cmd_id=0x1234, uri_tag=0x3333)

        live2_ipc = RemoteLiveConnection("Live2", service=channels[1], client="CL1",
            cmd_id=0x1234, uri_tag=0x4444)

        live1_ipc.Prepare()
        live1_ipc.Run()

        MslSystem.Wait(40)

        self.step("Channel Change on Client1", "Video OK")
        live2_ipc.PrepareSwitch(old_connection=live1_ipc)
        live2_ipc.Run()
        MslSystem.Wait(10)

        self.step("Start RB for Client1", "Record starts OK")
        rec_ipc = RecordConnection("rec2", service = channels[1])
        rec_ipc.StartVFile("Client1RB")
        rec_ipc.Run()
        MslSystem.Wait(1)

        play_ipc = RemotePlaybackConnection("Client1RB", service=channels[1], client="CL1",
            cmd_id=0x1234, uri_tag=0x4542)

        self.step("LIVE PAUSE","Video OK")
        play_ipc.initial_speed = 0
        play_ipc.PrepareSwitch(old_connection=live2_ipc)
        play_ipc.Run()
        MslSystem.Wait(30)

        self.step("Normal Playback of RB", "Video OK")
        play_ipc.SetSpeed(1000)
        MslSystem.Wait(30)

        self.step("Stop RB Playback", "Video OK")
        play_ipc.Stop()
        play_ipc.Destroy()

        self.step("Stop RB for Client1", "Video OK")
        rec_ipc.StopVFile("Client1RB")
        rec_ipc.Stop()
        rec_ipc.Destroy()

        self.step("Stop RB for Gateway", "Video OK")
        rec_gw.StopVFile("GatewayRB")
        rec_gw.Stop()
        rec_gw.Destroy()

        self.step("Stop LIVE Gateway", "Video OK")
        live_gw.Stop()
        live_gw.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_05_RB_LivePause_MSCQ1076139_Short(self, time_in_sec=5, iterations=10):
        '''
        This test attempts to reproduce MSCQ1076139. Scenario should be done on HD channels.
        |---(L1_GW)--(R1_GW)--(L1_CL)--(L2_CL)--(R2)--(LP2)--(P2)---|
        '''

        MslSystem.SetActivityState("PVR")

        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start Live Gateway", "Video OK")
        live_gw = LiveConnection("live1", service = channels[2])
        live_gw.Run()
        MslSystem.Wait(10)

        self.step("Start RB on Gateway", "Record starts OK")
        rec_gw = RecordConnection("rec1", service = channels[2])
        rec_gw.StartVFile("GatewayRB")
        rec_gw.Run()

        MslSystem.Wait(5)

        # cmd_id must be unique and identified with each client.
        # uri_tag must be different for every new connection.

        self.step("Start Live on Client1", "Video OK")
        live1_ipc = RemoteLiveConnection("Live1", service=channels[2], client="CL1",
            cmd_id=0x1234, uri_tag=0x3913)

        live2_ipc = RemoteLiveConnection("Live2", service=channels[3], client="CL1",
            cmd_id=0x1234, uri_tag=0x4194)

        live1_ipc.Prepare()
        live1_ipc.Run()

        MslSystem.Wait(10)

        self.step("Channel Change on Client1", "Video OK")
        live2_ipc.PrepareSwitch(old_connection=live1_ipc)
        live2_ipc.Run()
        MslSystem.Wait(10)

        self.step("Start RB for Client1", "Record starts OK")
        rec_ipc = RecordConnection("rec2", service = channels[3])
        rec_ipc.StartVFile("Client1RB")
        rec_ipc.Run()
        MslSystem.Wait(1)

        play_ipc = RemotePlaybackConnection("Client1RB", service=channels[3], client="CL1",
            cmd_id=0x1234, uri_tag=0x4538)

        self.step("LIVE PAUSE","Video OK")
        play_ipc.initial_speed = 0
        play_ipc.PrepareSwitch(old_connection=live2_ipc)
        play_ipc.Run()
        MslSystem.Wait(10)

        self.step("Normal Playback of RB", "Video OK")
        play_ipc.SetSpeed(1000)
        MslSystem.Wait(10)

        self.step("Stop RB Playback", "Video OK")
        play_ipc.Stop()
        play_ipc.Destroy()

        self.step("Stop RB for Client1", "Video OK")
        rec_ipc.StopVFile("Client1RB")
        rec_ipc.Stop()
        rec_ipc.Destroy()

        self.step("Stop RB for Gateway", "Video OK")
        rec_gw.StopVFile("GatewayRB")
        rec_gw.Stop()
        rec_gw.Destroy()

        self.step("Stop LIVE Gateway", "Video OK")
        live_gw.Stop()
        live_gw.Destroy()
