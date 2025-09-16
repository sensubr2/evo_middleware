from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes
import logging
logger = logging.getLogger("MSL")
from smooth_streaming_data import content


class WP2225_Tests(MslTestCase):

    content_index = 0 # content index to use in tests
    down_name = "smoothDown"
    
    @test_attributes(implemented=True,
          projects='CANALD',
    )
    def test_MS_SMOOTH_DOWNLOAD_0001_PartialDownload(self, time_in_sec=100, BRI_index=0):
        '''
        Start Smooth Streaming download, and stop it in the middle. 
        during download asking for current download position
        '''    
        MslSystem.SkipIfDefined('NO_WP2225')
        MslSystem.SetActivityState("PVR")
	
        self.step("Start Download of [%s]" % content[self.content_index]['uri'])
        download = SmoothStreamingDownloadConnection(self.down_name, content[self.content_index]['uri'])
	
        download.Prepare(BRI_index=BRI_index)
        download.Run()
        
        for i in range(1,10):
            MslSystem.Wait(time_in_sec/10)
            self.step("Get download Position")
            positionTime = download.GetPosition()
            positionBytes = download.GetPosition(units=MSM_UNIT_ABS_BYTES)
            
        self.step("Stop & Destroy MC")
        download.Stop()
        download.Destroy()

    @test_attributes(implemented=True,
          projects='CANALD',
    )
    def test_MS_SMOOTH_DOWNLOAD_0002_EOCI(self, content_index=0, BRI_index=0, resumeDownloadName=None):
        '''
        Start Smooth Streaming download, and wait until it over (EOF, EOCI arrive). 
        during download asking for expected download size, duration and current download position
        '''   
        MslSystem.SkipIfDefined('NO_WP2225')
        MslSystem.SetActivityState("PVR")
        
        if resumeDownloadName is None:
            self.step("Start Download of [%s], vfileName [%s], BRI_index = %d" % (content[content_index]['uri'],self.down_name, BRI_index))
        else:
            self.step("Resume Download of [%s], vfileName [%s], BRI_index = %d" % (content[content_index]['uri'],resumeDownloadName, BRI_index))
        download = SmoothStreamingDownloadConnection(self.down_name, content[content_index]['uri'], resumeDownloadName)
        download.Prepare(BRI_index=BRI_index)
        download.Run()
        
        self.step("Get Expected download size")
        expectedSize = download.GetExpectedDownloadSize(content[content_index]['duration'])
        
        self.step("Get Expected download duration")
        expectedDuration = download.GetExpectedDownloadDuration(content[content_index]['duration']*1000)
        
        self.step("Get download Position")
        position = download.GetPosition()
        position = download.GetPosition(units=MSM_UNIT_ABS_BYTES)
        
        MslSystem.Wait(20)
        self.step("Get download Position")
        position = download.GetPosition()
        position = download.GetPosition(units=MSM_UNIT_ABS_BYTES)
      
        self.step("Wait For EOCI/EOF")
        download.WaitForEOCI(content[content_index]['duration'] * 3, "EOF")
	
        MslSystem.Wait(10)
        self.step("EOCI arrived. Get download Position")
        position = download.GetPosition()
        position = download.GetPosition(units=MSM_UNIT_ABS_BYTES)
        download.ValidateDownloadSize(position.abs_bytes,expectedSize)
        
        self.step("Stop & Destroy MC")
        download.Stop()
        download.Destroy()
    
    @test_attributes(implemented=True,
          projects='CANALD',
    )    
    def test_MS_SMOOTH_DOWNLOAD_0003_AllBT(self):
        '''
        Perform Smooth streaming downloads of all asset bit rates (all qualities).
        '''   
        MslSystem.SkipIfDefined('NO_WP2225')
        MslSystem.SetActivityState("PVR")
        
        content_index=0
        for item in content:
            for bri_index in range (1,item['QualityLevels']+1):
                if item['duration'] <=300:
                    self.test_MS_SMOOTH_DOWNLOAD_0002_EOCI(content_index,bri_index)
            content_index=content_index+1
                
                 
    @test_attributes(implemented=True,
          projects='CANALD',
    )
    def test_MS_SMOOTH_DOWNLOAD_0004_PauseAndResumeDownload(self, time_in_sec=100): 
        '''
        Start Smooth Streaming download, stop it in the middle, and then resume it till the end 
        '''        
        MslSystem.SkipIfDefined('NO_WP2225')
        MslSystem.SetActivityState("PVR")
        
        self.test_MS_SMOOTH_DOWNLOAD_0001_PartialDownload(time_in_sec)
        self.test_MS_SMOOTH_DOWNLOAD_0005_ResumeDownload()
        
    
    @test_attributes(implemented=True,
          projects='CANALD',
    )    
    def test_MS_SMOOTH_DOWNLOAD_0005_ResumeDownload(self, BRI_index=0):
        '''
        Resume existent download. the download will be the last download made 
        need to call test_MS_SMOOTH_DOWNLOAD_0001_PartialDownload test before running this test
        '''    
        MslSystem.SkipIfDefined('NO_WP2225')
        MslSystem.SetActivityState("PVR")
            
        self.test_MS_SMOOTH_DOWNLOAD_0002_EOCI(self.content_index, BRI_index,self.down_name)
        
    def test_MS_SMOOTH_DOWNLOAD_0006_LongDownloadWithLiveAndRecordings(self, number_of_rec=2):
        '''
        Perform Smooth Streaming download of long asset (~1 hour video), with live and 2SR
        '''   
        MslSystem.SkipIfDefined('NO_WP2225')
        MslSystem.SetActivityState("PVR")
                    
        channels = [MSL_MASTER_SRV_1, MSL_MASTER_SRV_2]
        records = []
        for i in xrange(number_of_rec):
            rec = RecordConnection("rec%d" % i, channels[i])
            rec.Prepare()
            rec.StartVFile("Event%d" % i)
            rec.Run()
            records.append( rec )

        self.step("Start Live Viewing", "Video OK")
        live1 = LiveConnection("live1", MSL_MASTER_SRV_1)
        live1.Prepare()
        live1.Run()
        
        self.test_MS_SMOOTH_DOWNLOAD_0002_EOCI(content_index=2,BRI_index=1 )
        
        self.step("Stop Live Viewing", "Video Stops")
        live1.Stop()
        live1.Destroy()
        for i, record in enumerate(records):
            record.StopVFile("Event%d" % i)
            record.Stop()
            record.Destroy()



    
