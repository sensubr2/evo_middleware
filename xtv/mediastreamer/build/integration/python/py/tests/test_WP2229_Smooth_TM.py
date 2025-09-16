from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes
from smooth_streaming_data import content
import logging
logger = logging.getLogger("MSL")

# This class contain all WP2229 - [Smooth Streaming Trick Modes] test cases
class WP2229_Tests(MslTestCase):

    speeds = [0,1000,2000,6000,12000,30000,-2000,-6000,-12000,-30000] # all supported speeds
    tmSpeeds = [2000,6000,12000,30000,-2000,-6000,-12000,-30000] # TM speeds
    jumpVals = [10000,30000,60000,300000,600000] # for setPosition, value of jump ahead/back in mili
    shortAssetIndex = 0 # short content index (in smooth_streaming_data) to use in tests
    longAssetIndex = 2 # long content index (in smooth_streaming_data) to use in tests
    
    @test_attributes(implemented=True,
          projects='CANALD',
    )
    def test_MS_SMOOTH_TM_0001_AllSpeeds(self, time_in_sec=60):
        '''
        Set Speed to all supported speeds (+/- 0x, 2x, 6x, 12x, 30x), and stop playback on each speed 
        '''
        MslSystem.SkipIfDefined('NO_WP2224')  
        
        for speed in self.tmSpeeds:     
            if speed<0:
                offset = (content[self.longAssetIndex]['duration']*-1000)/10 # the offset is 10% from the end
                initial_position = (MSM_REF_POINT_VEND,offset )
            else:
                initial_position = (MSM_REF_POINT_VSTART, 0)
         
            self.step("Start Playback of [%s]" % content[self.longAssetIndex]['uri'])
            play = SmoothStreamingVODConnection("vodplay", content[self.longAssetIndex]['uri'] ,initial_position=initial_position)
            play.Prepare()
            play.Run()
            MslSystem.Wait(5)
            self.step("Set speed to [%d]" % speed)
            play.SetSpeed(speed)
            MslSystem.Wait(time_in_sec)
            self.step("Stop & Destroy MC")
            play.Stop()
            play.Destroy()

    @test_attributes(implemented=True,
          projects='CANALD',
    )
    def test_MS_SMOOTH_TM_0002_Pause_Resume(self,time_in_sec=10):
        '''
        Smooth Streaming VOD Playback. speed = 1000. pause and resume several times
        '''
        MslSystem.SkipIfDefined('NO_WP2224') 
        
        self.step("Start Playback of [%s]" % content[self.shortAssetIndex]['uri'])
        play = SmoothStreamingVODConnection("vodplay", content[self.shortAssetIndex]['uri'])
        play.Prepare()
        play.Run()
        
        for i in range(1,10):
            MslSystem.Wait(time_in_sec)
            self.step("Set speed to 0")
            play.SetSpeed(0)
            MslSystem.Wait(time_in_sec)
            self.step("Set speed to 1000")
            play.SetSpeed(1000)
        
        self.step("Waiting for EOCI")
        play.WaitForEOCI(content[self.shortAssetIndex]['duration']*2, "EOF")
        self.step("Stop & Destroy MC")
        play.Stop()
        play.Destroy()
       
    @test_attributes(implemented=True,
          projects='CANALD',
    )      
    def test_MS_SMOOTH_TM_0003_SetPosition(self,time_in_sec=5):
        '''
        start Smooth Streaming VOD Playback from the middle of the file. speed = 1000
        Skip position: set position during normal speed a few times 10 seconds ahead, and 10 seconds back 
        Set Position to BOF, EOF, random position in the file, beyond EOF, beyond BOF      
        '''

        MslSystem.SkipIfDefined('NO_WP2224') 
        
        offset = (content[self.longAssetIndex]['duration']*1000)/10 # the offset is 10% from asset duration
        initial_position = (MSM_REF_POINT_VEND, offset*-1)
        self.step("Start Playback of [%s], initial_position = 10%% [%d sec] from end " % (content[self.longAssetIndex]['uri'],offset/1000))
        play = SmoothStreamingVODConnection("vodplay", content[self.longAssetIndex]['uri'], initial_position=initial_position)
        play.Prepare()
        play.Run()
        
        expectedPosition = content[self.longAssetIndex]['duration']*1000 -offset
        play.GetPosition(MSM_REF_POINT_VSTART,expectedPosition,5000)
        MslSystem.Wait(time_in_sec)
        play.SetPosition(offset,MSM_REF_POINT_VSTART)
               
        #skip position 
        
        for jumpVal in self.jumpVals:
            for i in range(1,5):
                MslSystem.Wait(time_in_sec)
                self.step("Jump %d seconds ahead" % (jumpVal/1000))
                currPosition = play.GetPosition()
                play.SetPosition(jumpVal,MSM_REF_POINT_CURRENT,expected_mili=jumpVal+currPosition,max_deviate_mili=3000)
            
            for i in range(1,5):
                MslSystem.Wait(time_in_sec)
                self.step("Jump %d seconds back" % (jumpVal/1000))
                currPosition = play.GetPosition()
                play.SetPosition(jumpVal*-1,MSM_REF_POINT_CURRENT,expected_mili=currPosition-jumpVal,max_deviate_mili=3000)
        
               
        MslSystem.Wait(time_in_sec)
        centerPosition = content[self.longAssetIndex]['duration'] /2 *1000
        self.step("Set Position to 50%% [%d sec,START]" % (centerPosition/1000))
        play.SetPosition(centerPosition,MSM_REF_POINT_VSTART,expected_mili=centerPosition,max_deviate_mili=3000 )
        MslSystem.Wait(time_in_sec)
        self.step("Set Position to BOF")
        play.SetPosition(0,MSM_REF_POINT_VSTART)
        MslSystem.Wait(time_in_sec)
        self.step("Set Position to 50%% [%d sec,END]" % (centerPosition/1000))
        play.SetPosition(centerPosition*-1,MSM_REF_POINT_VEND,expected_mili=centerPosition,max_deviate_mili=3000 )
        MslSystem.Wait(time_in_sec)
        self.step("Set Position beyond BOF")
        play.SetPosition(-1*(centerPosition+time_in_sec*2000),MSM_REF_POINT_CURRENT,expected_mili=0)
        MslSystem.Wait(time_in_sec)
        
        self.step("Set Position to EOF")
        play.SetPosition(0,MSM_REF_POINT_VEND,expected_mili=content[self.longAssetIndex]['duration']*1000,max_deviate_mili=3000)
        MslSystem.Wait(time_in_sec)
        self.step("Set Position to 10%% [%d sec, START]" % (offset/1000))
        play.SetPosition(offset,MSM_REF_POINT_VSTART)
        self.step("Set Position beyond EOF")
        play.SetPosition(content[self.longAssetIndex]['duration']*1000,MSM_REF_POINT_CURRENT,expected_mili=content[self.longAssetIndex]['duration']*1000,max_deviate_mili=3000)
        MslSystem.Wait(time_in_sec)
        
        self.step("Stop & Destroy MC")
        play.Stop()
        play.Destroy()
        
    @test_attributes(implemented=True,
          projects='CANALD',
    )    
    def test_MS_SMOOTH_TM_0004_GetPosition(self,time_in_sec=10):
        '''
        Get Position during during each of the supported speeds
        '''
        MslSystem.SkipIfDefined('NO_WP2224') 
        
        for speed in self.tmSpeeds:
            if speed<0:
                offset = (content[self.longAssetIndex]['duration'] - time_in_sec)*1000
            else:
                offset = 0
            initial_position = (MSM_REF_POINT_VSTART, offset)
            self.step("Start Playback of [%s]" % content[self.longAssetIndex]['uri'])
            play = SmoothStreamingVODConnection("vodplay", content[self.longAssetIndex]['uri'],initial_position=initial_position)
            play.Prepare()
            play.Run()
            MslSystem.Wait(time_in_sec)
            self.step("Set speed to %d" % speed)
            play.SetSpeed(speed)
           
            for i in range(1,10):
                MslSystem.Wait(time_in_sec) 
                self.step("Get Position from START")
                expectedPosition = i*time_in_sec*speed+time_in_sec*1000 + offset
                position = play.GetPosition()
                logger.info("position = %d, expected position= %d" % (position,expectedPosition))
              
            self.step("Stop & Destroy MC")
            play.Stop()
            play.Destroy()    
        
    @test_attributes(implemented=True,
          projects='CANALD',
    )          
    def test_MS_SMOOTH_TM_0005_SpeedsTransitions(self, time_in_sec=10):
        '''
        Set Speed to all supported speeds (+/- 0x, 2x, 6x, 12x, 30x), one by another
        '''
        MslSystem.SkipIfDefined('NO_WP2224')  
        
        self.step("Start Playback of [%s]" % content[self.longAssetIndex]['uri'])
        initial_position = (MSM_REF_POINT_VSTART,0 )
        play = SmoothStreamingVODConnection("vodplay", content[self.longAssetIndex]['uri'],initial_position=initial_position)
        play.Prepare()
        play.Run()
        
        for speed in self.tmSpeeds:
            MslSystem.Wait(time_in_sec) 
            self.step("Set speed to [%d]" % speed)
            play.SetSpeed(speed)
            if speed==30000:
                self.step("Waiting for EOCI")
                play.WaitForEOCI(content[self.longAssetIndex]['duration'], "EOF")
            if speed==-30000:
                self.step("Waiting for EOCI")
                play.WaitForEOCI(content[self.longAssetIndex]['duration'], "BOF")
                
        self.step("Setting speed to 1000")
        play.SetSpeed(1000)
        MslSystem.Wait(60)    
            
        self.step("Stop & Destroy MC")
        play.Stop()
        play.Destroy()