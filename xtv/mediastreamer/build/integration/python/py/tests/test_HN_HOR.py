import json 
import os.path
from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

import logging, logging.config

logger = logging.getLogger("MSL")


class Horizontal_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Horizontal(HN_HOR)\\10_Regression"
    '''
    @test_attributes(implemented=True,
          projects='UPC_GW',
    )
    def test_codecs_regression(self):
        S204 = "http://10.43.49.8/NDS_Content/NDS_Transcoded_Content/S204/"
        S202 = "http://10.43.49.8/NDS_Content/NDS_Transcoded_Content/S202/"
        codecs=dict(
            MPEG1_FAAC_00 = dict(uri=S204 + "5min_mpeg1video_libfaac_S204.ts",
                duration=30),
            # Mpeg1 with FAAC , what's 1000000 means ???
            MPEG1_FAAC_01 = dict(uri=S202 + "5min_mpeg1video_libfaac_S202_1000000.ts",
                duration=30)
        )

        for key, value in codecs.items():
            self.step("Playback Codec [%s]" % key, "Video OK")
            play = HorizontalPlaybackConnection(key, value['uri'])
            play.Prepare()
            play.Run()
            MslSystem.Wait(value['duration'])
            play.Stop()
            play.Destroy()
    '''

    def test_DLNA_Certification_Playback(self):
        """
            Check that Horizontal Playback is working, and EOCI/BOF is arriving
            on all the DLNA certification content
        """    
        URL = "http://10.43.49.8/DLNAVideoReferenceContent/%s/%s"
        codecs = json.loads(open(os.path.join(os.path.dirname(__file__), 'data', 'DLNA_Cert_content.json')).read())
        
        cerberus = MslSystem.GetCerberusServer()
        content_path = os.path.join ( os.path.abspath( os.getenv("STREAM_STORE", "")), "content", "sample.mpg")
        uri = str( cerberus.addContent( content_path ) )

        self.step("Playback of content from Cerberus", "Video OK")
        play = HorizontalPlaybackConnection("Cerbrus", uri)
        play.Prepare()
        play.Run()
        play.WaitForEOCI(50, "EOF")
        play.Stop()
        play.Destroy()

        for filename, data in codecs.items():
            self.step("Playback of {filename} ({Video Codec} {Video Resolution} "
                      "{Type} {Audio Codec})".format(filename=filename, **data), "Video OK")
            uri = str(URL % (data['Format'], filename))
            play = HorizontalPlaybackConnection(filename, uri)
            play.Prepare()
            play.Run()
            play.WaitForEOCI(int(data['Duration']) + 10, "EOF")
            play.Stop()
            play.Destroy()

    def test_DLNA_Certification_TrickModes(self):
        """
            Check that TrickModes on Horizontal Playback is working, and EOCI is arriving
            on all the DLNA certification content
        """    

        URL = "http://10.43.49.8:8080/media/big/Media_Content/DLNAVideoReferenceContent/%s/%s"
        codecs = json.loads(open(os.path.join(os.path.dirname(__file__), 'data', 'DLNA_Cert_content.json')).read())
        ff_trickmodes = [ 2000, 6000, 12000, 30000 ]
        for filename, data in codecs.items()[1:]:
            if not data.get("Working", True):
                self.step("Skipping {filename} ({Video Codec} {Video Resolution} "
                      "{Type} {Audio Codec})".format(filename=filename, **data))
                continue

            self.step("Start Playback of {filename} ({Video Codec} {Video Resolution} "
                      "{Type} {Audio Codec})".format(filename=filename, **data), "Video OK")
            uri = str(URL % (data['Format'], filename))
            play = HorizontalPlaybackConnection(filename, uri)
            play.Prepare()
            play.Run()
            for speed in ff_trickmodes:
                self.step("Change Speed to %d" % speed) 
                play.SetSpeed(speed)
                self.step("Wait for EOCI/EOF")
                # 1000.0 / speed * record_time + 5 sec
                # 1000.0 / 500 * 60 + 5 = 125 sec
                time_to_wait = int(1000.0 / speed * int(data['Duration']) + 30)
                play.WaitForEOCI(time_to_wait, "EOF")
                
                play.SetSpeed(0)
                self.step("Change Speed to %d" % -speed)
                play.SetSpeed(int(-speed))
                self.step("Wait for EOCI/BOF")
                play.WaitForEOCI(time_to_wait + 10, "BOF")

            play.Stop()
            play.Destroy()

