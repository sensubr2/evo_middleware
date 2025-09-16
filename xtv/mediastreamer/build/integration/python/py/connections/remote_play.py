from media_conn import MediaConnection, RemoteConnectionMixing
from server import MslSystem, MSL_TEST_FAIL, MSL_ASSERT

import logging
logger = logging.getLogger("MSL")
'''
Changes
- implemented WaitForEOCI as in HN_WaitForEOCI.lrs
- implemented AudioSwitching
'''

#TODO: PCR changes

class RemotePlaybackConnection(MediaConnection, RemoteConnectionMixing):
    vfileLocator = None
    defaultAudioIndex = 1
    currentAudioIndex = None
    sciHandle = None
    client_media_conn = None

    def __init__(self,name, service=None, client=None, gateway=None,
                 uri_tag=0x1234,cmd_id=0x1111, initial_speed = 1000, initial_position=None, **kwargs):
        MediaConnection.__init__(self, name, service, **kwargs)
        RemoteConnectionMixing.__init__(self, client, gateway, cmd_id, uri_tag, **kwargs)
        self.drm_data = dict()
        self.job_type = self.gateway.SYSTEMJOB_TYPE_PLAY_TO_HTTP
        #TODO: move those to RandomAccessMixing
        self.initial_speed = initial_speed
        if initial_position:
            self.initial_position = initial_position
        else:
            self.initial_position = (self.gateway.MSM_REF_POINT_VSTART, 0)

        if service: self.service = service

    def _allocate_resources_gateway(self):
        status, self.destLocator = self.gateway.CONN_PLAY_CreateNetworkDestLocator(self.cmd_id)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_CreateNetworkDestLocator failed")
        
        status, self.vfileLocator = \
            self.gateway.CONN_RECORD_GetVfileLoc(MslSystem.VFilesDB, self.name)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_RECORD_GetVfileLoc failed")
        
        status, self.vfileHandle, self.srcLocator = \
            self.gateway.MFS_CloneVfileByLocator(self.vfileLocator, True, True)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.MFS_CloneVfileByLocator failed")

    def _create_and_prepare_gateway(self):
        status, self.media_conn = self.gateway.CONN_PLAY_Create_Ex(MslSystem.getSessionHandle(),
            self.srcLocator, self.destLocator, self.mdmHandle,
            self.gateway.MCM_MEDIACONN_TYPE_PLAY_TO_HTTP)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_Create_Ex failed")

        status = self.gateway.CONN_PLAY_SetSpeed(self.media_conn, self.initial_speed)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_SetSpeed failed")

        status, speed = self.gateway.CONN_PLAY_WaitForSpeed(self.media_conn,
            self.gateway.MSM_SP_NFY_REASON_UPDATE , self.gateway.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForSpeed failed")
        self.speed =  self.initial_speed
 
        msm_position = self.gateway.MSM_POSITION()
        msm_position.vfile_offset_msec.relative_to = self.initial_position[0] #self.gateway.MSM_REF_POINT_VSTART
        msm_position.vfile_offset_msec.offset = self.initial_position[1] 

        status = self.gateway.CONN_PLAY_SetPosition(self.media_conn, self.gateway.MSM_UNIT_V_OFFSET, msm_position)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_SetPosition failed")

        pPosition = self.gateway.MSM_POSITION()
        status, pUnits = self.gateway.CONN_PLAY_WaitForPosition(self.media_conn,
            self.gateway.MSM_SP_NFY_REASON_UPDATE , self.gateway.MSM_SP_STATUS_OK ,10, pPosition)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForPosition failed")

        self.sendDTI()

        status = self.gateway.CONN_PLAY_Prepare(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_Prepare failed")

        status, psiHandle = self.gateway.CONN_PLAY_WaitForMso(self.media_conn,
            self.gateway.SYSTEMOBJECT_TYPE_PSI, self.gateway.SYSTEMOBJECT_STATUS_OK, 60)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForMso failed")

        status, vgv_obj_handle = self.gateway.VGDRM_RetrieveAndSetLicenseIdAndBlob(MslSystem.VFilesDB, self.name)
        status, drmi_handle = self.gateway.VGDRM_CreateDRMIObject(self.media_conn, self.job_type)

        if vgv_obj_handle is not 0:
            status, drmi_handle = self.gateway.VGDRM_UpdateIdentifierInDrmi(vgv_obj_handle, drmi_handle)

        status = self.gateway.CONN_PLAY_SetMso(self.media_conn, drmi_handle)

        #status, casiHandle = self.gateway.CONN_PLAY_WaitForMso(self.media_conn,
        #    self.gateway.SYSTEMOBJECT_TYPE_CASI,  self.gateway.SYSTEMOBJECT_STATUS_OK, 40)
        status, casiHandle = self.gateway.CONN_PLAY_WaitForCASIHack(self.media_conn,
            self.gateway.SYSTEMOBJECT_STATUS_OK, 40)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForCASIHack failed")

        if casiHandle is not 0:
            status, self.drm_data['license_id'], self.drm_data['license_blob'] = self.gateway.VGDRM_GetDRMVars(casiHandle, 32, 4096)
            MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.VGDRM_GetDRMVars failed")
            status = self.gateway.SYSTEMOBJECT_Delete(casiHandle)
            MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_Delete failed")
        else:
            self.drm_data['license_id']="EMPTY LICENSE"
            self.drm_data['license_blob']="EMPTY BLOB"

        status = self.gateway.SYSTEMOBJECT_Delete(psiHandle)
        MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_Delete failed")

    def _prepare_setup_gateway(self):

        status, pSystemException = self.gateway.CONN_PLAY_WaitForState(self.media_conn,
            self.gateway.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForState failed")

        status, self.pat_details = self.gateway.GetPATDetails(self.gateway.SYSTEMOBJECT_PSI_BA_MAX_BYTES)
        MSL_ASSERT(status==self.gateway.SIM_DEVICEMAN_STATUS_OK, "gateway.GetPATDetails failed")
        
        status, self.pmt_details = self.gateway.GetPMTDetails(self.gateway.SYSTEMOBJECT_PSI_BA_MAX_BYTES)
        MSL_ASSERT(status==self.gateway.SIM_DEVICEMAN_STATUS_OK, "gateway.GetPMTDetails failed")

    def _create_and_prepare_client(self):
        status, self.client_media_conn = self.client.CONN_PLAY_Create_Ex(self.clientSessionHandle,
                               self.clientSrcLocator, self.clientDestLocator, self.clientMdmHandle,
                               self.client.MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_Create_Ex failed")

        status = self.client.CONN_PLAY_Prepare(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_Prepare failed")


    def _prepare_setup_client(self):
        status, psiHandle = self.client.CONN_PLAY_CreatePsiAndSetIt(self.client_media_conn,
                                self.pat_details, len(self.pat_details),
                                self.pmt_details, len(self.pmt_details) )
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_CreatePsiAndSetIt failed")

        #TODO: fix this in LiveConnection and PlayConnection
        # wait for SCI for 40sec
        status, self.sciHandle = self.client.CONN_PLAY_WaitForMso(self.client_media_conn,
            self.client.SYSTEMOBJECT_TYPE_SCI,  self.client.SYSTEMOBJECT_STATUS_OK, 40)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForMso(SCI) failed")
        
        status, scsiHandle = self.client.STREAM_CreateSCSIbySCI(self.sciHandle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.STREAM_CreateSCSIbySCI failed")

        self.currentAudioIndex = self.defaultAudioIndex

        status = self.client.CONN_PLAY_SetMso(self.client_media_conn,
                                                scsiHandle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_SetMso failed")

        status, drmi_handle = self.client.VGDRM_CreateDRMIObject(self.client_media_conn, self.client.SYSTEMJOB_TYPE_STREAM_FROM_HTTP)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.VGDRM_CreateDRMIObject failed")

        status, vgv_obj_handle = self.client.VGDRM_SetDRMVars(len(self.drm_data['license_id']), self.drm_data['license_id'], len(self.drm_data['license_blob']), self.drm_data['license_blob'])
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.VGDRM_SetDRMVars failed")

        status, drmi_handle = self.client.VGDRM_UpdateIdentifierInDrmi(vgv_obj_handle, drmi_handle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.VGDRM_UpdateIdentifierInDrmi failed")

        status = self.client.CONN_PLAY_SetMso(self.client_media_conn, drmi_handle)

        status, pSystemException = self.client.CONN_PLAY_WaitForState(self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForState failed")

        status = self.client.SYSTEMOBJECT_Delete(self.sciHandle)
        MSL_ASSERT(status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_Delete failed")

        status = self.client.SYSTEMOBJECT_Delete(psiHandle)
        MSL_ASSERT(status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_Delete failed")

        status = self.client.SYSTEMOBJECT_Delete(scsiHandle)
        MSL_ASSERT(status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_Delete failed")
        
        status = self.client.VGDRM_License_DestroyObject(vgv_obj_handle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.VGDRM_License_DestroyObject failed")


    def _release_resources_client(self):
        status = self.client.SYSTEMLOCATOR_Delete(self.clientSrcLocator)
        MSL_ASSERT(status==self.client.SYSTEMLOCATOR_STATUS_OK, "client.SYSTEMLOCATOR_Delete failed")
        self.clientSrcLocator = None

        status = self.client.SYSTEMLOCATOR_Delete(self.clientDestLocator)
        MSL_ASSERT(status==self.client.SYSTEMLOCATOR_STATUS_OK, "client.SYSTEMLOCATOR_Delete failed")
        self.destLocator = None

        status = self.client.MDM_DeleteMdmHandle(self.clientMdmHandle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.MDM_DeleteMdmHandle failed")
        self.clientMdmHandle = None

    def _release_resources_gateway(self):

        status = self.gateway.MFS_CloseVfile(self.vfileHandle)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "MFS_CloseVfile failed")

        status = self.gateway.SimDevicemanMockReleaseLocator(self.srcLocator)
        MSL_ASSERT(status==self.gateway.SIM_DEVICEMAN_STATUS_OK, "gateway.SimDevicemanMockReleaseLocator failed")
        self.srcLocator = None

        status = self.gateway.SYSTEMLOCATOR_Delete(self.destLocator)
        MSL_ASSERT(status==self.gateway.SYSTEMLOCATOR_STATUS_OK, "gateway.SYSTEMLOCATOR_Delete failed")
        self.destLocator = None

        status = self.gateway.MDM_DeleteMdmHandle(self.mdmHandle)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.MDM_DeleteMdmHandle failed")
        self.mdmHandle = None

    def SetPosition(self, offset, relative_to=None):
        if relative_to is None: relative_to = self.gateway.MSM_REF_POINT_VSTART
        msm_position = self.gateway.MSM_POSITION()
        msm_position.vfile_offset_msec.relative_to = relative_to
        msm_position.vfile_offset_msec.offset = offset

        status = self.gateway.CONN_PLAY_SetPosition(self.media_conn,
            self.gateway.MSM_UNIT_V_OFFSET, msm_position)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_SetPosition failed")

        pPosition = self.gateway.MSM_POSITION()
        status, pUnits = self.gateway.CONN_PLAY_WaitForPosition(self.media_conn,
            self.gateway.MSM_SP_NFY_REASON_UPDATE ,
            self.gateway.MSM_SP_STATUS_OK ,10, pPosition)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForPosition failed")

    def GetPosition(self, relative_to=None):
        if relative_to is None: relative_to = self.gateway.MSM_REF_POINT_VSTART

        status = self.gateway.CONN_PLAY_GetPosition(self.media_conn, relative_to, self.gateway.MSM_UNIT_V_OFFSET)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "CONN_PLAY_SetPosition failed")

        pPosition = self.gateway.MSM_POSITION()
        status, pUnits = self.gateway.CONN_PLAY_WaitForPosition(self.media_conn,
            self.gateway.MSM_SP_NFY_REASON_QUERY , self.gateway.MSM_SP_STATUS_OK ,10, pPosition)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForPosition failed")

        return pPosition.vfile_offset_msec.offset
        # TODO: add validation
        # status = self.gateway.UTIL_ValidatePosition( pPosition.vfile_offset_ms.offset)

    def SetSpeed(self, speed):

        status = self.gateway.CONN_PLAY_SetSpeed(self.media_conn, speed)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_SetSpeed failed")
        
        status, new_speed = self.gateway.CONN_PLAY_WaitForSpeed(self.media_conn,
            self.gateway.MSM_SP_NFY_REASON_UPDATE ,
            self.gateway.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForSpeed failed")
        self.speed = new_speed

        MSL_ASSERT(speed==new_speed,
            "Speed hasn't changed [%d]!=[%d]" % (speed, new_speed))

    def WaitForEOCI(self, timeout, type=None):
        ''' Wait for Edge Of Content Information , type BOF/EOF'''

        # first wait for EOCI in client
        status, ecoiHandle = self.client.CONN_PLAY_WaitForMso(self.client_media_conn,
            self.client.SYSTEMOBJECT_TYPE_EOCI, self.client.SYSTEMOBJECT_STATUS_OK, timeout)

        MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "EOCI didn't arrive in Client")

        map_eoci = dict(
                BOF=self.client.SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT,
                EOF=self.client.SYSTEMOBJECT_EOCI_END_OF_CONTENT
            )
        if type in map_eoci:
            type = map_eoci[type]
            
            status, value = self.client.SYSTEMOBJECT_GetInteger(ecoiHandle,
                self.client.SYSTEMOBJECT_EOCI_PROPID_I_TYPE)
            MSL_ASSERT( status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_GetInteger failed")
            MSL_ASSERT( type == value ,"Got wrong type of EOCI")

        
        status = self.client.SYSTEMOBJECT_Delete(ecoiHandle)
        MSL_ASSERT(status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_Delete failed")

        #TODO: fix this when this magic number is define in MSM .h files
        status = self.gateway.CONN_PLAY_SetSpeed(self.media_conn, 5000000)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_SetSpeed failed")
        
        status, new_speed = self.gateway.CONN_PLAY_WaitForSpeed(self.media_conn,
            self.gateway.MSM_SP_NFY_REASON_UPDATE ,
            self.gateway.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForSpeed failed")

        MSL_ASSERT(self.speed == new_speed, "Speed changed unexpectedly [%d]!=[%d]" % (self.speed, new_speed))

        # get the EOCI in gateway
        status, ecoiHandle = self.gateway.CONN_PLAY_WaitForMso(self.media_conn,
            self.gateway.SYSTEMOBJECT_TYPE_EOCI, self.gateway.SYSTEMOBJECT_STATUS_OK, timeout)
        MSL_ASSERT(status == self.gateway.MSL_SRV_STATUS_OK, "EOCI didn't arrive in Gateway")

        map_eoci = dict(
                BOF=self.gateway.SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT,
                EOF=self.gateway.SYSTEMOBJECT_EOCI_END_OF_CONTENT
            )
        if type in map_eoci:
            type = map_eoci[type]
            status, value = self.gateway.SYSTEMOBJECT_GetInteger(ecoiHandle,
                self.gateway.SYSTEMOBJECT_EOCI_PROPID_I_TYPE)
            MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_GetInteger failed")
            MSL_ASSERT( type == value ,"Got wrong type of EOCI")

        status = self.gateway.SYSTEMOBJECT_Delete(ecoiHandle)
        MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_Delete failed")

    def SwitchAudio(self, index, reason="USER_CHANGE"):
        """
        Switch audio by index, default reason is EVENT_CHANGE
        """
        reason_map = dict(
            EVENT_CHANGE    = self.client.SYSTEMOBJECT_SCSI_STREAM_REASON_TYPE_EVENT_CHANGE,
            PMT_CHANGE      = self.client.SYSTEMOBJECT_SCSI_STREAM_REASON_TYPE_PMT_CHANGE,
            USER_CHANGE     = self.client.SYSTEMOBJECT_SCSI_STREAM_REASON_TYPE_USER_CHANGE,
        )
        reason = reason_map[reason]

        # create the MSO, set the reason of change, and set it
        status, sciAudioSelectedHandle = self.client.STREAM_CreateSCSIbySCIWithId(index,
            self.sciHandle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.STREAM_CreateSCSIbySCIWithId failed")

        status, sciAudioSelectedHandle = self.client.SYSTEMOBJECT_SetInteger(sciAudioSelectedHandle,
            self.client.SYSTEMOBJECT_SCSI_PROPID_I_AUDIO_STREAM_CHANGE_REASON, reason)
        MSL_ASSERT(status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_SetInteger failed")

        status = self.client.CONN_PLAY_SetMso(self.client_media_conn,
                                                sciAudioSelectedHandle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_SetMso failed")

        if reason == self.client.SYSTEMOBJECT_SCSI_STREAM_REASON_TYPE_USER_CHANGE:
            # if it's by the user, wait for suspend state, and set position to current
            status, pSystemException = self.client.CONN_PLAY_WaitForState(self.client_media_conn,
                self.client.MCM_MEDIACONN_STATE_SUSPENDED, 10)
            MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForState failed")

            self.SetPosition(0, relative_to=self.gateway.MSM_REF_POINT_CURRENT)

        # cleanup
        status = self.client.SYSTEMOBJECT_Delete(sciAudioSelectedHandle)
        MSL_ASSERT(status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_Delete failed")

        self.currentAudioIndex = index

    def Prepare(self):
        self._allocate_resources_gateway()
        self._request_mdm_handle()

        self._allocate_resources_client()
        self._request_client_mdm_handle()

        self._create_and_prepare_gateway()
        self._prepare_setup_gateway()
        self.RunGateway()

        self._create_and_prepare_client()
        self._prepare_setup_client()

    def RunGateway(self):
        status = self.gateway.CONN_PLAY_Run(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_Run failed")

    def RunClient(self):
        logger.info("run client")
        status = self.client.CONN_PLAY_Run(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_Run failed")
        
        status, pSystemException = self.client.CONN_PLAY_WaitForState(self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_RUNNING, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForState failed")
        
        if self.wait_for_decoding:
            status = self.client.CONN_WaitForDecoding(True,self.client_media_conn,self.speed,10,10,self.client.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_WaitForDecoding failed")
    
        if self.display_target == self.target.TARGET_PIP:
            status = self.client.BEM_ResizePlaneForPip(self.display_target)
            MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "client.BEM_ResizePlaneForPip failed")

        if not self.display_target == self.target.TARGET_FASTZAPPING:
            status = self.client.BEM_MakeVisibleByTarget(self.display_target, True)
            MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "client.BEM_MakeVisible failed")

    def Run(self):
        self.RunClient()
        # no need to run gateway, already run after prepare stage

    def StopGateway(self):
        status = self.gateway.CONN_PLAY_Stop(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_Stop failed")
        
        status, pSystemException = self.gateway.CONN_PLAY_WaitForState(self.media_conn,
            self.gateway.MCM_MEDIACONN_STATE_STOPPED, 10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForState failed")

    def StopClient(self):
        status = self.client.CONN_PLAY_Stop(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_Stop failed")
        
        status, pSystemException = self.client.CONN_PLAY_WaitForState(self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_STOPPED, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForState failed")

        status = self.gateway.CONN_PLAY_GetSpeed(self.media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_GetSpeed failed")

        status, current_speed = self.gateway.CONN_PLAY_WaitForSpeed(self.media_conn,
            self.gateway.MSM_SP_NFY_REASON_QUERY,
            self.gateway.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForSpeed failed")
        
        if self.wait_for_decoding:
            status = self.client.CONN_WaitForDecoding(False,self.client_media_conn,current_speed,10,10,self.client.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_WaitForDecoding failed")

        if not self.display_target == self.client.TARGET_FASTZAPPING:
            status = self.client.BEM_MakeVisibleByTarget(self.display_target, False)
            MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "client.BEM_MakeVisible failed")

    def Stop(self):
        self.StopGateway()
        self.StopClient()

    def DestroyGateway(self):
        status = self.gateway.CONN_PLAY_Free(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_Free failed")
        
        status, pSystemException = self.gateway.CONN_PLAY_WaitForState(self.media_conn,
            self.gateway.MCM_MEDIACONN_STATE_FREED, 10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForState failed")

        status = self.gateway.CONN_PLAY_Destroy(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_Destroy failed")
        self._release_resources_gateway()

    def DestroyClient(self):
        status = self.client.CONN_PLAY_Free(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_Free failed")
        
        status, pSystemException = self.client.CONN_PLAY_WaitForState(self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_FREED, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForState failed")

        status = self.client.CONN_PLAY_Destroy(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_Destroy failed")
        self._release_resources_client()

    def Destroy(self):
        self.DestroyGateway()
        self.DestroyClient()
    
    def AutoRestart(self):
        self.autoRestart = True
        self._prepare_setup_gateway()
        # send PSI on the client again
        self._prepare_setup_client()

        self.autoRestart = False
    def __repr__(self):
      return "<RemotePlayback conn:%s, cmd_id:%s>" % (str(self.media_conn), str(self.cmd_id) )
