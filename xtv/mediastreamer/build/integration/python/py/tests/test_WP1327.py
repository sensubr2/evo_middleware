from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

class WP1327_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\07_WP1327_Error_Handling"

    @test_attributes(implemented=True,
          projects='UPC_IPC',
    )

    #Modified tests from below to work with the DMS API (which still needs to be defined properly
    def test_HN_VER_0711D_Playback_NetworkDisconnect(self, service=None, rec_time_in_sec=60):
        """
        Network Disconnection while Playback,
        check that after reconnect the video is running
        """
        if service is None: service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.step("Reset the TC Device")
        MslSystem.NetworkResetDMS()

        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        self.step("Wait for %d" % (rec_time_in_sec / 2), "")
        MslSystem.Wait(rec_time_in_sec/2)

        self.step("Disconnect the network")
        MslSystem.NetworkDisconnectDMS("GW", "CL1")

        self.step("Reconnect the Network", "Video OK")
        MslSystem.NetworkResetDMS()

        self.step("Wait for EOF", "Video OK")
        play.WaitForEOCI(rec_time_in_sec/2 + 10, "EOF")
        play.Stop()
        play.Destroy()

    def test_HN_VER_0712D_Playback_NetworkDisconnect_Timeout(self, service=None, rec_time_in_sec=90, disconnect_time_sec=5):
        """
        Network Disconnection while Playback for a long duration,
        check that Timeout MSSI is raised on client
        """
        if service is None: service = MSL_MASTER_SRV_1
        disconnect_time_sec = self.get_parameter("disconnect_time_sec", disconnect_time_sec)
        MslSystem.SetActivityState("PVR")

        self.step("Reset the TC Device")
        MslSystem.NetworkResetDMS()

        self.step("Make a %dsec Recording" % rec_time_in_sec, "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        MslSystem.Wait(rec_time_in_sec/2)
        self.step("Disconnect the Network for %d sec" % (disconnect_time_sec), "Video should pause")
        MslSystem.NetworkDisconnectDMS("GW", "CL1")

        MslSystem.Wait(disconnect_time_sec)

        self.step("Reconnect the Network", "Video OK")
        MslSystem.NetworkResetDMS()

        self.step("Expect Timeout", "Video OK")
        play.ClientWaitForMSSI("FREEZE", timeout=10,
            reason="SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT")
        
        self.step("Handle Auto-restart", "Video OK")
        play.AutoRestart()

        self.step("Wait for EOF", "Video OK")
        play.WaitForEOCI(rec_time_in_sec/2, "EOF")
        play.Stop()
        play.Destroy()

    def test_HN_VER_0701D_Live_NetworkDisconnect(self, service=None, disconnect_time_sec=0):
        """
        Network Disconnection while Live Viewing,
        check that after reconnect the video is running
        """
        if service is None: service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.step("Reset the TC Device")
        MslSystem.NetworkResetDMS()

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Disconnect the Network", "Video should pause")
        MslSystem.NetworkDisconnectDMS("GW", "CL1")
        MslSystem.Wait(disconnect_time_sec)


        self.step("Reconnect the Network", "Video OK")
        MslSystem.NetworkResetDMS()
        MslSystem.Wait(30)

        live1.Stop()
        live1.Destroy()

    def test_HN_VER_0702D_Live_NetworkDisconnect_Timeout(self, service=None, disconnect_time_sec=5):
        """
        Network Disconnection while Live Viewing for a long duration,
        check that Timeout MSSI is raised on client, and DEMUX_OVERFLOW on gateway
        """
        
        self.step("Reset the TC Device")
        MslSystem.NetworkResetDMS()

        if service is None: service = MSL_MASTER_SRV_1
        disconnect_time_sec = self.get_parameter("disconnect_time_sec", disconnect_time_sec)

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Disconnect the Network for %d sec" % (disconnect_time_sec), "Video should pause")
        MslSystem.NetworkDisconnectDMS("GW", "CL1")
        MslSystem.Wait(disconnect_time_sec)
        MslSystem.NetworkResetDMS()

        self.step("Expect Timeout and Demux Overflow", "Video OK")
        live1.ClientWaitForMSSI("FREEZE", timeout=10,
            reason="SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT")

        live1.GatewayWaitForMSSI("FREEZE", timeout=30,
            reason="SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW")

        self.step("Handle Auto-restart", "Video OK")
        live1.AutoRestart()

        MslSystem.Wait(5)

        live1.Stop()
        live1.Destroy()

    def test_HN_VER_0701_Live_NetworkDisconnect(self, service=None, disconnect_time_sec=0):
        """
        Network Disconnection while Live Viewing,
        check that after reconnect the video is running
        """
        if service is None: service = MSL_MASTER_SRV_1

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Disconnect the Network", "Video should pause")
        MslSystem.NetworkDisconnect("GW", "CL1")
        MslSystem.Wait(disconnect_time_sec)


        self.step("Reconnect the Network", "Video OK")
        MslSystem.NetworkResetToDefaults()
        MslSystem.Wait(30)

        live1.Stop()
        live1.Destroy()

    def test_HN_VER_0702_Live_NetworkDisconnect_Timeout(self, service=None, disconnect_time_sec=5):
        """
        Network Disconnection while Live Viewing for a long duration,
        check that Timeout MSSI is raised on client, and DEMUX_OVERFLOW on gateway
        """
        if service is None: service = MSL_MASTER_SRV_11

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Disconnect the Network", "Video should pause")
        MslSystem.NetworkDisconnect("GW", "CL1")
        MslSystem.NetworkDisconnect("CL1", "GW")
        MslSystem.Wait(10)
        MslSystem.NetworkResetToDefaults()

        self.step("Expect Timeout and Demux Overflow", "Video OK")
        live1.GatewayWaitForMSSI("FREEZE", timeout=60,
            reason="SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT")
        live1.ClientWaitForMSSI("FREEZE", timeout=20,
            reason="SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT")


        live1.AutoRestart()

        MslSystem.Wait(30)

        live1.Stop()
        live1.Destroy()

    def HN_VER_0703_Live_BandwidthLimit_Low(self, service=None, limit_kbps="5000"):
        """
        Limit the network bandwidth half the stream bit-rate [50%],
        check that Timeout MSSI is raised on client, and DEMUX_OVERFLOW on gateway
        """
        if service is None: service = MSL_MASTER_SRV_11

        MslSystem.SetActivityState("PVR")

        MslSystem.NetworkResetToDefaults()

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()


        self.step("Start Recording on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()


        self.step("Limit the Network bandwidth", "Video should pause")
        MslSystem.NetworkBandwidthLimit("GW", "CL1", limit_kbps=limit_kbps, protocol="TCP")
        MslSystem.Wait(15)

        MslSystem.NetworkResetToDefaults()

        self.step("Expect Timeout and Demux Overflow")
        live1.GatewayWaitForMSSI("FREEZE", timeout=120,
            reason="SYSTEM_EXCEPTION_TYPE_STREAM_BUFFER_THRESHOLD_CROSSED")

        live1.ClientWaitForMSSI("FREEZE", timeout=30,
        reason="SYSTEM_EXCEPTION_TYPE_NETWORK_SOCKET_ERROR")


        self.step("Handle Auto-restart", "Video OK")
        live1.AutoRestart()

        MslSystem.Wait(15)

        live1.Destroy()
        
        rec1.Stop()
        rec1.Destory()

    def test_HN_VER_0704_Live_BandwidthLimit_High(self, service=None, limit_kbps="5500"):
        """
        Limit the network bandwidth a bit more then the stream bit-rate [101%],
        check that video is running OK
        [i.e. that we don't need more network bandwidth the the stream bandwidth ]
        """
        if service is None: service = MSL_MASTER_SRV_11

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Limit the Network bandwidth", "Video should pause")
        MslSystem.NetworkBandwidthLimit("GW", "CL1", limit_kbps="5500", protocol="TCP")
        MslSystem.Wait(30)
        MslSystem.NetworkResetToDefaults()

        MslSystem.Wait(30)

        live1.Stop()
        live1.Destroy()

    def test_HN_VER_0705_Live_PacketLoss(self, service=None, loss_percentage="10", loss_duration=30):
        """
        PacketLoss of 10% for 30sec during Live Viewing ,
        [ packet will be missing from each chunk on 2mbps stream ]
        check that video after removing the loss filter is running
        """
        if service is None: service = MSL_MASTER_SRV_2

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Cause Packet loss in the Network [ 10% ]", "Video should pause")
        MslSystem.NetworkPacketLoss("GW", "CL1", loss_percent=loss_percentage )
        MslSystem.Wait(loss_duration)
        MslSystem.NetworkResetToDefaults()

        self.step("Expect Socket Error and Demux Overflow")
        live1.ClientWaitForMSSI("FREEZE", timeout=30,
            reason="SYSTEM_EXCEPTION_TYPE_NETWORK_SOCKET_ERROR")
        live1.GatewayWaitForMSSI("FREEZE", timeout=30,
            reason="SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW")

        self.step("Handle Auto-restart", "Video OK")
        live1.AutoRestart()

        MslSystem.Wait(60)

        self.step("Stop Live connection")
        live1.Stop()
        live1.Destroy()

    def HN_VER_0706_Live_PacketLoss_Minimal(self, service=None, loss_percentage="0.05", loss_duration=30):
        """
        PacketLoss of 0.05% for 30sec during Live Viewing ,
        [ packet will be missing from on chunk in 30sec on 2mbps stream ]
        check that video after removing the loss filter is running
        """
        if service is None: service = MSL_MASTER_SRV_2

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Cause Packet loss in the Network [ 10% ]", "Video should pause")
        MslSystem.NetworkPacketLoss("GW", "CL1", loss_percent=loss_percentage )
        MslSystem.Wait(loss_duration)
        MslSystem.NetworkResetToDefaults()

        MslSystem.Wait(10)

        live1.Stop()
        live1.Destroy()

    def HN_VER_0707_Live_PacketDelay_Low(self, service=None, delay_ms="100", delay_duration=30):
        '''
        added cause Aliseter remarks...
        '''
        if service is None: service = MSL_MASTER_SRV_2

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Cause Packet delay in the Network [ %s ]" % delay_ms, "Video should pause")
        MslSystem.NetworkPacketDelay("GW", "CL1", delay_in_milisec=delay_ms )
        MslSystem.Wait(delay_duration)
        MslSystem.NetworkResetToDefaults()

        MslSystem.Wait(10)

        live1.Stop()
        live1.Destroy()

    def HN_VER_0708_Live_PacketDelay_High(self, service=None, delay_ms="500", delay_duration=30):
        '''
        added cause Aliseter remarks...
        '''
        if service is None: service = MSL_MASTER_SRV_2

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Cause Packet delay in the Network [ %s ]" % delay_ms, "Video should pause")
        MslSystem.NetworkPacketDelay("GW", "CL1", delay_in_milisec=delay_ms )
        MslSystem.Wait(delay_duration)
        MslSystem.NetworkResetToDefaults()

        self.step("Expect Timeout and Demux Overflow", "Video OK")
        live1.ClientWaitForMSSI("FREEZE", timeout=10,
            reason="SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT")

        live1.GatewayWaitForMSSI("FREEZE", timeout=30,
            reason="SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW")

        live1.Stop()
        live1.Destroy()

    def test_HN_VER_0711_Playback_NetworkDisconnect(self, service=None, rec_time_in_sec=60):
        """
        Network Disconnection while Playback,
        check that after reconnect the video is running
        """
        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")
        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        MslSystem.Wait(rec_time_in_sec/2)
        self.step("Disconnect the Network", "Video should pause")
        MslSystem.NetworkDisconnect("GW", "CL1")

        self.step("Reconnect the Network", "Video OK")
        MslSystem.NetworkResetToDefaults()

        self.step("Wait for EOF", "Video OK")
        play.WaitForEOCI(rec_time_in_sec/2 + 10, "EOF")
        play.Stop()
        play.Destroy()

    def test_HN_VER_0712_Playback_NetworkDisconnect_Timeout(self, service=None, rec_time_in_sec=90, disconnect_time_sec=5):
        """
        Network Disconnection while Playback for a long duration,
        check that Timeout MSSI is raised on client
        """
        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")
        self.step("Make a %dsec Recording" % rec_time_in_sec, "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        MslSystem.Wait(rec_time_in_sec/2)
        self.step("Disconnect the Network for 5sec", "Video should pause")
        MslSystem.NetworkDisconnect("GW", "CL1")

        MslSystem.Wait(disconnect_time_sec)

        self.step("Reconnect the Network", "Video OK")
        MslSystem.NetworkResetToDefaults()

        self.step("Expect Timeout", "Video OK")
        play.ClientWaitForMSSI("FREEZE", timeout=10,
            reason="SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT")

        self.step("Wait for EOF", "Video OK")
        play.WaitForEOCI(rec_time_in_sec/2, "EOF")
        play.Stop()
        play.Destroy()

    def test_HN_VER_0713_Playback_BandwidthLimit_Low(self, service=None, rec_time_in_sec=90,limit_kbps="2500"):
        """
        Limit the network bandwidth half the stream bit-rate [50%],
        check that Timeout MSSI isn't raised on client
        """
        if service is None: service = MSL_MASTER_SRV_2

        self.step("Make a %dsec Recording" % rec_time_in_sec, "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        self.step("Limit the Network bandwidth", "Video should pause")
        MslSystem.NetworkBandwidthLimit("GW", "CL1", limit_kbps=limit_kbps, protocol="TCP")
        MslSystem.Wait(20)

        MslSystem.NetworkResetToDefaults()

        play.WaitForEOCI(rec_time_in_sec + 30, "EOF")

        play.Stop()
        play.Destroy()

    def test_HN_VER_0714_Playback_BandwidthLimit_High(self, service=None, rec_time_in_sec=90,limit_kbps="5500"):
        """
        Limit the network bandwidth a bit more then the stream bit-rate [101%],
        check that video is running OK
        [i.e. that we don't need more network bandwidth the the stream bandwidth ]
        """

        if service is None: service = MSL_MASTER_SRV_2
        
        MslSystem.SetActivityState("PVR")

        self.step("Make a %dsec Recording" % rec_time_in_sec, "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        self.step("Limit the Network bandwidth", "Video should pause")
        MslSystem.NetworkBandwidthLimit("GW", "CL1", limit_kbps=limit_kbps, protocol="TCP")
        MslSystem.Wait(20)
        MslSystem.NetworkResetToDefaults()

        play.WaitForEOCI(rec_time_in_sec + 30, "EOF")

        play.Stop()
        play.Destroy()

    def test_HN_VER_0715_Playback_PacketLoss(self, service=None, rec_time_in_sec=90, loss_percentage="10", loss_duration=30):
        """
        PacketLoss of 2% for 30sec during Playback ,
        [ packet will be missing from each chunk on 2mbps stream ]
        check that video after removing the loss filter is running
        """
        if service is None: service = MSL_MASTER_SRV_2
        
        MslSystem.SetActivityState("PVR")

        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        self.step("Cause Packet loss in the Network [ 10% ]", "Video should pause")
        MslSystem.NetworkPacketLoss("GW", "CL1", loss_percent=loss_percentage )
        MslSystem.Wait(loss_duration)
        MslSystem.NetworkResetToDefaults()

        play.WaitForEOCI(rec_time_in_sec + 30, "EOF")

        play.Stop()
        play.Destroy()

    def test_HN_VER_0716_Playback_PacketLoss_minimal(self, service=None,
            rec_time_in_sec=90,disconnect_time_sec="0.05", loss_duration=30):
        '''
        added cause Aliseter remarks...
        '''

        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")

        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        self.step("Cause Packet loss in the Network [ 10% ]", "Video should pause")
        MslSystem.NetworkPacketLoss("GW", "CL1", loss_percent=10)
        MslSystem.Wait(loss_duration)
        MslSystem.NetworkResetToDefaults()

        play.WaitForEOCI(rec_time_in_sec + 30, "EOF")

        play.Stop()
        play.Destroy()

    def test_HN_VER_0717_Playback_PacketDelay_Low(self, service=None, rec_time_in_sec=90 ,delay_ms="100", delay_duration=30):
        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")
        self.step("Make a 60sec Recording", "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        self.step("Cause Packet delay in the Network [ %s ]" % delay_ms, "Video should pause")
        MslSystem.NetworkPacketDelay("GW", "CL1", delay_in_milisec=delay_ms )
        MslSystem.Wait(delay_duration)
        MslSystem.NetworkResetToDefaults()

        play.WaitForEOCI(rec_time_in_sec + 30, "EOF")

        play.Stop()
        play.Destroy()

    def test_HN_VER_0718_Playback_PacketDelay_High(self, service=None, rec_time_in_sec=90, delay_ms="500", delay_duration=30):
        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")
        self.step("Make a %dsec Recording" % rec_time_in_sec , "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()

        self.step("Cause Packet delay in the Network [ %s ]" % delay_ms, "Video should pause")
        MslSystem.NetworkPacketDelay("GW", "CL1", delay_in_milisec=delay_ms )
        MslSystem.Wait(delay_duration)
        MslSystem.NetworkResetToDefaults()

        play.WaitForEOCI(rec_time_in_sec + 30, "EOF")

        play.Stop()
        play.Destroy()

    def test_HN_VER_0721_Trickmodes_NetworkDisconnect(self, service=None, rec_time_in_sec=90):
        """
        Network Disconnection while Playback,
        check that after reconnect the video is running
        """
        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")
        self.step("Make a %dsec Recording" % rec_time_in_sec, "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.SetSpeed(6000)
        self.step("Disconnect the Network", "Video should pause")
        MslSystem.NetworkDisconnect("GW", "CL1")
        self.step("Reconnect the Network", "Video OK")
        MslSystem.NetworkResetToDefaults()

        self.step("Wait for EOF", "Video OK")
        play.WaitForEOCI(rec_time_in_sec/6 + 10, "EOF")
        play.Stop()
        play.Destroy()

    def test_HN_VER_0722_Trickmodes_NetworkDisconnect_Timeout(self, service=None,rec_time_in_sec=90 ):
        """
        Network Disconnection while Trickmodes for a long duration,
        check that Timeout MSSI is raised on client
        [TODO: Check what VRM/Player should do once MSSI is raised]
        """
        MslSystem.SetActivityState("PVR")
        if service is None: service = MSL_MASTER_SRV_2

        self.step("Make a %dsec Recording" % rec_time_in_sec, "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.SetSpeed(6000)
        self.step("Disconnect the Network for 5sec", "Video should pause")
        MslSystem.NetworkDisconnect("GW", "CL1")

        self.step("Expect Timeout", "Video OK")
        play.ClientWaitForMSSI("FREEZE", timeout=20,
            reason="SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT")

        self.step("Reconnect the Network", "Video OK")
        MslSystem.NetworkResetToDefaults()


        play.Stop()
        play.Destroy()

    def test_HN_VER_0731_Live_NetworkDisconnect_DuringPrepare(self, service=None):
        """
        Network Disconnection while media connections prepare stage,
        check that Timeout MSSI is raised on client
        """
        if service is None: service = MSL_MASTER_SRV_2

        self.step("Disconnect the Network", "Video should pause")
        MslSystem.NetworkDisconnect("GW", "CL1")

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)

        live1.service = service

        live1._allocate_resources_gateway()
        live1._request_mdm_handle()

        live1._allocate_resources_client()
        live1._request_client_mdm_handle()

        live1._create_and_prepare_gateway()
        live1._prepare_setup_gateway()
        # Must run the gateway connection, else the client can't finish prepare stage
        live1.RunGateway()

        live1._create_and_prepare_client()
        # half of self._prepare_setup_client()

        status, psiHandle = live1.client.CONN_PLAY_CreatePsiAndSetIt(live1.client_media_conn,
            live1.pat_details, len(live1.pat_details),
            live1.pmt_details, len(live1.pmt_details) )
        MSL_ASSERT(status==live1.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_CreatePsiAndSetIt failed")

        status, sciHandle = live1.client.CONN_LIVE_WaitForMso(live1.client_media_conn,
            live1.client.SYSTEMOBJECT_TYPE_SCI, live1.client.SYSTEMOBJECT_STATUS_OK, 30)
        MSL_ASSERT(status==live1.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_WaitForMso failed")

        status, scsiHandle = live1.client.STREAM_CreateSCSIbySCI(sciHandle)
        MSL_ASSERT(status==live1.client.MSL_SRV_STATUS_OK, "client.STREAM_CreateSCSIbySCI failed")

        status = live1.client.CONN_LIVE_SetMso(live1.client_media_conn, scsiHandle)
        MSL_ASSERT(status==live1.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_SetMso failed")

        status, pSystemException = live1.client.CONN_LIVE_WaitForState(live1.client_media_conn,
            live1.client.MCM_MEDIACONN_STATE_FAILED, 30)
        MSL_ASSERT(status==live1.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_WaitForState failed")

        MslSystem.NetworkResetToDefaults()

        # close the gateway connection
        live1.StopGateway()
        live1.DestroyGateway()

        # destroy the client connection, already freed because of failure
        status = live1.client.CONN_LIVE_Destroy(live1.client_media_conn)
        MSL_ASSERT(status==live1.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_Destroy failed")
        live1._release_resources_client()


        self.step("Start Live on Client1", "Video is OK")
        live2 = RemoteLiveConnection("CL1_Live", service,client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)

        live2.Prepare()
        live2.Run()

        MslSystem.Wait(10)

        live2.Stop()
        live2.Destroy()

    def test_HN_VER_0732_Playback_NetworkDisconnect_DuringPrepare(self, rec_time_in_sec=60, service=None):
        """
        Network Disconnection while media connections prepare stage,
        check that Timeout MSSI is raised on client
        """
        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")

        self.step("Make a %dsec Recording" % rec_time_in_sec, "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Disconnect the Network for 5sec", "Video should pause")
        MslSystem.NetworkDisconnect("GW", "CL1")

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA" ,client="CL1", cmd_id=0x1234)

        play.service = service

        play._allocate_resources_gateway()
        play._request_mdm_handle()

        play._allocate_resources_client()
        play._request_client_mdm_handle()

        play._create_and_prepare_gateway()
        play._prepare_setup_gateway()
        # Must run the gateway connection, else the client can't finish prepare stage
        play.RunGateway()

        play._create_and_prepare_client()
        # half of self._prepare_setup_client()

        status, psiHandle = play.client.CONN_PLAY_CreatePsiAndSetIt(play.client_media_conn,
            play.pat_details, len(play.pat_details),
            play.pmt_details, len(play.pmt_details) )
        MSL_ASSERT(status==play.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_CreatePsiAndSetIt failed")

        status, sciHandle = play.client.CONN_PLAY_WaitForMso(play.client_media_conn,
            play.client.SYSTEMOBJECT_TYPE_SCI, play.client.SYSTEMOBJECT_STATUS_OK, 30)
        MSL_ASSERT(status==play.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_WaitForMso failed")

        status, scsiHandle = play.client.STREAM_CreateSCSIbySCI(sciHandle)
        MSL_ASSERT(status==play.client.MSL_SRV_STATUS_OK, "client.STREAM_CreateSCSIbySCI failed")

        status = play.client.CONN_PLAY_SetMso(play.client_media_conn, scsiHandle)
        MSL_ASSERT(status==play.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_SetMso failed")

        status, pSystemException = play.client.CONN_PLAY_WaitForState(play.client_media_conn,
            play.client.MCM_MEDIACONN_STATE_FAILED, 30)
        MSL_ASSERT(status==play.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_WaitForState failed")

        self.step("Reconnect the Network")
        MslSystem.NetworkResetToDefaults()

        # close the gateway connection
        play.StopGateway()
        play.DestroyGateway()

        # destroy the client connection, already freed because of failure
        status = play.client.CONN_LIVE_Destroy(play.client_media_conn)
        MSL_ASSERT(status==play.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_Destroy failed")
        play._release_resources_client()

        self.step("Playback again after network connected", "Video OK")
        play2 = RemotePlaybackConnection("EventA" ,service,client="CL1", cmd_id=0x1234)
        play2.Prepare()
        play2.Run()

        play2.WaitForEOCI( rec_time_in_sec + 10, "EOF")

        play2.Stop()
        play2.Destroy()

    def test_HN_VER_0733_Playback_GetPosition_afterError(self, service=None, rec_time_in_sec=90, disconnect_time_sec=5):

        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")
        self.step("Make a %dsec Recording" % rec_time_in_sec, "Record is OK")
        self.service_recording("EventA", rec_time_in_sec, service=service)

        self.step("Playback the Recording in Client", "Video is OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        MslSystem.Wait(rec_time_in_sec/2)
        self.step("Disconnect the Network for 5sec", "Video should pause")
        MslSystem.NetworkDisconnect("GW", "CL1")

        MslSystem.Wait(disconnect_time_sec)

        self.step("Reconnect the Network", "Video OK")
        MslSystem.NetworkResetToDefaults()

        self.step("Expect Timeout", "Video OK")
        play.ClientWaitForMSSI("FREEZE", timeout=10,
            reason="SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT")

        self.step("Get position x10", "Video OK")
        for i in range (10):
            MslSystem.Wait(1)
            print play.GetPosition()

        play.Stop()
        play.Destroy()

