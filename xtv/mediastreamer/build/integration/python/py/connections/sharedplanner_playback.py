
from media_conn import MediaConnection, RemoteConnectionMixing
from server import MslSystem, MSL_TEST_FAIL, MSL_ASSERT, BackgroundTasks

import logging
logger = logging.getLogger("MSL")

class SharedPlannerPlaybackConnection(MediaConnection, RemoteConnectionMixing):

    def __init__(self, name, service=None, client="CL1", gateway="GW", uri="EventA"):
        RemoteConnectionMixing.__init__(self, client=client, gateway=gateway)
        self.name = name
        self.uri = uri
        self.job_type = self.gateway.SYSTEMJOB_TYPE_PLAY_NFF_TO_HTTP
        self.client_job_type = self.client.SYSTEMJOB_TYPE_PLAY_NFF_FROM_HTTP
       
        status, self.nff_port = self.gateway.SP_GetSharedPlannerServerPort()
        self.initial_speed = 1000

        status = self.client.SYSINIT_SetActivityState(self.client.SYSINIT_API_ActivityStateRequestPVR)
        MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "client.SYSINIT_SetActivityState 0x%X" % status)

        if service:
            self.service = service
            self.Prepare(service)
    
    def _allocate_resources_client(self):
        status , self.clientDestLocator = self.client.BEM_CreateDestLocator(1) #TODO write what's 1
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.BEM_CreateDestLocator failed")

        status, self.clientSrcLocator = self.client.SYSTEMLOCATOR_CreateEmpty (self.client.SYSTEMLOCATOR_PROTOCOL_LOCAL, 
            self.client.SYSTEMLOCATOR_TYPE_NETWORK_SOURCE) 
        MSL_ASSERT(status==self.client.SYSTEMLOCATOR_STATUS_OK, "client.SYSTEMLOCATOR_CreateEmpty failed")
        # TODO: read from config
        NFFPath = "nffstream/msl"
        url = "http://%s:%s/%s/%s.nff" % (self.gateway_ip, self.nff_port, NFFPath, self.uri)
        status = self.client.SYSTEMLOCATOR_SetStringProperty (self.clientSrcLocator, 
            self.client.SYSTEMLOCATOR_PROPID_S_URI, url)
        MSL_ASSERT(status==self.client.SYSTEMLOCATOR_STATUS_OK, "client.SYSTEMLOCATOR_SetStringProperty failed")


    def _request_client_mdm_handle(self):
        jobInfo = self.client.JOB_CONCURRENT_INFO()
        # fill the parameters of jobInfo
        jobInfo.job_type = self.client.SYSTEMJOB_TYPE_PLAY_NFF_FROM_HTTP
        jobInfo.source_locator = self.clientSrcLocator
        jobInfo.destination_locator = self.clientDestLocator
        jobInfo.reuse_mdm_handle = self.client.MDM_HANDLE_INVALID
        jobInfo.preserve_mdm_handle = self.client.MDM_HANDLE_INVALID

        status, self.clientMdmHandle = self.client.MDM_QueryConcurrency(jobInfo)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.MDM_QueryConcurrency failed")
        del jobInfo

    def _create_and_prepare_client(self):
        status, self.client_media_conn = self.client.CONN_PLAY_Create_Ex(self.clientSessionHandle,
                               self.clientSrcLocator, self.clientDestLocator, self.clientMdmHandle,
                               self.client.MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_Create_Ex failed")

        status = self.client.CONN_PLAY_SetSpeed(self.client_media_conn, self.initial_speed)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_SetSpeed failed")

        status, speed = self.client.CONN_PLAY_WaitForSpeed(self.client_media_conn,
            self.client.MSM_SP_NFY_REASON_UPDATE , self.client.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForSpeed failed")
        
        msm_position = self.client.MSM_POSITION()
        msm_position.vfile_offset_msec.relative_to = self.client.MSM_REF_POINT_VSTART
        msm_position.vfile_offset_msec.offset = 0

        status = self.client.CONN_PLAY_SetPosition(self.client_media_conn, self.client.MSM_UNIT_V_OFFSET, msm_position)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_SetPosition failed")

        status = self.client.CONN_PLAY_Prepare(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_Prepare failed")

    def _prepare_setup_client(self):
        status = self.client.CONN_PLAY_WaitForMsoAndSetIt(self.client_media_conn,
            self.client.SYSTEMOBJECT_TYPE_SCI, self.client.SYSTEMOBJECT_STATUS_OK, 40, 1, 0, 1)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForMsoAndSetIt failed")
        '''
        # DO we have DRM in Shared Planner ?
        status, vgv_obj_handle = self.client.VGDRM_RetrieveAndSetLicenseIdAndBlob(MslSystem.VFilesDB, self.name)
        status, drmi_handle = self.client.VGDRM_CreateDRMIObject(self.client_media_conn, self.job_type)

        if vgv_obj_handle != 0:
            status, drmi_handle = self.client.VGDRM_UpdateIdentifierInDrmi(vgv_obj_handle, drmi_handle)

        if vgv_obj_handle != 0:
            status = self.client.CONN_PLAY_SetMso(self.media_conn, drmi_handle)
        '''

        status, casiHandle = self.client.CONN_PLAY_WaitForMso(self.client_media_conn,
            self.client.SYSTEMOBJECT_TYPE_CASI, self.client.SYSTEMOBJECT_STATUS_OK, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForMso failed")

        status, isValid = self.client.UTIL_ValidateSystemObject(casiHandle, self.client.MSL_SRV_VALID_AUTHORIZED)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.UTIL_ValidateSystemObject failed")

        status = self.client.SYSTEMOBJECT_Delete(casiHandle)
        MSL_ASSERT(status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_Delete failed")

        status, pSystemException = self.client.CONN_PLAY_WaitForState(self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForState failed")

        MSL_ASSERT(pSystemException==self.client.SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION, "Failed to validate NO EXCEPTION!")

    def _allocate_resources_gateway(self):
    
        status, self.destLocator = self.gateway.SYSTEMLOCATOR_CreateEmpty (self.gateway.SYSTEMLOCATOR_PROTOCOL_LOCAL, 
            self.gateway.SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION) 
        MSL_ASSERT(status==self.gateway.SYSTEMLOCATOR_STATUS_OK, "gateway.SYSTEMLOCATOR_CreateEmpty failed")
        
        status = self.gateway.SYSTEMLOCATOR_SetStringProperty (self.destLocator, 
            self.gateway.SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS, self.client_ip)
        MSL_ASSERT(status==self.gateway.SYSTEMLOCATOR_STATUS_OK, "gateway.SYSTEMLOCATOR_SetStringProperty failed")
        
        status = self.gateway.SYSTEMLOCATOR_SetStringProperty (self.destLocator, 
            self.gateway.SYSTEMLOCATOR_PROPID_S_CONTENT_URI, self.uri)
        MSL_ASSERT(status==self.gateway.SYSTEMLOCATOR_STATUS_OK, "gateway.SYSTEMLOCATOR_SetStringProperty failed")
        
        status, self.vfileLocator = \
            self.gateway.CONN_RECORD_GetVfileLoc(MslSystem.VFilesDB, self.name)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_RECORD_GetVfileLoc failed")
        
        status, self.vfileHandle, self.srcLocator = \
            self.gateway.MFS_CloneVfileByLocator(self.vfileLocator, True, True)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.MFS_CloneVfileByLocator failed")
        
    def _create_and_prepare_gateway(self):
        status, self.media_conn = self.gateway.CONN_PLAY_Create_Ex(MslSystem.getSessionHandle(),
            self.srcLocator, self.destLocator, self.mdmHandle,
            self.gateway.MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_Create_Ex failed")

        status = self.gateway.CONN_PLAY_Prepare(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_Prepare failed")
        
        status, pSystemException = self.gateway.CONN_PLAY_WaitForState(self.media_conn,
            self.gateway.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForState failed")

    def _release_resources_client(self):
        if self.clientSrcLocator:
            status = self.client.SYSTEMLOCATOR_Delete(self.clientSrcLocator)
            MSL_ASSERT(status==self.client.SYSTEMLOCATOR_STATUS_OK, "client.SYSTEMLOCATOR_Delete failed")
            self.clientSrcLocator = None
        if self.clientDestLocator:
            status = self.client.SYSTEMLOCATOR_Delete(self.clientDestLocator)
            MSL_ASSERT(status==self.client.SYSTEMLOCATOR_STATUS_OK, "client.SYSTEMLOCATOR_Delete failed")
            self.destLocator = None
        if self.clientMdmHandle:
            status = self.client.MDM_DeleteMdmHandle(self.clientMdmHandle)
            MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.MDM_DeleteMdmHandle failed")
            self.clientMdmHandle = None

    def _release_resources_gateway(self):
        status = self.gateway.MFS_CloseVfile(self.vfileHandle)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "MFS_CloseVfile failed")

        if self.srcLocator:
            pass
            # TODO: check why this is failing ? this locator could be leaking
            #status = self.gateway.SimDevicemanMockReleaseLocator(self.srcLocator)
            #MSL_ASSERT(status==self.gateway.SIM_DEVICEMAN_STATUS_OK, "gateway.SimDevicemanMockReleaseLocator failed")
            #self.srcLocator = None

        if self.destLocator:
            status = self.gateway.SYSTEMLOCATOR_Delete(self.destLocator)
            MSL_ASSERT(status==self.gateway.SYSTEMLOCATOR_STATUS_OK, "gateway.SYSTEMLOCATOR_Delete failed")
            self.destLocator = None
        if self.mdmHandle:
            status = self.gateway.MDM_DeleteMdmHandle(self.mdmHandle)
            MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.MDM_DeleteMdmHandle failed")
            self.mdmHandle = None
        
    def RunClient(self):
        logger.info("run client")
        status = self.client.CONN_PLAY_Run(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_Run failed")
        
        status, pSystemException = self.client.CONN_PLAY_WaitForState(self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_RUNNING, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForState failed")

        status = self.client.CONN_PLAY_GetSpeed(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_GetSpeed failed")

        status, current_speed = self.client.CONN_PLAY_WaitForSpeed(self.client_media_conn,
                                                self.client.MSM_SP_NFY_REASON_QUERY,
                                                self.client.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForSpeed failed")

        status = self.client.CONN_WaitForDecoding(True,self.client_media_conn,current_speed,10,10,self.client.SYSTEMOBJECT_STATUS_OK)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_WaitForDecoding failed")

        status = self.client.BEM_MakeVisible(True)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.BEM_MakeVisible failed")
        
    def RunGateway(self):
        status = self.gateway.CONN_PLAY_Run(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_Run failed")

        status, pSystemException = self.gateway.CONN_PLAY_WaitForState(self.media_conn,
            self.gateway.MCM_MEDIACONN_STATE_RUNNING, 10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForState failed")
        
    def Prepare(self, service):
        self.service = service
        self._allocate_resources_client()
        self._request_client_mdm_handle()
        self._create_and_prepare_client()

        status, self.pHttpConn, self.pMSMCookie, self.client_ip, self.uri = self.gateway.SP_WaitForNetwork(0)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.SP_WaitForNetwork")        
        self._allocate_resources_gateway()
        self._request_mdm_handle()
        self._create_and_prepare_gateway()
        self.RunGateway()

        status = self.gateway.SP_NotifyNetworkStatus(self.pHttpConn, self.pMSMCookie, 
            self.gateway.MSM_NETWORK_STATUS_OK)        
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.SP_NotifyNetworkStatus")        
        
        self._prepare_setup_client()
        
    def Run(self):
        self.RunClient()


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

        status = self.client.CONN_PLAY_GetSpeed(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_GetSpeed failed")

        status, current_speed = self.client.CONN_PLAY_WaitForSpeed(self.client_media_conn,
            self.client.MSM_SP_NFY_REASON_QUERY,
            self.client.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForSpeed failed")

        status = self.client.CONN_WaitForDecoding(False,self.client_media_conn,
                current_speed, 10, 10, self.client.SYSTEMOBJECT_STATUS_OK)

        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_WaitForDecoding failed")

        status = self.client.BEM_MakeVisible(False)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "BEM_MakeVisible failed")

    def Stop(self):
        self.StopClient()
        self.StopGateway()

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
        self.DestroyClient()
        self.DestroyGateway()

    def SetPosition(self, offset, relative_to=None):
        if relative_to is None: relative_to = self.client.MSM_REF_POINT_VSTART
        msm_position = self.client.MSM_POSITION()
        msm_position.vfile_offset_msec.relative_to = relative_to
        msm_position.vfile_offset_msec.offset = offset

        status = self.client.CONN_PLAY_SetPosition(self.client_media_conn,
            self.client.MSM_UNIT_V_OFFSET, msm_position)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_SetPosition failed")

        pPosition = self.client.MSM_POSITION()
        status, pUnits = self.client.CONN_PLAY_WaitForPosition(self.client_media_conn,
            self.client.MSM_SP_NFY_REASON_UPDATE ,
            self.client.MSM_SP_STATUS_OK ,10, pPosition)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForPosition failed")

    def SetSpeed(self, speed):
        status = self.client.CONN_PLAY_SetSpeed(self.client_media_conn, speed)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_SetSpeed failed")

        status, new_speed = self.client.CONN_PLAY_WaitForSpeed(self.client_media_conn,
            self.client.MSM_SP_NFY_REASON_UPDATE ,
            self.client.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_WaitForSpeed failed")
        self.speed = new_speed

        MSL_ASSERT(speed==new_speed,
            "Speed hasn't changed [%d]!=[%d]" % (speed, new_speed))

    def WaitForEOCI(self, timeout, type=None):
        ''' Wait for Edge Of Content Information , type BOF/EOF'''
        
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
            MSL_ASSERT( status == self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_GetInteger failed")
            MSL_ASSERT( type == value ,"Got wrong type of EOCI")


        status = self.client.SYSTEMOBJECT_Delete(ecoiHandle)
        MSL_ASSERT(status == self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_Delete failed")

    def __repr__(self):
      return "<SharedPlannerPlaybackConnection conn:%s, cmd_id:%s>" % (str(self.media_conn), str(self.cmd_id) )



