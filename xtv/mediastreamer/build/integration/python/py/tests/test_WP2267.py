from connections import *
from connections.transcoding import TranscodePlaybackConnection, TestClient, CerberusClient
from server import *
from nose.plugins.attrib import attr as test_attributes

# This class contain all WP2267 - [Clear Recording Trasncoding to Client] test cases
class WP2267_Tests(MslTestCase):
    
    contentIndex = 0 # content index to use in tests
    @test_attributes(implemented=True,
          projects='CANALD;GET',
    )
    def test_TRANSCODE_0001_Trasncode_to_client(self, service=None):
        
        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)

        MslSystem.SkipIfDefined('NO_WP2267')

        MslSystem.SetActivityState("PVR")
    
        self.step("Make a 30sec Recording", "Record is OK")
        self.service_recording("EventA", 30, service=service)
        

        play = TranscodePlaybackConnection("EventA", 0)
        #TODO: add the call to client to connect
        client = TestClient(play.GetUrl())
        client.Prepare()

        play.Prepare()
        play.Run()

        MslSystem.Wait(40)
        
        play.Stop()
        play.Destroy()

    def test_TRANSCODE_0002_Trascode_to_Cerberus(self, service=None):
        
        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        MslSystem.SkipIfDefined('NO_WP2267')

        MslSystem.SetActivityState("PVR")

        self.step("Make a 30sec Recording", "Record is OK")
        self.service_recording("EventA", 30, service=service)


        play = TranscodePlaybackConnection("EventA", 0)
        #TODO: add the call to client to connect
        client = CerberusClient(play.GetUrl())
        client.Prepare()

        play.Prepare()
        play.Run()
        client.Run()

        MslSystem.Wait(40)

        play.Stop()
        play.Destroy()


    def test_TRANSCODE_0003_Trascode_Ongoing_Recdoring_to_Cerberus(self, service=None):

        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        MslSystem.SkipIfDefined('NO_WP2267')

        MslSystem.SetActivityState("PVR")

        self.step("Start Recording", "Record starts OK")
        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile("EventA")
        rec1.Run()

        self.step("Start Live Transcoding")
        play = TranscodePlaybackConnection("EventA", 0)
        #TODO: add the call to client to connect
        self.step("This is the URL:%s" % play.GetUrl())

        play.Prepare()
        play.Run()

        MslSystem.Wait(120)
        
        self.step("Stop Transcoding")
        play.Stop()
        play.Destroy()
        self.step("Stop Recording")
        rec1.Stop()
        rec1.Destroy()

    def test_TRANSCODE_0005_Client_Stop(self, service=None):

        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        MslSystem.SkipIfDefined('NO_WP2267')

        MslSystem.SetActivityState("PVR")

        self.step("Make a 30sec Recording", "Record is OK")
        self.service_recording("EventA", 30, service=service)

        self.step("Start Transcoding Playback")
        play = TranscodePlaybackConnection("EventA", 0)
        #TODO: add the call to client to connect
        client = CerberusClient(play.GetUrl())
        client.Prepare()

        play.Prepare()
        play.Run()
        client.Run()

        MslSystem.Wait(10)

        self.step("Stoping the client")
        client.Stop()

        self.step("Wait for MSSI before closeing transcoding")
        play.WaitForMSSI(type="FREEZE", timeout=30)

        play.Stop()
        play.Destroy()



    def test_TRANSCODE_0006_Trascode_to_Cerberus_Loop(self, service=None, iterations=3):

        if service is None: service = MSL_MASTER_SRV_1
        service = self.get_parameter("service", service)
        iterations = self.get_parameter("iterations", iterations)
        MslSystem.SkipIfDefined('NO_WP2267')

        MslSystem.SetActivityState("PVR")

        self.step("Make a 30sec Recording", "Record is OK")
        self.service_recording("EventA", 30, service=service)


        for i in range(iterations):
            self.step("Start Transcoding Playback [%d]" % i)
            play = TranscodePlaybackConnection("EventA", 0)
            #TODO: add the call to client to connect
            client = CerberusClient(play.GetUrl())
            client.Prepare()

            play.Prepare()
            play.Run()
            client.Run()

            MslSystem.Wait(40)
            
            play.Stop()
            play.Destroy()
            client.Stop()
