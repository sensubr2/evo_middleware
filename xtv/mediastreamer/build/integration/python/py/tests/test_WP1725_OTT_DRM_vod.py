from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes
# 1707 - Clear
# 1720 - drm live
# 1725 - Vod

vod_assets = [
 dict( 
    asset_id="B000223892U0-C",
    scrambled=False, 
    url="http://10.62.202.15/OTT/B000223892U0-C/B000223892U0-C.ptr",
  ),
  dict( 
    asset_id="B000223892U0-AES",
    scrambled=True, 
    url="http://10.62.202.15/OTT/B000223892U0-AES/B000223892U0-AES.ptr",
    hfecm="053E01040000000102104230303032323338393255302D414553040200140320E337F4505686142791E336AC472C06BD642141335202A49FFBEF18541BE84CEA00",
  ),
  dict( 
    asset_id="B000231634U0-AES",
    scrambled=True, 
    url="http://10.62.202.15/OTT/B000231634U0-AES/B000231634U0-AES.ptr",
    hfecm="053E01040000000102104230303032333136333455302D414553040200150320B5984DFE40D881F60EF00648B5D30377119DA56C22B9992A3DB4CA84E1312B1700",
  ),
  dict( 
    asset_id="B000223892U0-AES",
    scrambled=True, 
    url="http://10.62.202.15/OTT/B000223892U0-AES/B000223892U0-AES.ptr",
    hfecm="05230104000004D202114230303032323338393255302D414553200308000000000000000000",
  ),
]
def format_vod_url(asset):
    if asset['scrambled']:
        url_soruce = '{url}?asset_id={asset_id}&HFECM={hfecm}'.format(**asset)
    else:
        url_soruce = '{url}?asset_id={asset_id}'.format(**asset)
    return url_soruce
    
