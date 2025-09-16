from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

import logging
logger = logging.getLogger("MSL")

class HomeNetworkRegression(MslTestCase):

    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_01_Basic_LiveOnGW(self, time_in_sec=5, iterations=10):
        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start Live Gateway", "Video OK")
        live_gw = LiveConnection("live1", service = channels[0])
        live_gw.Prepare()
        live_gw.Run()
        MslSystem.Wait(20)

        self.step("Stop LIVE Gateway", "Video OK")
        live_gw.Stop()
        live_gw.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_02_Basic_RecOnGW(self, time_in_sec=5, iterations=10):
        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start REC on Gateway", "Record starts OK")
        rec_gw = RecordConnection("rec1", service = channels[0])
        rec_gw.Prepare()
        rec_gw.StartVFile("REC1")
        rec_gw.Run()

        MslSystem.Wait(30)

        self.step("Stop REC on Gateway", "Video OK")
        rec_gw.StopVFile("REC1")
        rec_gw.Stop()
        rec_gw.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_03_Basic_RecPlusPlayGW(self, time_in_sec=5, iterations=10):
        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start REC on Gateway", "Record starts OK")
        rec_gw = RecordConnection("rec1", service = channels[0])
        rec_gw.Prepare()
        rec_gw.StartVFile("REC1")
        rec_gw.Run()

        MslSystem.Wait(30)

        self.step("Stop REC on Gateway", "Video OK")
        rec_gw.StopVFile("REC1")
        rec_gw.Stop()
        rec_gw.Destroy()

        self.step("Start REC Playback", "Video OK")
        play_gw = PlaybackConnection(name = "REC1", service = channels[0])
        play_gw.Prepare()
        play_gw.Run()

        MslSystem.Wait(20)

        self.step("Stop REC Playback", "Video OK")
        play_gw.Stop()
        play_gw.Destroy()


    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_04_Basic_LiveOnClient(self, time_in_sec=5, iterations=10):
        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start Live on Client", "Video OK")
        live_ipc = RemoteLiveConnection("Live1", client="CL1",
            cmd_id=0x1234, uri_tag=0x3313, service = channels[2])
        live_ipc.Prepare()
        live_ipc.Run()
        MslSystem.Wait(30)

        self.step("Stop LIVE Client", "Video OK")
        live_ipc.Stop()
        live_ipc.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_05_Basic_RBGW(self, time_in_sec=5, iterations=10):
        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start RB on Gateway", "Record starts OK")
        rec_gw = RecordConnection("rec1", service = channels[0])
        rec_gw.Prepare()
        rec_gw.StartVFile("REC1")
        rec_gw.Run()

        MslSystem.Wait(5)

        self.step("Start RB Playback", "Video OK")
        play_gw = PlaybackConnection(name = "REC1", service = channels[0])
        play_gw.Prepare()
        play_gw.Run()

        MslSystem.Wait(20)

        self.step("Stop RB Playback", "Video OK")
        play_gw.Stop()
        play_gw.Destroy()

        self.step("Stop RB on Gateway", "Video OK")
        rec_gw.StopVFile("REC1")
        rec_gw.Stop()
        rec_gw.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_06_Basic_RBClient(self, time_in_sec=5, iterations=10):
        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start RB on Gateway", "Record starts OK")
        rec_gw = RecordConnection("rec1", service = channels[2])
        rec_gw.Prepare()
        rec_gw.StartVFile("REC1")
        rec_gw.Run()

        MslSystem.Wait(1)

        self.step("Start Playback on Client1","Video OK")
        play_ipc = RemotePlaybackConnection("REC1", client="CL1",
            cmd_id=0x1234, uri_tag=0x9547, service=channels[2])
        play_ipc.Prepare()
        play_ipc.Run()
        MslSystem.Wait(30)

        self.step("Stop Playback on Client1", "Video OK")
        play_ipc.Stop()
        play_ipc.Destroy()

        self.step("Stop RB on Gateway", "Video OK")
        rec_gw.StopVFile("REC1")
        rec_gw.Stop()
        rec_gw.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_07_RB_LivePause_MSCQ1076139_Short(self, time_in_sec=5, iterations=10):
        '''
        This test attempts to reproduce MSCQ1076139. Scenario should be done on HD channels.
        |---(L1_GW)--(R1_GW)--(L1_CL)--(L2_CL)--(R2)--(LP2)--(P2)---|
        '''
        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start Live Gateway", "Video OK")
        live_gw = LiveConnection("live1", service = channels[2])
        live_gw.Prepare()
        live_gw.Run()
        MslSystem.Wait(10)

        self.step("Start RB on Gateway", "Record starts OK")
        rec_gw = RecordConnection("rec1", service = channels[2])
        rec_gw.Prepare()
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
        rec_ipc.Prepare()
        rec_ipc.StartVFile("Client1RB")
        rec_ipc.Run()
        MslSystem.Wait(1)

        play_ipc = RemotePlaybackConnection("Client1RB", client="CL1",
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

    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_08_LiveOnGwAndClient(self, time_in_sec=5, iterations=10):
        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start Live Gateway", "Video OK")
        live_gw = LiveConnection("live1", service = channels[2])
        live_gw.Prepare()
        live_gw.Run()
        MslSystem.Wait(5)

        self.step("Start Live on Client1", "Video OK")
        live1_ipc = RemoteLiveConnection("Live1", channels[2],  client="CL1",
            cmd_id=0x1234, uri_tag=0x3973)
        live1_ipc.Prepare()
        live1_ipc.Run()

        MslSystem.Wait(10)

        self.step("Stop LIVE on Client", "Video OK")
        live1_ipc.Stop()
        live1_ipc.Destroy()

        self.step("Stop LIVE Gateway", "Video OK")
        live_gw.Stop()
        live_gw.Destroy()


    @test_attributes(implemented=True,
        projects='UPC_IPC',
    )
    def test_09_RECx2(self, time_in_sec=5, iterations=10):
        channels = {
            0: MSL_MASTER_SRV_20,   # HD
            1: MSL_MASTER_SRV_21,   # HD
            2: MSL_MASTER_SRV_22,   # light HD
            3: MSL_MASTER_SRV_23,   # SD
        }

        self.step("Start First Recording", "Record starts OK")
        rec1_gw = RecordConnection("rec1", service = channels[0])
        rec1_gw.Prepare()
        rec1_gw.StartVFile("REC1")
        rec1_gw.Run()
        MslSystem.Wait(1)

        self.step("Start Second Recording", "Record starts OK")
        rec2_gw = RecordConnection("rec2", service = channels[1])
        rec2_gw.Prepare()
        rec2_gw.StartVFile("REC2")
        rec2_gw.Run()
        MslSystem.Wait(30)

        self.step("Stop Second Recording", "Video OK")
        rec2_gw.StopVFile("REC2")
        rec2_gw.Stop()
        rec2_gw.Destroy()

        self.step("Stop First Recording", "Video OK")
        rec1_gw.StopVFile("REC1")
        rec1_gw.Stop()
        rec1_gw.Destroy()
