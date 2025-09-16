from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes
from tests.test_WP1365 import WP1365_Tests


class WP1386_Tests(MslTestCase):
    def setUp(self):
        #MslSystem.UnitTest = True
        #MslSystem.MonkeyPatch = True
        MslSystem.Start()

    def __init__(self, *args, **kwargs):
        self.copy_method(WP1365_Tests,
            "test_03_Multiple_Live_Switches", WP1386_Tests)
        super(WP1386_Tests, self).__init__(*args, **kwargs)

    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\10_WP1386_Connection_Sharing"

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1001_LiveFromTwoClients(self, time_in_sec=30, service=None):
        """
        Check that two network lives can share TS channel
        """
        if service is None: service = MSL_MASTER_SRV_1

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
                                     cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2",
                                     cmd_id=0x0002, uri_tag=0x2222)
        live2.Prepare()
        live2.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the live on both Clients")
        live1.Stop()
        live2.Stop()

        live1.Destroy()
        live2.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1002_LiveFromGatewayAndTwoClients(self, time_in_sec=30, service=None):
        """
        Check the maximum live share available
        """
        if service is None: service = MSL_MASTER_SRV_1

        self.step("Start Live on Gateway", "Video is OK")
        live_gw = LiveConnection("live1", service)
        live_gw.Prepare()
        live_gw.Run()

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
                                     cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2",
                                     cmd_id=0x0002, uri_tag=0x2222)
        live2.Prepare()
        live2.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the live on both Clients and Gateway")
        live1.Stop()
        live2.Stop()
        live_gw.Stop()
        live1.Destroy()
        live2.Destroy()
        live_gw.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1003_NetworkLiveJoinRecording(self, time_in_sec=60, service=None, wait_for_decoding=True):
        """
        Check the that Network Live can share TS channel with current recording
        """
        if service is None: service = MSL_MASTER_SRV_1
        
        MslSystem.SetActivityState("PVR")

        self.step("Start Recording on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()

        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(5)

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service=service, client="CL1",
                                     cmd_id=0x0001, uri_tag=0x1111, wait_for_decoding=wait_for_decoding)

        live1.Prepare()
        live1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording")
        #rec1.StopVFile("EventA")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live")
        live1.Stop()
        live1.Destroy()

        MslSystem.Wait(5)

        self.step("Playback the recording")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234, wait_for_decoding=wait_for_decoding)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

    @extend_docstring(test_HN_VER_1003_NetworkLiveJoinRecording)
    def test_HN_VER_1003A_NetworkLiveJoinRecording_AudioOnly(self):
        '''{0}
        with Audio Only Channel'''
        service = MSL_MASTER_SRV_146
        self.test_HN_VER_1003_NetworkLiveJoinRecording(service=service, wait_for_decoding=False)

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1004_RecordingJoinNetworkLive(self, time_in_sec=30, service=None):
        """
        Check the that Recording can share TS channel with current Network Live
        """
        if service is None: service = MSL_MASTER_SRV_2
        
        MslSystem.SetActivityState("PVR")

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
                                     cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(30)

        self.step("Start Recording on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live")
        live1.Stop()
        live1.Destroy()
        MslSystem.Wait(5)

        self.step("Stop the recording")
        #rec1.StopVFile("EventA")
        rec1.Stop()
        rec1.Destroy()

        self.step("Playback the recording")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()


    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1005_RunConnectionAfterSharedStopped(self, service=None):
        """
        Check that opening a connection after other shared connection is stopped
        is prevented by MCM
        """
        if service is None: service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.step("Start Live on Client1", "Video OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
                                     cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(5)

        self.step("Start Recording before freeing live", "Recording starts")
        live1.Stop()


        rec1 = RecordConnection("rec1")
        rec1.service = service
        #TODO: think of a better API for this baby, if any
        rec1._allocate_resources()
        rec1._request_mdm_handle()
        rec1._create_and_prepare()
        status, pSystemException = rec1.target.CONN_PLAY_WaitForState(rec1.media_conn,
            rec1.target.MCM_MEDIACONN_STATE_PENDING, 10)
        live1.Destroy()
        rec1._tune()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(10)

        self.step("Stop Recording", "Record Stop")
        rec1.StopVFile("EventA")
        rec1.Stop()
        #TODO: think of a better API for this baby, if any
        live2 = RemoteLiveConnection("CL2_Live", client="CL1",
                                     cmd_id=0x0001, uri_tag=0x2222)
        live2.service = service
        live2._allocate_resources_gateway()
        live2._request_mdm_handle()
        live2._allocate_resources_client()
        live2._request_client_mdm_handle()
        live2._create_and_prepare_gateway()

        status, pSystemException = live2.gateway.CONN_PLAY_WaitForState(live2.media_conn,
            live2.gateway.MCM_MEDIACONN_STATE_PENDING, 10)

        self.step("Destroy Recording")
        rec1.Destroy()

        self.step("Start Network Live", "Video OK")
        live2._prepare_setup_gateway()
        live2.RunGateway()
        live2._create_and_prepare_client()
        live2._prepare_setup_client()

        MslSystem.Wait(5)

        self.step("Stop Network Live")
        live2.Stop()
        live2.Destroy()

        self.step("Playback the recording", "Video OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(20, "EOF")
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1006_LiveFromTwoClientsJoinRecording(self, time_in_sec=30, service=None):
        """
        Check that two network lives can share TS channel can Join Recording on the same TS channel
        """
        if service is None: service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.step("Start Recording on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(5)

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
                                     cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()
    
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2",
                                     cmd_id=0x0002, uri_tag=0x2222)
        live2.Prepare()
        live2.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the live on both Clients")
        live1.Stop()
        live2.Stop()

        live1.Destroy()
        live2.Destroy()

        self.step("Stop the recording")
        rec1.StopVFile("EventA")
        rec1.Stop()
        rec1.Destroy()

        self.step("Playback the recording", "Video OK")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1007_OptimizedChannelChangeOnSharedConnections(self,
        iterations=100, time_in_sec=5, services=None):

        MslSystem.SetActivityState("PVR")

        if services is None:
            services = {
                1: MSL_MASTER_SRV_2,
                0: MSL_MASTER_SRV_1,
                3: MSL_MASTER_SRV_34,
                2: MSL_MASTER_SRV_3,
            }
        recordings = {}
        self.step("Start background recording on 4 channels")
        for key, service in services.items():
            rec = RecordConnection("Rec%d" % key , service=service)
            rec.Prepare()
            rec.StartVFile("Rec%d" % key)
            rec.Run()
            recordings[key] = rec

        self.step("Channel change over the same channels with recordings from client")
        self.test_03_Multiple_Live_Switches(iterations=iterations,
                                            time_in_sec=time_in_sec,
                                            services=services)
        
        self.step("Stop All Recordings")
        for key, rec in recordings.items():
            rec.StopVFile("Rec%d" % key)
            rec.Stop()
            rec.Destroy()

    @test_attributes(implemented=True,
                projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1008_Case1_Append_while_Sharing(self, time_in_sec=30, service=None):
        """
        Ch.A ----|---(R1)----(SR1)----(L)-------(R2)------(SL)----(SR2)-Event 1----|

        (R1) - Start Recording
        (SR) - Stop Recording
        (L)  - Start Live from Client
        (SL) - Stop Live from Client
        (R2) - Resume/Append Recording
        """
        if service is None: service = MSL_MASTER_SRV_1
        
        MslSystem.SetActivityState("PVR")

        self.step("Start Recording 1 on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the first recording")
        #rec1.StopVFile("EventA")
        rec1.Stop()
        rec1.Destroy()

        MslSystem.Wait(time_in_sec)

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service=service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Start Recording 2 on Gateway", "Recording starts")
        rec_append = RecordConnection("rec1", service, append_recording="EventA")
        rec_append.Prepare()
        rec_append.AppendVFile("EventA")
        rec_append.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live")
        live1.Stop()
        live1.Destroy()

        MslSystem.Wait(5)

        self.step("Stop the second recording")
        rec_append.Stop()
        rec_append.Destroy()

        self.step("Playback the recording")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(time_in_sec + time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
        projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1009_Case2_Append_while_Sharing(self, time_in_sec=30, service=None):
        """

        Ch.A ----|---(R1)----(L)-----(SR1)-----(R2)------(SL)----(SR2)--Event 1----|

        (R1) - Start Recording
        (SR) - Stop Recording
        (L)  - Start Live from Client
        (SL) - Stop Live from Client
        (R2) - Resume/Append Recording
        """
        if service is None: service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.step("Start Recording 1 on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service=service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the first recording")
        rec1.Stop()
        rec1.Destroy()

        MslSystem.Wait(time_in_sec)

        self.step("Start Recording 2 on Gateway", "Recording starts")
        rec_append = RecordConnection("rec1", service, append_recording="EventA")
        rec_append.Prepare()
        rec_append.AppendVFile("EventA")
        rec_append.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live")
        live1.Stop()
        live1.Destroy()

        MslSystem.Wait(5)

        self.step("Stop the second recording")
        rec_append.Stop()
        rec_append.Destroy()

        self.step("Playback the recording")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(time_in_sec + time_in_sec + time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1010_Case3_Append_while_Sharing(self, time_in_sec=30, service=None):
        """

        Ch.A ----|---(R1)----(SR1)----(R2)---(L)-----(SR2)----(SL)--Event 1----|

        (R1) - Start Recording
        (SR) - Stop Recording
        (L)  - Start Live from Client
        (SL) - Stop Live from Client
        (R2) - Resume/Append Recording
        """
        if service is None: service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.step("Start Recording 1 on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the first recording")
        #rec1.StopVFile("EventA")
        rec1.Stop()
        rec1.Destroy()

        MslSystem.Wait(time_in_sec)

        self.step("Start Recording 2 on Gateway", "Recording starts")
        rec_append = RecordConnection("rec1", service, append_recording="EventA")
        rec_append.Prepare()
        rec_append.AppendVFile("EventA")
        rec_append.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service=service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the second recording")
        rec_append.Stop()
        rec_append.Destroy()

        MslSystem.Wait(5)

        self.step("Stop the Network Live")
        live1.Stop()
        live1.Destroy()

        self.step("Playback the recording")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(time_in_sec + time_in_sec + time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1011_NetworkLiveShared2Recordings (self, time_in_sec=30, service=None):
        """

        Ch.A ----|---(R1)----(L)-----(SR1)-----(R2)------(SL)----(SR2)--Event 1----|

        (R1) - Start Recording1
        (SR) - Stop Recording
        (L)  - Start Live from Client
        (SL) - Stop Live from Client
        (R2) - Start Recording2 (not Append)
        """
        if service is None: service = MSL_MASTER_SRV_1
        MslSystem.SetActivityState("PVR")

        self.step("Start Recording 1 on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service=service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the first recording")
        rec1.Stop()
        rec1.Destroy()

        MslSystem.Wait(time_in_sec)

        self.step("Start Recording 2 on Gateway", "Recording starts")
        rec2 = RecordConnection("rec2", service)
        rec2.Prepare()
        rec2.StartVFile("EventB")
        rec2.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live")
        live1.Stop()
        live1.Destroy()

        MslSystem.Wait(5)

        self.step("Stop the second recording")
        rec2.Stop()
        rec2.Destroy()

        self.step("Playback recording1")
        play = RemotePlaybackConnection("EventA", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(time_in_sec + time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

        self.step("Playback recording2")
        play = RemotePlaybackConnection("EventB", service ,client="CL1", cmd_id=0x1234)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1013_2ClientsAndRecording_ChannelChangeStress(self, time_in_sec=30, service=None, iterations=100):
        """
        Channel Change with one Client while Recording and Live from other Client

        Ch.A -|-(R)-(CL1)------(CL2)-----(CL2)-----(CL2)-----(CL2)--
        Ch.B -------------(CL2)-----(CL2)-----(CL2)-----(CL2)-------

        (R) - Start Recording1
        (CL1)  - Start Live from Client 1
        (CL2)  - Start Live from Client 2
        """
        if service is None: service = MSL_MASTER_SRV_1

        MslSystem.SetActivityState("PVR")

        self.step("Start Recording on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()
        
        MslSystem.Wait(2)

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service=service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        services = (MSL_MASTER_SRV_1,  MSL_MASTER_SRV_2)
        uri_tag = 0x1111
        start = True
        for i in range(iterations):
        
            self.step("Start Live on Client2 on service ", "Video is OK")
            service = services[i % 2]
            live2 = RemoteLiveConnection("CL2_Live%x" % uri_tag , service=service, client="CL2",
                    cmd_id=0x0002, uri_tag=uri_tag)
            if start:    
                start = False
                live2.Prepare()
            else:
                live2.PrepareSwitch(old_connection=old_live)
            uri_tag += 1
            live2.Run()
            MslSystem.Wait(5)
            
            old_live = live2

        live1.Stop()
        live1.Destroy()
        live2.Stop()
        live2.Destroy()

        self.step("Stop Recording")
        rec1.Stop()
        rec1.Destroy()
        
class WP1386_CQ_Tests(MslTestCase):
    #def setUp(self):
    #    #MslSystem.UnitTest = True
    #    #MslSystem.MonkeyPatch = True
    #    MslSystem.Start()
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\10_WP1386_Connection_Sharing"

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1090_MSCQ123456_DMS_Scenario(self, channels=None):
        """
        Reproduce a bug found in DMS with max tuners, Scenario
        and moving live from on share recording to anther
        """
        MslSystem.SetActivityState("PVR")

        channels = None
        if not channels:
            channels = {
                '101': MSL_MASTER_SRV_34,
                '102': MSL_MASTER_SRV_1,
                '103': MSL_MASTER_SRV_2,
                '104': MSL_MASTER_SRV_3,
                '105': MSL_MASTER_SRV_33,
            }

        self.step("Start Live & RB on Gateway", "Video and Recording is OK")
        gw_live1 = LiveConnection("gw_live1", service=channels['101'])
        gw_live1.Run()
        MslSystem.Wait(10)
        gw_rb = RecordConnection("gw_rb", service=channels['101'])
        gw_rb.StartVFile("RB_EventA")
        gw_rb.Run()

        self.step("Start Live on Client1", "Video is OK")
        cl_live1 = RemoteLiveConnection("cl_live1", channels['103'], client="CL1",
                                     cmd_id=0x0001, uri_tag=0x1111)
        cl_live1.Run()

        self.step("Start 4 Recordings on Gateway", "Recording is OK")
        bg_recordings = {}
        for i, channel_name in enumerate(['102','103', '104', '105']):
            name = 'bg_rec%d' % (i+1)
            bg_recordings[name] = RecordConnection(name, service=channels[channel_name])
            bg_recordings[name].StartVFile("%s_EventA" % name)
            bg_recordings[name].Run()


        MslSystem.Wait(10)

        self.step("Switch to anther Live on Client1", "Video is OK")
        cl_live2 = RemoteLiveConnection("cl_live1", client="CL1",
                                     cmd_id=0x0001, uri_tag=0x2222)

        cl_live2.PrepareSwitch(cl_live1, service=channels['104'])
        cl_live2.Run()
        MslSystem.Wait(30)

        self.step("Stop Live on Client1")
        cl_live2.Stop()
        cl_live2.Destroy()

        self.step("Stop the 4 Recordings on Gateway")
        for name, record in bg_recordings.items():
            record.StopVFile("%s_EventA" % name)
            record.Stop()
            record.Destroy()
            bg_recordings[name] = None

        self.step("Stop Live and RB")
        gw_live1.Stop()
        gw_live1.Destroy()
        gw_rb.StopVFile("RB_EventA")
        gw_rb.Stop()
        gw_rb.Destroy()


    def tests_HN_VER_1091_MSCQ1070272_Fullstack_RASP_Scenario(self):
        '''
        Scenario:
        1.	Open, Prepare, Run connection 1
        2.	Open, Prepare, Run connection 2 shared with connection 1
        3.	Free, Prepare, Close of connection 2
        4.	Open, Prepare, Run of connection 3 shared with connection 1
        Expected results:
        1.	Step 4 succeeds
        Actual results:
        1.	Open succeeds and Prepare of step 4 fails due to improper closing of connection 2
        '''
        pass
    
    def test_HN_VER_1092_MSCQ123456_DMS_TruncateProblem_Scenario(self, service=None, time_in_sec=30):
        '''
        Start live (MCM handle 1)
        Start shared recording (MCM handle 2)
        Start 2 vfiles (booked and RB)
        Vfile 1 (booked) is finished
        A few hundred ms pass
        Vfile 2 (RB) is closed and thus shrec is closed (deviceman_stop/free/close is called)
        Stop live
        '''

        if service is None: service = MSL_MASTER_SRV_2
        MslSystem.SetActivityState("PVR")

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        self.step("Start Recording on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.StartVFile("EventA")
        rec1.StartVFile("EventB")
        rec1.Run()

        MslSystem.Wait(time_in_sec)

        rec1.StopVFile("EventA")
        MslSystem.Wait(5)

        self.step("Stop the recording")
        rec1.StopVFile("EventB")
        rec1.Stop()
        rec1.Destroy()

        MslSystem.Wait(30)

        self.step("Stop the Network Live")
        live1.Stop()
        live1.Destroy()

        self.step("Playback the recordings")
        play = PlaybackConnection("EventA",service)
        play.Run()
        play.SetSpeed(2000)
        play.WaitForEOCI(time_in_sec + 20, "EOF")
        play.SetSpeed(-2000)
        MslSystem.Wait(1)
        play.SetSpeed(2000)
        play.WaitForEOCI(time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

        play = PlaybackConnection("EventB",service)
        play.Run()
        play.SetSpeed(2000)
        play.WaitForEOCI(time_in_sec + 20, "EOF")
        play.SetSpeed(-2000)
        MslSystem.Wait(1)
        play.SetSpeed(2000)
        play.WaitForEOCI(time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

        play = RemotePlaybackConnection("EventA" ,client="CL1",
            cmd_id=0x1234, uri_tag=0x1111)
        play.Prepare(service)
        play.Run()
        play.WaitForEOCI(time_in_sec + 20, "EOF")
        play.Stop()
        play.Destroy()

    def test_HN_VER_1093_MSCQ123456_DMS_Rewind_after_BOF(self, service=None, time_in_sec=9*60):
        '''
        anthoer problem rasied by DMS
        '''
        if service is None: service = MSL_MASTER_SRV_2
        
        MslSystem.SetActivityState("PVR")

        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1",
            cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        self.step("Start Recording on Gateway", "Recording starts")
        rec1 = RecordConnection("rec1", service)
        rec1.StartVFile("EventA")
        rec1.StartVFile("EventB")
        rec1.Run()

        MslSystem.Wait(time_in_sec)

        rec1.StopVFile("EventA")
        MslSystem.Wait(5)

        self.step("Stop the recording")
        rec1.StopVFile("EventB")
        rec1.Stop()
        rec1.Destroy()

        MslSystem.Wait(5)

        self.step("Stop the Network Live")
        live1.Stop()
        live1.Destroy()

        self.step("Playback the recordings")
        play = RemotePlaybackConnection("EventA" ,client="CL1",
            cmd_id=0x1234, uri_tag=0x1111)
        play.Prepare(service)
        play.Run()
        self.step("Changing speeds")
        speeds = [2000, 6000, 12000, 30000, 12000, 6000, 2000, 0,
                  1000, -2000, -6000, -12000, -30000, -12000, -6000, -2000,
                  0, 500, 6000, 30000]
        for speed in speeds:
            MslSystem.Wait(5)
            self.step("Setting speed to %d" % speed)
            play.SetSpeed(speed)
        play.WaitForEOCI((time_in_sec / 30) + 20, "EOF")

        self.step("Touch EOF with smooth Trickplay")
        play.SetSpeed(0)
        speeds = [-2000, 0, 2000]
        for speed in speeds:
            MslSystem.Wait(5)
            self.step("Setting speed to %d" % speed)
            play.SetSpeed(speed)
        play.WaitForEOCI(time_in_sec + 20, "EOF")

        self.step("Touch BOF with I-Frame Trickplay")
        play.SetSpeed(0)
        play.SetSpeed(-30000)
        MslSystem.Wait(5)
        play.WaitForEOCI((time_in_sec / 30) + 20, "BOF")

        self.step("Play the whole playback again")
        play.SetSpeed(1000)
        play.WaitForEOCI(time_in_sec + 20, "EOF")


        play.Stop()
        play.Destroy()

class WP1386_SharingMatrixTests(MslTestCase):
    '''
        NOTE: those test are generated please don't manually edit them
    '''
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\06_WP1386_Connection_Sharing"

    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1020_Sharing_REC1_LIVE1(self, channels=None, time_in_sec=30):
        channels = None
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=2 ========")

        service = channels["1"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["0"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service=service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()


    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1021_Sharing_LIVE1_REC1(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=4 ========")

        service = channels["1"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()



    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1022_Sharing_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=5 ========")

        service = channels["0"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["0"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()



    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1023_Sharing_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=6 ========")

        service = channels["0"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["1"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()



    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1024_Sharing_REC1_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=7 ========")

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["0"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["0"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()



    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1025_Sharing_REC1_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=8 ========")

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["1"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["0"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()



    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1026_Sharing_REC1_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=10 ========")

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["1"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["1"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()



    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1027_Sharing_REC1_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=11 ========")

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["1"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["2"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()



    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1028_Sharing_LIVE1_REC1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=12 ========")

        service = channels["0"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["0"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()



    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1029_Sharing_LIVE1_REC1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=14 ========")

        service = channels["0"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["1"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()


    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1030_Sharing_LIVE1_REC1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=15 ========")

        service = channels["0"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["1"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["1"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()


    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1031_Sharing_LIVE1_LIVE2_REC1(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=17 ========")

        service = channels["0"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["0"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1032_Sharing_REC1_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=22 ========")

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["1"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["0"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()


    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1033_Sharing_REC1_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=23 ========")

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["1"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["2"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()

    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1034_Sharing_REC1_REC2_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=30 ========")

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["1"]
        self.step("Start Recording on Gateway [ rec2 ]", "Recording starts")
        rec2 = RecordConnection("rec2", service=service)
        rec2.StartVFile("EventA-rec2")
        rec2.Run()

        service = channels["2"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["3"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the recording [ rec2 ]")
        rec2.StopVFile("EventA-rec2")
        rec2.Stop()
        rec2.Destroy()

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()

    @test_attributes(implemented=True,
            projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_1035_Sharing_REC1_REC2_LIVE1_LIVE2(self, channels=None, time_in_sec=30):
        if not channels:
            channels = {
                '1': MSL_MASTER_SRV_2,
                '0': MSL_MASTER_SRV_1,
                '3': MSL_MASTER_SRV_18,
                '2': MSL_MASTER_SRV_3,
            }

        self.step(" ========= Start Test id=32 ========")

        service = channels["0"]
        self.step("Start Recording on Gateway [ rec1 ]", "Recording starts")
        rec1 = RecordConnection("rec1", service=service)
        rec1.StartVFile("EventA-rec1")
        rec1.Run()

        service = channels["1"]
        self.step("Start Recording on Gateway [ rec2 ]", "Recording starts")
        rec2 = RecordConnection("rec2", service=service)
        rec2.StartVFile("EventA-rec2")
        rec2.Run()

        service = channels["0"]
        self.step("Start Live on Client1", "Video is OK")
        live1 = RemoteLiveConnection("CL1_Live", service, client="CL1", cmd_id=0x0001, uri_tag=0x1111)
        live1.Run()

        service = channels["0"]
        self.step("Start Live on Client2", "Video is OK")
        live2 = RemoteLiveConnection("CL2_Live", service, client="CL2", cmd_id=0x0002, uri_tag=0x2222)
        live2.Run()

        self.step("Wait for %ssec" % str(time_in_sec))
        MslSystem.Wait(time_in_sec)

        self.step("Stop the recording [ rec1 ]")
        rec1.StopVFile("EventA-rec1")
        rec1.Stop()
        rec1.Destroy()

        self.step("Stop the recording [ rec2 ]")
        rec2.StopVFile("EventA-rec2")
        rec2.Stop()
        rec2.Destroy()

        self.step("Stop the Network Live [ live1 ]")
        live1.Stop()
        live1.Destroy()

        self.step("Stop the Network Live [ live2 ]")
        live2.Stop()
        live2.Destroy()