class WP1725_Tests(MslTestCase):
    
    @staticmethod
    def td_path():
        # TODO
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\00_WP1301_Playback_On_Client"

    def test_OTT_ABR_0001_VOD(self, time_in_sec=100, service=None):
        MslSystem.SkipIfDefined('NO_WP1725')

        if service is None: service = MSL_MASTER_SRV_162
        self.step("Start ABR VOD")
        abrvod= AbrVodConnection("vod", url_source=format_vod_url(vod_assets[1]))
        #abrvod= AbrVodConnection("vod", service)
        abrvod.Prepare()
        abrvod.Run()
        MslSystem.Wait(time_in_sec)
        abrvod.Stop()
        abrvod.Destroy()
        
    def test_OTT_ABR_0002_VOD_clear(self, time_in_sec=100, service=None):
        MslSystem.SkipIfDefined('NO_WP1725')

        if service is None: service = MSL_MASTER_SRV_162
        self.step("Start ABR VOD")
        abrvod= AbrVodConnection("vod", url_source=format_vod_url(vod_assets[0]))
        #abrvod= AbrVodConnection("vod", service)
        abrvod.Prepare()
        abrvod.Run()
        MslSystem.Wait(time_in_sec)
        abrvod.Stop()
        abrvod.Destroy()

    def test_OTT_ABR_0003_VOD_Pause_Resume(self, time_in_sec=60, service=None):
        MslSystem.SkipIfDefined('NO_WP1725')

        if service is None: service = MSL_MASTER_SRV_162

        self.step("Start ABR VOD")
        abrvod= AbrVodConnection("vod", url_source=format_vod_url(vod_assets[1]))
        abrvod.Prepare()
        abrvod.Run()
        MslSystem.Wait(time_in_sec)
        self.step("Pause ABR VOD")
        abrvod.SetSpeed(0)
        MslSystem.Wait(time_in_sec)
        self.step("Resume ABR VOD")
        abrvod.SetSpeed(1000)
        MslSystem.Wait(time_in_sec)
        abrvod.Stop()
        abrvod.Destroy()

    def test_OTT_ABR_0004_VOD_SetPosition(self, time_in_sec=60, service=None):
        MslSystem.SkipIfDefined('NO_WP1725')

        if service is None: service = MSL_MASTER_SRV_162

        self.step("Start ABR vod")
        abrvod= AbrVodConnection("vod", url_source=format_vod_url(vod_assets[1]))
        abrvod.Prepare()
        abrvod.Run()
        MslSystem.Wait(time_in_sec)

        self.step("Set Position to BOF")
        abrvod.SetPosition(0)
        MslSystem.Wait(5)

        self.step("Set Position to 5sec from BOF")
        abrvod.SetPosition(5000)
        MslSystem.Wait(5)

        self.step("Set Position to BOF")
        abrvod.SetPosition(0)
        MslSystem.Wait(10)

        self.step("Set Position to 0sec from current")
        abrvod.SetPosition(0, relative_to=MSM_REF_POINT_CURRENT)
        MslSystem.Wait(5)

        self.step("Set Position to -5sec from current")
        abrvod.SetPosition(-5000, relative_to=MSM_REF_POINT_CURRENT)
        MslSystem.Wait(5)

        self.step("Set Position to 5sec from current")
        abrvod.SetPosition(5000, relative_to=MSM_REF_POINT_CURRENT)
        MslSystem.Wait(5)
        abrvod.Stop()
        abrvod.Destroy()
        
    def test_OTT_ABR_0005_VOD_GetPosition(self, time_in_sec=60, service=None):
        MslSystem.SkipIfDefined('NO_WP1725')

        if service is None: service = MSL_MASTER_SRV_162

        self.step("Start ABR vod_GetPosition")
        abrvod= AbrVodConnection("vod", url_source=format_vod_url(vod_assets[1]))
        abrvod.Prepare()
        abrvod.Run()
        MslSystem.Wait(time_in_sec)

        self.step("Get position")
        self.step("position = %.2f milli seconds" % abrvod.GetPosition())

        self.step("Set Position to BOF")
        abrvod.SetPosition(0)
        MslSystem.Wait(5)

        self.step("Get position")
        self.step("position = %.2f milli seconds" % abrvod.GetPosition()) 

        abrvod.Stop()
        abrvod.Destroy()
    
    def test_OTT_ABR_0006_VOD_BandwidthLimit(self, service=None, limit_kbps="30"):
        '''
        Limit the network bandwidth a bit more then the stream bit-rate [101%],
        check that video is running OK
        '''
        MslSystem.SkipIfDefined('NO_WP1725')

        if service is None: service = MSL_MASTER_SRV_162

        self.step("Start ABR vod- BandwidthLimit")
        abrvod= AbrVodConnection("vod", url_source=format_vod_url(vod_assets[1]))
        abrvod.Prepare()
        abrvod.Run()
        MslSystem.Wait(30)

        self.step("Limit the Network bandwidth")
        print MslSystem.NetworkBandwidthLimit("ABRS", "GW", limit_kbps=limit_kbps, protocol="TCP")
        MslSystem.Wait(60)
        self.step("Network bandwidth- Reset to default")
        MslSystem.NetworkResetToDefaults()

        MslSystem.Wait(60)

        abrvod.Stop()
        abrvod.Destroy()

    def test_OTT_ABR_0007_VOD_WaitForEOCI(self):
        '''
        Start OTT ABR VOD, and wait til EOF is reached, then stop the playback
        The test plays all the contents defines in smooth_streaming_data.py
        '''
        MslSystem.SkipIfDefined('NO_WP1725')
        
        self.step("Start ABR VOD")
        abrvod= AbrVodConnection("vod", url_source=format_vod_url(vod_assets[1]))
        abrvod.Prepare()
        abrvod.Run()
        self.step("Wait For EOCI/EOF")
        abrvod.WaitForEOCI(item['duration'] + 30, "EOF")
        self.step("EOCI arrived, Stop & Destroy MC")
        #MslSystem.Wait(time_in_sec)
        abrvod.Stop()
        abrvod.Destroy()
    
