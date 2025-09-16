from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes
# 1707 - Clear
# 1720 - 
# 1725 - Vod

vod_assets = [
 dict( 
    asset_id="B000223892U0-C",
    scramble=False, 
    url="http://10.62.202.15/OTT/B000223892U0-C/B000223892U0-C.ptr",
  ),
  dict( 
    asset_id="B000223892U0-AES",
    scramble=True, 
    url="http://10.62.202.15/OTT/B000223892U0-AES/B000223892U0-AES.ptr",
    hfecm="053E01040000000102104230303032323338393255302D414553040200140320E337F4505686142791E336AC472C06BD642141335202A49FFBEF18541BE84CEA00",
  ),
  dict( 
    asset_id="B000223892U0-C",
    scramble=True, 
    url="http://10.62.202.15/OTT/B000231634U0-AES/B000231634U0-AES.ptr",
    hfecm="053E01040000000102104230303032333136333455302D414553040200150320B5984DFE40D881F60EF00648B5D30377119DA56C22B9992A3DB4CA84E1312B1700",
  ),
]
def format_vod_url(asset):
    if asset['scramble']:
        url_soruce = '{url}?asset_id={asset_id}&HFECM={hfecm}'.format(**asset)
    else:
        url_soruce = '{url}?asset_id={asset_id}'.format(**asset)
    return url_soruce
    
class WP1707_Tests(MslTestCase):
    
    @staticmethod
    def td_path():
        # TODO
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\00_WP1301_Playback_On_Client"

    @test_attributes(implemented=True,
          projects='UPC_GW;UPC_IPC',
    )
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

    @test_attributes(implemented=True,
                     projects='UPC_GW;UPC_IPC',
                     )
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

    @test_attributes(implemented=True,
                     projects='UPC_GW;UPC_IPC',
                     )
    def test_OTT_ABR_0003_VOD(self, time_in_sec=100, service=None):
        MslSystem.SkipIfDefined('NO_WP1720')

        if service is None: service = MSL_MASTER_SRV_162
        self.step("Start ABR VOD")
        #abrvod= AbrVodConnection("vod", url_source=format_vod_url(vod_assets[1]))
        abrvod= AbrVodConnection("vod", service)
        abrvod.Prepare()
        abrvod.Run()
        MslSystem.Wait(time_in_sec)
        abrvod.Stop()
        abrvod.Destroy()

    def test_OTT_ABR_0004_VOD_Pause_Resume(self, time_in_sec=60, service=None):
        MslSystem.SkipIfDefined('NO_WP1720')

        if service is None: service = MSL_MASTER_SRV_162

        self.step("Start ABR VOD")
        abrlive= AbrLiveConnection("vod", url_soruce="vod://OTT/B000231634U0-AES/B000231634U0-AES.ptr?asset_id=B000231634U0-AES/053E01040000000102104230303032323338393255302D414553040200140320E337F4505686142791E336AC472C06BD642141335202A49FFBEF18541BE84CEA00")
        abrlive.Prepare()
        abrlive.Run()
        MslSystem.Wait(time_in_sec)
        self.step("Pause ABR VOD")
        abrlive.SetSpeed(0)
        MslSystem.Wait(time_in_sec)
        self.step("Resume ABR VOD")
        abrlive.SetSpeed(1000)
        MslSystem.Wait(time_in_sec)
        abrlive.Stop()
        abrlive.Destroy()

    @test_attributes(implemented=True,
                         projects='UPC_GW;UPC_IPC',
                         )
    def test_OTT_ABR_0005_Live_SetPosition(self, time_in_sec=60, service=None):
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

    @test_attributes(implemented=True,
                     projects='UPC_GW;UPC_IPC',
                     )
    def test_OTT_ABR_0006_Live_GetPosition(self, time_in_sec=60, service=None):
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
    
    def test_OTT_ABR_0007_Live_BandwidthLimit(self, service=None, limit_kbps="300"):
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

    
