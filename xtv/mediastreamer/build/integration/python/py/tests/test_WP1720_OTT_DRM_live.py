from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes
# 1707 - Clear
# 1720 - DRM live
    
class WP1720_Tests(MslTestCase):
    
    @staticmethod
    def td_path():
        # TODO
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\00_WP1301_Playback_On_Client"

    def test_OTT_ABR_0001_Live(self, time_in_sec=180, service=None):
        MslSystem.SkipIfDefined('NO_WP1720')
        if service is None: service = MSL_MASTER_SRV_161

        self.step("Start ABR live")
        abrlive= AbrLiveConnection("live", service)
        abrlive.Prepare()
        abrlive.Run()
        MslSystem.Wait(time_in_sec)
        abrlive.Stop()
        abrlive.Destroy()

    def test_OTT_ABR_0002_Live_Pause_Resume(self, time_in_sec=60, service=None):
        MslSystem.SkipIfDefined('NO_WP1720')

        if service is None: service = MSL_MASTER_SRV_161

        self.step("Start ABR live")
        abrlive= AbrLiveConnection("live", service)
        abrlive.Prepare()
        abrlive.Run()
        MslSystem.Wait(time_in_sec)
        self.step("Pause ABR live")
        abrlive.SetSpeed(0)
        MslSystem.Wait(time_in_sec)
        self.step("Resume ABR live")
        abrlive.SetSpeed(1000)
        MslSystem.Wait(time_in_sec)
        self.step("Pause ABR live")
        abrlive.SetSpeed(0)
        MslSystem.Wait(time_in_sec)
        abrlive.Stop()
        abrlive.Destroy()
        
    def test_OTT_ABR_0003_Live_SetPosition(self, time_in_sec=60, service=None):
        MslSystem.SkipIfDefined('NO_WP1720')

        if service is None: service = MSL_MASTER_SRV_161

        self.step("Start ABR live")
        abrlive= AbrLiveConnection("live", service)
        abrlive.Prepare()
        abrlive.Run()
        MslSystem.Wait(time_in_sec)

        self.step("Set Position to BOF")
        abrlive.SetPosition(0)
        MslSystem.Wait(5)

        self.step("Set Position to 5sec from BOF")
        abrlive.SetPosition(5000)
        MslSystem.Wait(5)

        self.step("Set Position to BOF")
        abrlive.SetPosition(0)
        MslSystem.Wait(10)

        self.step("Set Position to 0sec from current")
        abrlive.SetPosition(0, relative_to=MSM_REF_POINT_CURRENT)
        MslSystem.Wait(5)

        self.step("Set Position to -5sec from current")
        abrlive.SetPosition(-5000, relative_to=MSM_REF_POINT_CURRENT)
        MslSystem.Wait(5)

        self.step("Set Position to 5sec from current")
        abrlive.SetPosition(5000, relative_to=MSM_REF_POINT_CURRENT)
        MslSystem.Wait(5)
        abrlive.Stop()
        abrlive.Destroy()

    def test_OTT_ABR_0004_Live_GetPosition(self, time_in_sec=60, service=None):
        MslSystem.SkipIfDefined('NO_WP1720')

        if service is None: service = MSL_MASTER_SRV_161

        self.step("Start ABR live_GetPosition")
        abrlive= AbrLiveConnection("live", service)
        abrlive.Prepare()
        abrlive.Run()
        MslSystem.Wait(time_in_sec)

        self.step("Get position")
        self.step("position = %.2f milli seconds" % abrlive.GetPosition())

        self.step("Set Position to BOF")
        abrlive.SetPosition(0)
        MslSystem.Wait(5)

        self.step("Get position")
        self.step("position = %.2f milli seconds" % abrlive.GetPosition()) 

        abrlive.Stop()
        abrlive.Destroy()
    
    def test_OTT_ABR_0005_Live_BandwidthLimit(self, service=None, limit_kbps="30"):
        """
        Limit the network bandwidth a bit more then the stream bit-rate [101%],
        check that video is running OK
        """
        MslSystem.SkipIfDefined('NO_WP1720')

        if service is None: service = MSL_MASTER_SRV_161


        self.step("Start ABR Live- BandwidthLimit")
        abrlive= AbrLiveConnection("live", service)
        abrlive.Prepare()
        abrlive.Run()
        MslSystem.Wait(30)

        self.step("Limit the Network bandwidth")
        print MslSystem.NetworkBandwidthLimit("ABRS", "GW", limit_kbps=limit_kbps, protocol="TCP")
        MslSystem.Wait(60)
        self.step("Network bandwidth- Reset to default")
        MslSystem.NetworkResetToDefaults()

        MslSystem.Wait(60)

        abrlive.Stop()
        abrlive.Destroy()
        
    def test_OTT_ABR_0006_ChannelChange(self, time_in_sec=60, service=None):
        MslSystem.SkipIfDefined('NO_WP1720')
        if service is None: service = MSL_MASTER_SRV_161

        self.step("Start ABR live channel1")
        abrlive= AbrLiveConnection("live", service)
        abrlive.Prepare()
        abrlive.Run()
        MslSystem.Wait(time_in_sec)
        abrlive.Stop()
        abrlive.Destroy()
        
        self.step("Start ABR live channel2")
        abrlive2= AbrLiveConnection("live", service)
        abrlive2.Prepare()
        abrlive2.Run()
        MslSystem.Wait(time_in_sec)
        abrlive2.Stop()
        abrlive2.Destroy()

    
