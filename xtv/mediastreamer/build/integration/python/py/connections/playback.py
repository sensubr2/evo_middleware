from media_conn import MediaConnection, RandomAccessMixing
from server import MslSystem, MSL_TEST_FAIL, MSL_ASSERT, BackgroundTasks, extend_docstring

import logging
logger = logging.getLogger("MSL")

#TODO: Implement WaitForEOCI as in WP571

class PlaybackConnection(MediaConnection, RandomAccessMixing):
    vfileHandle = None
    vfileLocator = None

    def __init__(self, name, service=None, initial_position=None, initial_speed=1000, **kwargs):
        super(PlaybackConnection, self).__init__(name, service, **kwargs)

        self.job_type = self.target.SYSTEMJOB_TYPE_PLAYBACK
        self.mcmType = self.target.MCM_MEDIACONN_TYPE_PLAYBACK
        if initial_position:
            self.initial_position = initial_position
        else:
            self.initial_position = (self.target.MSM_REF_POINT_VSTART, 0)
        self.initial_speed = initial_speed
        # TODO: think if we need service on playback
        # I think we should leave it here cause of AVDS
        # later on we'll put this info together with the "Event" information

        self.sci_type = self.target.SYSTEMOBJECT_TYPE_SCI
        
    def _allocate_resources(self):
        status , self.destLocator = self.target.BEM_CreateDestLocator(1) #TODO write what's 1
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "BEM_CreateDestLocator failed")

        status, self.vfileLocator = \
            self.target.CONN_RECORD_GetVfileLoc(MslSystem.VFilesDB, self.name)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_GetVfileLoc failed")

        status, self.vfileHandle, self.srcLocator = \
            self.target.MFS_CloneVfileByLocator(self.vfileLocator, True, True)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_GetVfileLoc failed")

    def _create_and_prepare(self, audio_index=1):
        status, self.media_conn = self.target.CONN_PLAY_Create_Ex(MslSystem.getSessionHandle(),
            self.srcLocator, self.destLocator, self.mdmHandle, self.mcmType)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Create_Ex failed")

        self.SetSpeed(self.initial_speed)
        self.SetPosition(self.initial_position[1],self.initial_position[0], validate_position=False)

        status = self.target.CONN_PLAY_Prepare(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Prepare failed")

        status = self.target.CONN_PLAY_WaitForMsoAndSetIt(self.media_conn,
            self.sci_type, self.target.SYSTEMOBJECT_STATUS_OK, 40, audio_index, 0, 1)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForMsoAndSetIt failed")

        status, vgv_obj_handle = self.target.VGDRM_RetrieveAndSetLicenseIdAndBlob(MslSystem.VFilesDB, self.name)
        status, drmi_handle = self.target.VGDRM_CreateDRMIObject(self.media_conn, self.job_type)

        if vgv_obj_handle != 0:
            status, drmi_handle = self.target.VGDRM_UpdateIdentifierInDrmi(vgv_obj_handle, drmi_handle)

        if vgv_obj_handle != 0:
            status = self.target.CONN_PLAY_SetMso(self.media_conn, drmi_handle)

        status, casiHandle = self.target.CONN_PLAY_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_CASI, self.target.SYSTEMOBJECT_STATUS_OK, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForMso [SYSTEMOBJECT_TYPE_CASI] failed")

        status, isValid = self.target.UTIL_ValidateSystemObject(casiHandle, self.target.MSL_SRV_VALID_AUTHORIZED)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "UTIL_ValidateSystemObject failed")
        
        status = self.target.SYSTEMOBJECT_Delete(casiHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (CASI) failed")

        status, pSystemException = self.target.CONN_PLAY_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForState [MCM_MEDIACONN_STATE_PREPARED] failed")

        MSL_ASSERT(pSystemException==self.target.SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION, "Failed to validate NO EXCEPTION!")

        status, serviceId = self.target.CONN_RECORD_GetVfileServiceId(MslSystem.VFilesDB, self.name)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_GetVfileServiceId failed")

        status = self.target.CONN_SetMediaConnServiceId(self.media_conn,serviceId)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_SetMediaConnServiceId failed")


    def _release_resources(self):
        if self.mdmHandle:
            status = self.target.MDM_DeleteMdmHandle(self.mdmHandle)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MDM_DeleteMdmHandle failed")

        status = self.target.SimDevicemanMockReleaseLocator(self.srcLocator)
        MSL_ASSERT(status==self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockReleaseLocator failed")
        
        if self.vfileHandle:
            status = self.target.MFS_CloseVfile(self.vfileHandle)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_CloseVfile failed")
        
        status = self.target.SYSTEMLOCATOR_Delete(self.destLocator)
        MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_Delete failed")

    def Prepare(self,audio_index=1):
        self._allocate_resources()
        self._request_mdm_handle()
        self._create_and_prepare(audio_index)

####################################################################

    def GetCurrentAssignment(self):
        status = self.target.CONN_PLAY_GetCurrentAssignment(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_GetCurrentAssignment failed return value")
        logger.info("GetCurrentAssignment OK")

    def GetLastAssignment(self):
        status= self.target.CONN_GetLastAssignment(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetLastAssignment")
        logger.info("GetLastAssignment OK ")

    def OpenIndexByMCMHandle(self): 
        status , self.msm_indexer_handle = self.target.CONN_PLAY_OpenIndexByMCMHandle(self.media_conn)
        logger.info("OpenIndexByMCMHandle return ox%x " % self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_GetCurrentAssignment failed")

    def GetFirstAssignment(self):
        status = self.target.CONN_PLAY_GetFirstAssignment(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetFirstAssignment")
        logger.info("GetLastAssignment OK")

    def GetAssignmentByPacket(self):
        status = self.target.CONN_PLAY_GetAssignmentByPacket(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetAssignmentByPacket")
        logger.info("GetAssignmentByPacket OK")

    def GetMCMHandleFromIndexHandle(self):
        status = self.target.CONN_PLAY_GetMCMHandleFromIndexHandle(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetMCMHandleFromIndexHandle")
        logger.info("GetMCMHandleFromIndexHandle OK")

    def GetAssignmentByLocatorByTime(self):
        status = self.target.CONN_PLAY_GetAssignmentByLocatorByTime(self.vfileLocator)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetAssignmentByLocatorByTime")
        logger.info("GetAssignmentByLocatorByTime OK")
        
    def CACHEGetLastAvailAssignDataByHandle(self):
        status = self.target.CONN_RECORD_CACHE_GetLastAvailAssignDataByHandle(self.msm_indexer_handle,False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetLastAvailAssignDataByHandle")
        logger.info("GetLastAvailAssignDataByHandle -read from disk not allowed OK")
        status = self.target.CONN_RECORD_CACHE_GetLastAvailAssignDataByHandle(self.msm_indexer_handle,True)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetLastAvailAssignDataByHandle")
        logger.info("GetLastAvailAssignDataByHandle - read from disk allowed OK")

    def CACHEGetCurrentAssignDataByHandle(self):
        status = self.target.CONN_RECORD_CACHE_GetCurrentAssignDataByHandle(self.msm_indexer_handle,False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetCurrentAssignDataByHandle")
        logger.info("GetCurrentAssignDataByHandle -read from disk not allowed OK")
        status = self.target.CONN_RECORD_CACHE_GetCurrentAssignDataByHandle(self.msm_indexer_handle,True)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetCurrentAssignDataByHandle")
        logger.info("GetCurrentAssignDataByHandle - read from disk  allowed OK")

    def GetNextAssignmentsFromPacket(self):
        status = self.target.CONN_PLAY_GetNextAssignmentsFromPacket(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetNextAssignmentsFromPacket")
        logger.info("GetNextAssignmentsFromPacket OK")

    def GetNextAssigFromPktOptTime(self):
        status = self.target.CONN_PLAY_GetNextAssigFromPktOptTime(self.msm_indexer_handle , False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetNextAssignmentsFromPacket")
        logger.info("GetNextAssignmentsFromPacket, bRetrive_assignments_time = false OK")
        status = self.target.CONN_PLAY_GetNextAssigFromPktOptTime(self.msm_indexer_handle , True)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetNextAssignmentsFromPacket")
        logger.info("GetNextAssignmentsFromPacket ,  bRetrive_assignments_time = true OK")

    def GetNextAssigAfterPktOptTime(self):
        status = self.target.CONN_PLAY_GetNextAssigAfterPktOptTime(self.msm_indexer_handle , False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetNextAssigAfterPktOptTime")
        logger.info("GetNextAssigAfterPktOptTime, bRetrive_assignments_time = false OK")
        status = self.target.CONN_PLAY_GetNextAssigAfterPktOptTime(self.msm_indexer_handle , True)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetNextAssigAfterPktOptTime")
        logger.info("GetNextAssigAfterPktOptTime ,  bRetrive_assignments_time = true OK")

    def GetPrevAssigFromPktOptTime(self):
        status = self.target.CONN_PLAY_GetPrevAssigFromPktOptTime(self.msm_indexer_handle , False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetPrevAssigFromPktOptTime")
        logger.info("GetPrevAssigFromPktOptTime, bRetrive_assignments_time = false OK")
        status = self.target.CONN_PLAY_GetPrevAssigFromPktOptTime(self.msm_indexer_handle , True)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetPrevAssigFromPktOptTime")
        logger.info("GetPrevAssigFromPktOptTime ,  bRetrive_assignments_time = true OK")

    def GetPreviousAssignmentsFromPacket(self):
        status = self.target.CONN_PLAY_GetPreviousAssignmentsFromPacket(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetPreviousAssignmentsFromPacket")
        logger.info("GetPreviousAssignmentsFromPacket OK")

    def GetPrevAssigBeforePktOptTime(self):
        status = self.target.CONN_PLAY_GetPrevAssigBeforePktOptTime(self.msm_indexer_handle , False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetPrevAssigBeforePktOptTime")
        logger.info("GetPrevAssigBeforePktOptTime, bRetrive_assignments_time = false OK")
        status = self.target.CONN_PLAY_GetPrevAssigBeforePktOptTime(self.msm_indexer_handle , True)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetPrevAssigBeforePktOptTime")
        logger.info("GetPrevAssigBeforePktOptTime ,  bRetrive_assignments_time = true OK")
        
    def RegisterNewAssignmentStoredListener(self):
        status = self.target.CONN_PLAY_RegisterNewAssignmentStoredListener(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "RegisterNewAssignmentStoredListener")
        logger.info("RegisterNewAssignmentStoredListener OK")

    def UnRegisterNewAssignmentStoredListener(self):
        status = self.target.CONN_PLAY_UnRegisterNewAssignmentStoredListener(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "UnRegisterNewAssignmentStoredListener")
        logger.info("UnRegisterNewAssignmentStoredListener OK")

    def registerCacheWindowListener(self):
        status = self.target.CONN_RECORD_RegisterCacheWindowListener(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_RegisterCacheWindowListener")
        logger.info("registerCacheWindowListener OK")

    def UnRegisterCacheWindowListener(self):
        status = self.target.CONN_RECORD_UnRegisterCacheWindowListener(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_UnRegisterCacheWindowListener")
        logger.info("UnRegisterCacheWindowListener OK")

    def CACHEGetPrevAssignDataByHandle(self):
        status = self.target.CONN_PLAY_CACHE_GetPrevAssignDataByHandle(self.msm_indexer_handle , False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CACHEGetPrevAssignDataByHandle")
        logger.info("CACHEGetPrevAssignDataByHandle, bReading_from_disk_allowed = false OK")
        status = self.target.CONN_PLAY_CACHE_GetPrevAssignDataByHandle(self.msm_indexer_handle , True)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CACHEGetPrevAssignDataByHandle")
        logger.info("CACHEGetPrevAssignDataByHandle ,  bReading_from_disk_allowed = true OK")
    
    def CACHEGetAssignDataAtTime(self):
        status = self.target.CONN_PLAY_CACHE_GetAssignDataAtTime(self.msm_indexer_handle,5000 )
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CACHEGetPrevAssignDataByHandle")
        status = self.target.CONN_PLAY_CACHE_GetAssignDataAtTime(self.msm_indexer_handle,0 )
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CACHEGetPrevAssignDataByHandle")
        logger.info("CACHEGetAssignDataAtTime ,  CACHEGetAssignDataAtTime = true OK")


####################################################################
    def Run(self):
        status = self.target.CONN_PLAY_Run(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Run failed")
        
        status, pSystemException = self.target.CONN_PLAY_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_RUNNING, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForState [MCM_MEDIACONN_STATE_RUNNING] failed")
        
        if self.wait_for_decoding:
            status = self.target.CONN_WaitForDecoding(True,self.media_conn, self.speed ,10,10,self.target.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_WaitForDecoding failed")

        if self.display_target == self.target.TARGET_PIP:
            status = self.target.BEM_ResizePlaneForPip(self.display_target)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "BEM_ResizePlaneForPip failed")

        if not self.display_target == self.target.TARGET_FASTZAPPING:
            status = self.target.BEM_MakeVisibleByTarget(self.display_target, True)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "BEM_MakeVisible failed")


    def SetPosition(self, offset, relative_to=None, validate_position=True,expected_mili=None, max_deviate_mili=1000):
        if relative_to is None: relative_to = self.target.MSM_REF_POINT_VSTART
        msm_position = self.target.MSM_POSITION()
        msm_position.vfile_offset_msec.relative_to = relative_to
        msm_position.vfile_offset_msec.offset = offset

        status = self.target.CONN_PLAY_SetPosition(self.media_conn, self.target.MSM_UNIT_V_OFFSET, msm_position)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_SetPosition failed")

        pPosition = self.target.MSM_POSITION()
        status, pUnits = self.target.CONN_PLAY_WaitForPosition(self.media_conn,
            self.target.MSM_SP_NFY_REASON_UPDATE , self.target.MSM_SP_STATUS_OK ,10, pPosition)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForPosition failed")
        
        if validate_position == True:
            if expected_mili is None: 
                if relative_to == self.target.MSM_REF_POINT_VSTART:
                    expected_mili = offset
                else:
                    expected_mili = pPosition.vfile_offset_msec.offset
            self.GetPosition(relative_to,expected_mili,max_deviate_mili)
            
    def GetPosition(self, relative_to=None, expected_mili=None, max_deviate_mili=1000, units=None):
    
        if units is None: units = self.target.MSM_UNIT_V_OFFSET
        if relative_to is None: relative_to = self.target.MSM_REF_POINT_VSTART

        status = self.target.CONN_PLAY_GetPosition(self.media_conn, units,relative_to)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_GetPosition failed")

        pPosition = self.target.MSM_POSITION()
        status, pUnits = self.target.CONN_PLAY_WaitForPosition(self.media_conn,
            self.target.MSM_SP_NFY_REASON_QUERY , self.target.MSM_SP_STATUS_OK ,10, pPosition)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForPosition failed")
        
        #validate position according to expected position
        if expected_mili is not None:
            status = self.ValidatePosition( pPosition.vfile_offset_msec.offset, expected_mili, max_deviate_mili)
            MSL_ASSERT(status==True, "ValidatePosition failed pos=[%d] exp=[%d]" %(pPosition.vfile_offset_msec.offset,expected_mili))
            logger.info("position = %d, expected = %d" % (pPosition.vfile_offset_msec.offset,expected_mili))
        
        #TODO: change this return to return only position object, currently return also milli
        #so the tests which use that will not break
        if units == self.target.MSM_UNIT_V_OFFSET:
            return pPosition.vfile_offset_msec.offset        
        return pPosition
        
    def ValidatePosition(self, current_mili, expected_mili, max_deviate_mili=1000 ):
        return abs(expected_mili-current_mili) < max_deviate_mili
          
    def SetSpeed(self, speed):
        #status, avds_status = AVDS.Query_Status("PLAY")
        #status = AVDS.Stop_Session ("PLAY")
        
        status = self.target.CONN_PLAY_SetSpeed(self.media_conn, speed)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_SetSpeed failed")
        
        status, new_speed = self.target.CONN_PLAY_WaitForSpeed(self.media_conn,
            self.target.MSM_SP_NFY_REASON_UPDATE , self.target.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForSpeed failed")
        
        MSL_ASSERT(speed==new_speed,
            "Speed hasn't changed [%d]!=[%d]" % (speed, new_speed))
        
        self.speed = speed
        #status = AVDS.Start_Session("PLAY", AVDS.CheckSpeed, AVDS.USE_SAME_SPEED_AS_BEFORE, 0)

    def WaitForEOCI(self, timeout, type=None):
        ''' Wait for Edge Of Content Information , type BOF/EOF'''
        status, ecoiHandle = self.target.CONN_PLAY_WaitForMso(self.media_conn,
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
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (EOCI) failed")

    def CheckEOCINotArriving(self, timeout):
        status, ecoiHandle = self.target.CONN_PLAY_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_EOCI, self.target.SYSTEMOBJECT_STATUS_OK, timeout)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_NOT_OK , "EOCI arrived unexpectedly ")

        status = self.target.SYSTEMOBJECT_Delete(ecoiHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (EOCI) failed")

    def Stop(self):
        status = self.target.CONN_PLAY_Stop(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Stop failed")
        
        status, pSystemException = self.target.CONN_PLAY_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_STOPPED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForState [MCM_MEDIACONN_STATE_STOPPED] failed")
        
        if self.wait_for_decoding:
            status = self.target.CONN_WaitForDecoding(False,self.media_conn, self.speed, 10, 10, self.target.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_WaitForDecoding failed")

        status = self.target.BEM_MakeVisible(False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "BEM_MakeVisible failed")


    def Destroy(self):
        status = self.target.CONN_PLAY_Free(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Free failed")
        
        status, pSystemException = self.target.CONN_PLAY_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_FREED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForState [MCM_MEDIACONN_STATE_FREED] failed")

        status = self.target.CONN_PLAY_Destroy(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Destroy failed")
        self._release_resources()


    def __repr__(self):
        return "<Playback conn:%s, service:%s>" % (str(self.media_conn), str(self.service))

from server.stoppable_thread import StoppableThreadMixing
from collections import deque

class BackgroundPositionGetter(StoppableThreadMixing):
    current_playback = None
 
    def __init__(self, playback, query_every_sec=60, *args, **kwarg):
        logger.info("== Ask for GetPosition every %0.2fsec==" % query_every_sec)
        StoppableThreadMixing.__init__(self, query_every_sec, *args, **kwarg)
        BackgroundTasks.append(self)
        self.query_every_sec = query_every_sec
        self.current_playback = playback
        self.position_list = deque(maxlen=1000) # save the last 1000 positions
        
    def Action(self):
	    self.position_list.append( self.current_playback.GetPosition() )
	    logger.info(" Curr Position = %d " % int(self.position_list[-1]))

    def Cleanup(self):
        #THINK: do I need to print all the positions ?, 
        # what else should I do with them ? show them on screen ? :)
        pass
