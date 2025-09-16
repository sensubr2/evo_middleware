from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes
from smooth_streaming_data import content

# This class contain all WP2224 - [Smooth Streaming VOD] test cases
class WP2224_Tests(MslTestCase):

    contentIndex = 0 # content index to use in tests
    
    @test_attributes(implemented=True,
          projects='CANALD',
    )
    def test_MS_SMOOTH_VOD_0001_Play(self, time_in_sec=60):
        '''
        Start Smooth Streaming VOD playback, and stop it in the middle
        '''
        MslSystem.SkipIfDefined('NO_WP2224')        
        self.step("Start Playback of [%s]" % content[self.contentIndex]['uri'])
        play = SmoothStreamingVODConnection("vodplay", content[self.contentIndex]['uri'])        
        play.Prepare()
        play.Run()
        MslSystem.Wait(time_in_sec)
        self.step("Stop & Destroy MC")
        play.Stop()
        play.Destroy()

        
    @test_attributes(implemented=True,
          projects='CANALD',
    )
    def test_MS_SMOOTH_VOD_0002_EOCI(self):
        '''
        Start Smooth Streaming VOD playback, and wait til EOF is reached, then stop the playback
        The test plays all the contents defines in smooth_streaming_data.py
        '''
        MslSystem.SkipIfDefined('NO_WP2224')        
        
        self.step("Start Playback of [%s]" % content[self.contentIndex]['uri'])
        play = SmoothStreamingVODConnection("vodplay", content[self.contentIndex]['uri'])
        play.Prepare()
        play.Run()
        self.step("Wait For EOCI/EOF")
        play.WaitForEOCI(content[self.contentIndex]['duration'] *2, "EOF")
        self.step("EOCI arrived, Stop & Destroy MC")
        play.Stop()
        play.Destroy()
       
    @test_attributes(implemented=True,
          projects='CANALD',
    )      
    def test_MS_SMOOTH_0003_AudioSelection(self, audio_index1=1, audio_index2=2):
        '''
        Start Smooth Streaming VOD playback, and in the middle switch audio to another audio, according to the given 
        audio indexes. after a while switch again to original audio
        '''
        MslSystem.SkipIfDefined('NO_WP2224')    
        time_in_sec = int(content[self.contentIndex]['duration']/4) #wait 1/4 of content time
        self.step("Start Playback of [%s], audio_index=%d" % (content[self.contentIndex]['uri'], audio_index1) )
        play = SmoothStreamingVODConnection("vodplay", content[self.contentIndex]['uri'])        
        play.Prepare(audio_index1)
        play.Run()
        MslSystem.Wait(time_in_sec)
        self.step("switch audio to index=%d" % audio_index2)
        play.switch_audio(audio_index2)
        MslSystem.Wait(time_in_sec)
        self.step("switch audio to index=%d" % audio_index1)
        play.switch_audio(audio_index1)
        MslSystem.Wait(time_in_sec)
        self.step("Stop & Destroy MC")
        play.Stop()
        play.Destroy()
    

