from media_conn import MediaConnection
from server import MslSystem, MSL_ASSERT
from playback import PlaybackConnection
from record import RecordConnection
import logging
logger = logging.getLogger("MSL")

class SmoothStreamingVODConnection(PlaybackConnection):
    def __init__(self, name, url_source,initial_position=None,initial_speed=1000):
        # TODO: think if we need service on playback
        # I think we should leave it here cause of AVDS
        # later on we'll put this info together with the "Event" information
        super(SmoothStreamingVODConnection, self).__init__(name,initial_position=initial_position,initial_speed=initial_speed)
        self.job_type = self.target.SYSTEMJOB_TYPE_MS_SMOOTH_STREAMING_VOD
        self.url_source = url_source
        self.service = self.target.MSL_MASTER_SRV_1 # dummy service for now... , cause AVDS on run need it

    def _allocate_resources(self):
        status , self.destLocator = self.target.BEM_CreateDestLocator(1) #TODO write what's 1
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "BEM_CreateDestLocator failed")
        status, self.srcLocator = self.target.CONN_PLAY_CreateURILocator( self.url_source )
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_CreateURILocator failed")

    def _create_and_prepare(self, audio_index=1):
        status, self.media_conn = self.target.CONN_LIVE_Create_Ex(MslSystem.getSessionHandle(),
            self.srcLocator, self.destLocator, self.mdmHandle, self.target.MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Create failed")
        
        self.SetSpeed(self.initial_speed)
        self.SetPosition(int(self.initial_position[1]),self.initial_position[0], validate_position=False)
        
        status = self.target.CONN_LIVE_Prepare(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Prepare failed")

        status, self.msciHandle = self.target.CONN_LIVE_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_MSCI, self.target.SYSTEMOBJECT_STATUS_OK, 20)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso(MSCI) failed")

        status, scsiHandle = self.target.STREAM_CreateSCSIbyMso(audio_index,self.msciHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MSL_SRV_STREAM_CreateSCSIbyMso failed")

        status = self.target.CONN_LIVE_SetMso(self.media_conn, scsiHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_SetMso(SCSI) failed")

        # TODO: Add DRMI & CASI when needed WP2226 ???

        #status, casiHandle = self.target.CONN_LIVE_WaitForMso(self.media_conn,
        #    self.target.SYSTEMOBJECT_TYPE_CASI, self.target.SYSTEMOBJECT_STATUS_OK, 30)
        #MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso (CASI) failed")

        #status, isValid = self.target.UTIL_ValidateSystemObject(casiHandle, self.target.MSL_SRV_VALID_AUTHORIZED)
        #MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "UTIL_ValidateSystemObject failed")

        status, pSystemException = self.target.CONN_LIVE_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_PREPARED, 30)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState[MCM_MEDIACONN_STATE_PREPARED] failed")

        #status = self.target.SYSTEMOBJECT_Delete(casiHandle)
        #MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")

        status = self.target.SYSTEMOBJECT_Delete(scsiHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete(SCSI) failed")
        
    def switch_audio(self, audio_index):
        status, scsiHandle = self.target.STREAM_CreateSCSIbyMso(audio_index,self.msciHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateSCSIbyMso failed")
        
        status = self.target.SYSTEMOBJECT_SetInteger (scsiHandle, self.target.SYSTEMOBJECT_SCSI_PROPID_I_AUDIO_STREAM_CHANGE_REASON, self.target.SYSTEMOBJECT_SCSI_STREAM_REASON_TYPE_USER_CHANGE)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCSI_PROPID_I_AUDIO_STREAM_CHANGE_REASON) failed")

        status = self.target.CONN_LIVE_SetMso(self.media_conn, scsiHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_SetMso(SCSI) failed")
        
        status, pSystemException = self.target.CONN_LIVE_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_SUSPENDED, 30)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState[MCM_MEDIACONN_STATE_SUSPENDED] failed")
            
        status, pSystemException = self.target.CONN_LIVE_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_RUNNING, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState[MCM_MEDIACONN_STATE_RUNNING] failed")
            
        status = self.target.SYSTEMOBJECT_Delete(scsiHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete(SCSI) handle failed")
        
    def _release_resources(self):
        status = self.target.MDM_DeleteMdmHandle(self.mdmHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MDM_DeleteMdmHandle failed")

        status = self.target.SYSTEMLOCATOR_Delete(self.srcLocator)
        MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_Delete (srcLocator) failed")  

        status = self.target.SYSTEMLOCATOR_Delete(self.destLocator)
        MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_Delete (destLocator) failed")   
        
    def Destroy(self):
        super(SmoothStreamingVODConnection, self).Destroy()
        status = self.target.SYSTEMOBJECT_Delete(self.msciHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete(MSCI) handle failed")
class SmoothStreamingDownloadConnection(RecordConnection):
    
    def __init__(self, name, url_source,resume_download_vfile_name=None):
        super(SmoothStreamingDownloadConnection, self).__init__(name, service=None,append_recording=resume_download_vfile_name)
        self.job_type = self.target.SYSTEMJOB_TYPE_SEGMENTED_DOWNLOAD
        self.media_conn_type = self.target.MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD  
        self.url_source = url_source
        self.vfileName = name
        self.mdmHandle = self.target.MDM_HANDLE_INVALID # The SEGMENTED_DOWNLOAD media connection does not require any resource allocation from MDM
        self.service = self.target.MSL_MASTER_SRV_1 # dummy service for now... , cause AVDS on run need it
        self.vfileHandle = None

    def _allocate_resources(self):
        if self.append_recording: #resume download (append)
        
            status, vfileLocator =\
                self.target.CONN_RECORD_GetVfileLoc(MslSystem.VFilesDB, self.append_recording)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_GetVfileLoc failed")
    
        else: # Normal Downlaod
        
            status, self.vfileHandle = self.target.MSM_MFS_CreateSmoothStreamingDownloadVFile(0, None, MslSystem.RecordingPartition);
            MSL_ASSERT(MslSystem.SYSTEM_STATUS_IS_OK(status), "MSM_MFS_CreateSmoothStreamingDownloadVFile failed")  
            
            status, vfileLocator = self.target.MSM_MFS_Vfile_CreateLocator(self.vfileHandle);
            MSL_ASSERT(MslSystem.SYSTEM_STATUS_IS_OK(status), "MSM_MFS_Vfile_CreateLocator failed") 
            
            status = self.target.CONN_RECORD_SaveVfileLoc(self.service, MslSystem.VFilesDB, self.vfileName, vfileLocator)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_SaveVfileLoc failed")
            
        self.destLocator = vfileLocator

        status, self.srcLocator = self.target.CONN_PLAY_CreateURILocator( self.url_source )
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_CreateURILocator failed")

    def _create_and_prepare(self,bitRate, BRI_index):
        status, self.media_conn = self.target.CONN_RECORD_Create_Ex(MslSystem.SessionHandle,
                               self.srcLocator, self.destLocator, self.mdmHandle, self.media_conn_type)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_Create failed")
        
        status = self.target.CONN_RECORD_Prepare(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_Prepare failed")

        status, msciHandle = self.target.CONN_RECORD_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_MSCI, self.target.SYSTEMOBJECT_STATUS_OK, 20)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso(MSCI) failed")

        status, scsiHandle = self.target.STREAM_CreateSCSIbyMso(1,msciHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateSCSIbyMso failed")
        
        status, self.bitRate  = self.target.STREAM_ScsiAddBRIfromMSCI(bitRate,BRI_index,msciHandle,scsiHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MSL_SRV_STREAM_ScsiAddBRIfromMSCI failed")
        
        status = self.target.CONN_RECORD_SetMso(self.media_conn, scsiHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_SetMso failed")

        status = self.target.SYSTEMOBJECT_Delete(msciHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (msciHandle) failed")

        status, pSystemException = self.target.CONN_RECORD_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_WaitForState [MCM_MEDIACONN_STATE_PREPARED] failed")
        
    def Prepare(self, bitRate=0, BRI_index=0):
        #default values for bitRate and BRI_index are 0, which means that the highest BT will 
        #be selected for download, unless one of those values was overwrite
        self._allocate_resources()
        self._create_and_prepare(bitRate,BRI_index)
        
    def WaitForEOCI(self, timeout, type=None):
        ''' Wait for Edge Of Content Information , type BOF/EOF'''
        status, ecoiHandle = self.target.CONN_RECORD_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_EOCI, self.target.SYSTEMOBJECT_STATUS_OK, timeout)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "EOCI didn't arrive")

        map_eoci = dict(
                BOF=self.target.SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT,
                EOF=self.target.SYSTEMOBJECT_EOCI_END_OF_CONTENT
            )
        if type in map_eoci:
            type = map_eoci[type]
            status, value = self.target.SYSTEMOBJECT_GetInteger(ecoiHandle,
                self.target.SYSTEMOBJECT_EOCI_PROPID_I_TYPE)
            MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_GetInteger failed")
            MSL_ASSERT( type == value ,"Got wrong type of EOCI")

        status = self.target.SYSTEMOBJECT_Delete(ecoiHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")
     
    def GetPosition(self, relative_to=None, units=None):
    
        if units is None: units = self.target.MSM_UNIT_V_OFFSET
        if relative_to is None: relative_to = self.target.MSM_REF_POINT_VSTART

        status = self.target.CONN_PLAY_GetPosition(self.media_conn, units,relative_to)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_GetPosition failed")

        pPosition = self.target.MSM_POSITION()
        status, pUnits = self.target.CONN_PLAY_WaitForPosition(self.media_conn,
            self.target.MSM_SP_NFY_REASON_QUERY , self.target.MSM_SP_STATUS_OK ,10, pPosition)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForPosition failed")
        
        if (units == self.target.MSM_UNIT_V_OFFSET):
            logger.info("position in mili: %d" % pPosition.vfile_offset_msec.offset)
        if(units == self.target.MSM_UNIT_ABS_BYTES):
            logger.info("position in bytes: %d" % pPosition.abs_bytes)
        
        return pPosition
    
    def GetExpectedDownloadSize(self,assetDurationSec=None):
        status, size = self.target.MSM_SP_GetExpectedSize(self.media_conn)
        MSL_ASSERT(status==self.target.MSM_SP_STATUS_OK, "MSM_SP_GetExpectedSize failed")
        logger.info("Expected download size = %d bytes" % size)
        
        if assetDurationSec is not None:
            logger.info("download bitRate(bytes) = %d, duration = %d sec" % (self.bitRate/8,assetDurationSec))
            testExpectedSize = assetDurationSec*(self.bitRate/8)
            #the different between test expected size to msm expected size can be up to 1 seconds of video
            MSL_ASSERT(size<=testExpectedSize+(1*(self.bitRate/8)) and size>=testExpectedSize-(1*(self.bitRate/8)), ("Expected size is wrong. msmExpectedSize=%d, testExpectedSize=%d",size, testExpectedSize))
        return size             
    
    def GetExpectedDownloadDuration(self, assetDuration=None):
        status, duration = self.target.MSM_SP_GetExpectedDuration(self.destLocator)
        MSL_ASSERT(status==self.target.MSM_SP_STATUS_OK, "MSM_SP_GetExpectedDuration failed")
        logger.info("expected duration = %d mili" % duration)
        if assetDuration is not None:
            MSL_ASSERT(duration<=assetDuration+10000 and duration>=assetDuration-10000 , ("Expected duration is wrong. duration=%d, assetDuration=%d",duration,assetDuration))
        return duration    

    def ValidateDownloadSize(self, lastPosition, expectedSize):
        #the different between the expected size to the final position can be up to 3 seconds of video (the last position is in the beginning of the chunk)
        MSL_ASSERT(lastPosition<=expectedSize+(3*(self.bitRate/8)) and lastPosition>=expectedSize-(3*(self.bitRate/8)) , ("Download size is wrong. expectedSize=%d, lastPosition=%d",expectedSize,lastPosition))
    
    def _release_resources(self):    
        #when resuming download we dont have vfile handle
        if self.vfileHandle is not None:
            status = self.target.MFS_CloseVfile(self.vfileHandle)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_CloseVfile failed")
            
        status = self.target.SYSTEMLOCATOR_Delete(self.srcLocator)
        MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_STATUS_OK (srcLocator) failed")
       
