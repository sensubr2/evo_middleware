from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

class WP1305_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\01_WP1305_Live_On_Client"

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_0101_MSL_Live_OneClient(self, time_in_sec=60, service=None, wait_for_decoding=True):
        '''
        Live one Client

        Setup: one Client one Gateway connected. Stream: Harmonizer Kit RF stream MPEG2

        Sequence:
            GW_Create
            GW_Prepere
            GW_Run
            CL_Create
        CL_Prepere
        Wait for GW Running
        CL_Run

        Script:
        LiveOnClient.lrs
        '''
        if service is None: service = MSL_MASTER_SRV_1

        self.step("Start Live on Client", "Video is OK")
        live = RemoteLiveConnection("CL1_live1", service, client="CL1", wait_for_decoding=wait_for_decoding)
        live.Prepare()
        live.Run()
        MslSystem.Wait(time_in_sec)
        live.Stop()
        live.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    
    @extend_docstring(test_HN_VER_0101_MSL_Live_OneClient)
    def test_0001A_live_MPEG2_HighBitrate_MPEG4_MediumBitrate(self):
        '''{0}
        on MPEG4 Medium Bitrate channel'''
        service = MSL_MASTER_SRV_31
        self.test_HN_VER_0101_MSL_Live_OneClient(service=service)
        
    @extend_docstring(test_HN_VER_0101_MSL_Live_OneClient)
    def test_0001B_live_MPEG2_HighBitrate_MPEG2_HighBitrate(self):
        '''{0}
        on MPEG2 High Bitrate channel'''
        service = MSL_MASTER_SRV_11
        self.test_HN_VER_0101_MSL_Live_OneClient(service=service)

    @extend_docstring(test_HN_VER_0101_MSL_Live_OneClient)
    def test_0001C_live_AudioOnly(self):
        '''{0}
        on Audio Only'''
        service = MSL_MASTER_SRV_146
        self.test_HN_VER_0101_MSL_Live_OneClient(service=service, wait_for_decoding=False)
    

    def test_HN_VER_0102_MSL_Live_OneClient_Gateway_Same_Content(self, time_in_sec=60, service=None):
        if service is None: service = MSL_MASTER_SRV_1

        self.step("Start Live on Gateway", "Video is OK")
        gw_live = LiveConnection("live", service)
        gw_live.Run()

        self.step("Start Live on Client", "Video is OK")
        cl_live = RemoteLiveConnection("CL1_live2", service, client="CL1",
                                       cmd_id=0x0001, uri_tag=0x1111)

        cl_live.Prepare()
        cl_live.Run()
        MslSystem.Wait(time_in_sec)
        gw_live.Stop()
        cl_live.Stop()
        cl_live.Destroy()
        gw_live.Destroy()

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_0106_MSL_Live_OneClient_AudioOnly(self, time_in_sec=60, service=None):
        if service is None: service = MSL_MASTER_SRV_17
        self.test_HN_VER_0101_MSL_Live_OneClient(time_in_sec, service)

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
    def test_HN_VER_0110_MSL_Live_TwoClients_GW_DifferentChannels(self, time_in_sec=60, services=None):
        if services is None:
            services = [ MSL_MASTER_SRV_1 , MSL_MASTER_SRV_2, MSL_MASTER_SRV_3 ]

        self.step("Start Live on Gateway", "Video OK")
        gw_live = LiveConnection("live1", services[0])
        gw_live.Prepare()
        gw_live.Run()

        self.step("Start Live on Client1", "Video OK")
        live1 = RemoteLiveConnection("CL1_live1", services[1], client="CL1", cmd_id=0x1234, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        self.step("Start Live on Client2", "Video OK")
        live2 = RemoteLiveConnection("CL2_live1", services[2], client="CL2", cmd_id=0x5678 ,uri_tag=0x2222)
        live2.Prepare()
        live2.Run()

        MslSystem.Wait(time_in_sec)

        self.step("Stop Live on GW and Clients")
        live1.Stop()
        live2.Stop()
        gw_live.Stop()
        live1.Destroy()
        live2.Destroy()
        gw_live.Destroy()


    def test_20_network_live_GW_live_HD(self):
        gw_live = LiveConnection("live", MSL_MASTER_SRV_33)
        cl_live = RemoteLiveConnection("CL1_live1", MSL_MASTER_SRV_33, gateway="GW", client="CL1")
        gw_live.Prepare()
        cl_live.Prepare()
        gw_live.Run()
        cl_live.Run()
        MslSystem.Wait(30)
        cl_live.Stop()
        gw_live.Stop()
        cl_live.Destroy()
        gw_live.Destroy()

    def test_08_network_live_2clients_and_gateway(self):
        gw_live = LiveConnection("live1", MSL_MASTER_SRV_18)
        gw_live.Prepare()
        gw_live.Run()

        live1 = RemoteLiveConnection("CL1_live1", MSL_MASTER_SRV_1, client="CL1", cmd_id=1234, uri_tag=0x1111)
        live1.Prepare()
        live1.Run()

        live2 = RemoteLiveConnection("CL2_live1", MSL_MASTER_SRV_2, client="CL2", cmd_id=5678 ,uri_tag=0x2222)
        live2.Prepare()
        live2.Run()

        MslSystem.Wait(60)
        live1.Stop()
        live2.Stop()
        gw_live.Stop()
        live1.Destroy()
        live2.Destroy()
        gw_live.Destroy()
    
    def test_HN_VER_0104_MSL_Live_4Clients(self):
        service = MSL_MASTER_SRV_1
        
        clients = self.get_client_list()

        connection = []
        cm_id = 0x1111
        for client in clients:
            self.step("Start Live Viewing on %s" % client, "Video OK")
            live = RemoteLiveConnection("%s_live" % client, service, client=client, cmd_id=cm_id)
            cm_id += 1
            live.Prepare()
            live.Run()
            connection.append(live)

        MslSystem.Wait(20)
        
        for i, live in enumerate(connection):
            self.step("Stop Live Viewing on %s" % clients[i])
            live.Stop()
            live.Destroy()
