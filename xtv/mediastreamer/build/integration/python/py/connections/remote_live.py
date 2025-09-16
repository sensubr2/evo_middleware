from media_conn import MediaConnection, RemoteConnectionMixing
from server import MslSystem, MSL_ASSERT

import logging
logger = logging.getLogger("MSL")

class RemoteLiveConnection(MediaConnection, RemoteConnectionMixing):

    defaultAudioIndex = 1
    currentAudioIndex = None
    autoRestart = False
    vgv_obj_handle = None

    def __init__(self,name, service=None, client=None, gateway=None,
                 cmd_id=0x1111, uri_tag=0x1234, **kwargs):
        MediaConnection.__init__(self, name, service, **kwargs)
        RemoteConnectionMixing.__init__(self, client, gateway, cmd_id, uri_tag, **kwargs)
        self.job_type = self.gateway.SYSTEMJOB_TYPE_LIVE_TO_HTTP
        self.drm_data = dict()
        if service:
            self.service = service
            #self.Prepare(service)

    def _allocate_resources_gateway(self):
        status, self.destLocator = self.gateway.CONN_PLAY_CreateNetworkDestLocator(self.cmd_id)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_CreateNetworkDestLocator failed")

        status ,self.srcLocator = self.gateway.STREAM_CreateLocatorByServiceId(self.service)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.STREAM_CreateLocatorByServiceId failed")

        status ,tsStreamType, specInversion, carrierNetworkId = \
            self.gateway.STREAM_GetBroadcasterConfigurationByServiceId(self.service)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.STREAM_GetBroadcasterConfigurationByServiceId failed")

        status, dsi_type = self.gateway.STREAM_GetDsiObjectTypeByServiceId(self.service)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.STREAM_GetDsiObjectTypeByServiceId failed")
        status, dsiHandle = self.gateway.STREAM_CreateMsoByServiceId(self.service, dsi_type)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.STREAM_CreateMsoByServiceId failed")

        status = self.gateway.SimDeliveryMockSetMsoByLocator (self.name, self.srcLocator, dsiHandle)
        broadcast_config = self.gateway.BROADCASTER_CONFIGURATION()
        broadcast_config.transportStreamType = tsStreamType
        broadcast_config.spectrumInversion = specInversion
        broadcast_config.carrierNetworkId = carrierNetworkId

        status = self.gateway.SimDeliveryMockSetBroadcasterConfiguration(self.srcLocator, broadcast_config)
        MSL_ASSERT(status==self.gateway.SIM_DELIVERY_STATUS_OK, "gateway.SimDeliveryMockSetBroadcasterConfiguration failed")
        
        status, sciHandle = self.gateway.STREAM_CreateMsoByServiceId(self.service, self.gateway.SYSTEMOBJECT_TYPE_SCI)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.STREAM_CreateMsoByServiceId failed")

        status = self.gateway.SimDevicemanMockSetMsoByLocator (self.srcLocator, sciHandle)
        MSL_ASSERT(status==self.gateway.SIM_DEVICEMAN_STATUS_OK, "gateway.SimDevicemanMockSetMsoByLocator  failed")
        del broadcast_config

        status = self.gateway.SYSTEMOBJECT_Delete(sciHandle)
        MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")

        status = self.gateway.SimDevicemanMockSetServiceIdByLocator(self.srcLocator, self.service)
        MSL_ASSERT(status==self.gateway.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockSetServiceIdByLocator failed")

    def _create_and_prepare_gateway(self):
        status, self.media_conn = self.gateway.CONN_LIVE_Create_Ex(MslSystem.getSessionHandle(),
                self.srcLocator, self.destLocator, self.mdmHandle,
                self.gateway.MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_Create_Ex failed")


        self.sendDTI()

        status = self.gateway.CONN_LIVE_Prepare(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_Prepare failed")

    def _prepare_setup_gateway(self):
        status, ssiHandle = self.gateway.UTIL_TuneToService(self.media_conn, 10 ) #10 sec timeout
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.UTIL_TuneToService failed")
        
        status = self.gateway.SYSTEMOBJECT_Delete(ssiHandle)
        MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_Delete(SSI) failed")

        status, sciHandle = self.gateway.CONN_LIVE_WaitForMso(self.media_conn,
            self.gateway.SYSTEMOBJECT_TYPE_SCI, self.gateway.SYSTEMOBJECT_STATUS_OK, 20)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_WaitForMso(SCI) failed")

        status, scsiHandle = self.gateway.STREAM_CreateSCSIbySCI(sciHandle)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.STREAM_CreateSCSIbySCI failed")
        
        status = self.gateway.CONN_LIVE_SetMso(self.media_conn, scsiHandle)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_SetMso failed")

        if self.client_type == "Cerberus":
            self.selected_video_pid, self.selected_audio_pid = self.extractPidsFromSCSI(sciHandle, scsiHandle)

        status, psiHandle = self.gateway.CONN_LIVE_WaitForMso(self.media_conn,
            self.gateway.SYSTEMOBJECT_TYPE_PSI, self.gateway.SYSTEMOBJECT_STATUS_OK, 30)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_WaitForMso(PSI) failed")

        status, drmi_handle = self.gateway.VGDRM_CreateDRMIObject(self.media_conn, self.job_type)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "VGDRM_CreateDRMIObject failed")

        if drmi_handle is not 0:
            status = self.gateway.CONN_LIVE_SetMso(self.media_conn, drmi_handle)

        #TODO: TODODRM: CASI is not received in UPC for some reason
        #status, casiHandle = self.gateway.CONN_PLAY_WaitForMso(self.media_conn,
            #self.gateway.SYSTEMOBJECT_TYPE_CASI,  self.gateway.SYSTEMOBJECT_STATUS_OK, 40)
        status, casiHandle = self.gateway.CONN_PLAY_WaitForCASIHack(self.media_conn,
            self.gateway.SYSTEMOBJECT_STATUS_OK, 40)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_PLAY_WaitForCASIHack failed")
        if casiHandle is not 0:
            # TODO: Do we need to check the CASI status?
            #status, isValid = self.gateway.UTIL_ValidateSystemObject(casiHandle, self.gateway.MSL_SRV_VALID_AUTHORIZED)
            #MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.UTIL_ValidateSystemObject failed")

            # It seems we do NOT need to add this license identifier here for remote live (based on WP1823, 5.1.1.1, step 9-10)
            #status, drmsi_handle = self.gateway.VGDRM_GetDrmsiFromCASI(casiHandle)
            #MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.VGDRM_GetDrmsiFromCASI failed")
            #status, self.vgv_obj_handle = self.gateway.VGDRM_GetLicenseIdentifier(drmsi_handle)
            #MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.VGDRM_GetLicenseIdentifier failed")

            # Store the DRM data to pass to the client
            status, self.drm_data['license_id'], self.drm_data['license_blob'] = self.gateway.VGDRM_GetDRMVars(casiHandle, 32, 4096)

            status = self.gateway.SYSTEMOBJECT_Delete(casiHandle)
            MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_Delete failed")
        else:
            self.drm_data['license_id']="EMPTY LICENSE"
            self.drm_data['license_blob']="EMPTY BLOB"

        if not self.autoRestart:
            status, pSystemException = self.gateway.CONN_LIVE_WaitForState(self.media_conn,
                self.gateway.MCM_MEDIACONN_STATE_PREPARED, 30)
            MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_WaitForState failed")

        status = self.gateway.SYSTEMOBJECT_Delete(psiHandle)
        MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_Delete(PSI) failed")

        status = self.gateway.SYSTEMOBJECT_Delete(scsiHandle)
        MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_Delete(SCSI) failed")

        status = self.gateway.SYSTEMOBJECT_Delete(sciHandle)
        MSL_ASSERT(status==self.gateway.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_Delete(SCI) failed")
    
        status, self.pat_details = self.gateway.GetPATDetails(self.gateway.SYSTEMOBJECT_PSI_BA_MAX_BYTES)
        MSL_ASSERT(status==self.gateway.SIM_DEVICEMAN_STATUS_OK, "gateway.GetPATDetails failed")
        
        status, self.pmt_details = self.gateway.GetPMTDetails(self.gateway.SYSTEMOBJECT_PSI_BA_MAX_BYTES)
        MSL_ASSERT(status==self.gateway.SIM_DEVICEMAN_STATUS_OK, "gateway.GetPMTDetails failed")


    def _create_and_prepare_client(self):
        status, self.client_media_conn = self.client.CONN_LIVE_Create_Ex(self.clientSessionHandle,
                               self.clientSrcLocator, self.clientDestLocator, self.clientMdmHandle,
                               self.client.MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_Create_Ex failed")

        status = self.client.CONN_LIVE_Prepare(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_Prepare failed")

    def _prepare_setup_client(self):
        status, psiHandle = self.client.CONN_PLAY_CreatePsiAndSetIt(self.client_media_conn,
                                self.pat_details, len(self.pat_details),
                                self.pmt_details, len(self.pmt_details) )
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_PLAY_CreatePsiAndSetIt failed")
        
        
        
        status, sciHandle = self.client.CONN_LIVE_WaitForMso(self.client_media_conn,
           self.client.SYSTEMOBJECT_TYPE_SCI, self.client.SYSTEMOBJECT_STATUS_OK, 30)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_WaitForMso failed")

        status, scsiHandle = self.client.STREAM_CreateSCSIbySCI(sciHandle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.STREAM_CreateSCSIbySCI failed")
        
        status = self.client.CONN_LIVE_SetMso(self.client_media_conn, scsiHandle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_SetMso failed")

        status, drmi_handle = self.client.VGDRM_CreateDRMIObject(self.client_media_conn, SYSTEMJOB_TYPE_STREAM_FROM_HTTP)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.VGDRM_CreateDRMIObject failed")

        status, vgv_obj_handle = self.client.VGDRM_SetDRMVars(len(self.drm_data['license_id']), self.drm_data['license_id'], len(self.drm_data['license_blob']), self.drm_data['license_blob'])
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "clinet.VGDRM_SetDRMVars failed")
        
        del self.drm_data['license_id']
        del self.drm_data['license_blob']

        status, drmi_handle = self.client.VGDRM_UpdateIdentifierInDrmi(vgv_obj_handle, drmi_handle)

        status = self.client.CONN_LIVE_SetMso(self.client_media_conn, drmi_handle)

        if not self.autoRestart:

            status, pSystemException = self.client.CONN_LIVE_WaitForState(self.client_media_conn,
                self.client.MCM_MEDIACONN_STATE_PREPARED, 30)
            MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_WaitForState failed")

        status = self.client.SYSTEMOBJECT_Delete(psiHandle)
        MSL_ASSERT(status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_Delete failed")

        status = self.client.SYSTEMOBJECT_Delete(sciHandle)
        MSL_ASSERT(status==self.client.SYSTEMOBJECT_STATUS_OK, "client.SYSTEMOBJECT_Delete failed")
        
        status = self.client.VGDRM_License_DestroyObject(vgv_obj_handle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.VGDRM_License_DestroyObject failed")


    def _release_resources_gateway(self):
        status = self.gateway.SimDeliveryMockReleaseLocator(self.name, self.srcLocator)
        MSL_ASSERT(status==self.gateway.SIM_DELIVERY_STATUS_OK, "gateway.SimDeliveryMockReleaseLocator failed")

        status = self.gateway.SimDevicemanMockReleaseLocator(self.srcLocator)
        MSL_ASSERT(status==self.gateway.SIM_DEVICEMAN_STATUS_OK, "gateway.SimDevicemanMockReleaseLocator failed")
        self.srcLocator = None
        
        status = self.gateway.SYSTEMLOCATOR_Delete(self.destLocator)
        MSL_ASSERT(status==self.gateway.SYSTEMLOCATOR_STATUS_OK, "gateway.SYSTEMLOCATOR_Delete failed")
        self.destLocator = None
        
        status = self.gateway.MDM_DeleteMdmHandle(self.mdmHandle)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.MDM_DeleteMdmHandle failed")
        self.mdmHandle = None

    def _release_resources_client(self):
        status = self.client.SYSTEMLOCATOR_Delete(self.clientSrcLocator)
        MSL_ASSERT(status==self.client.SYSTEMLOCATOR_STATUS_OK, "client.SYSTEMLOCATOR_Delete failed")

        status = self.client.SYSTEMLOCATOR_Delete(self.clientDestLocator)
        MSL_ASSERT(status==self.client.SYSTEMLOCATOR_STATUS_OK, "client.SYSTEMLOCATOR_Delete failed")

        status = self.client.MDM_DeleteMdmHandle(self.clientMdmHandle)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.MDM_DeleteMdmHandle failed")


    def Prepare(self):

        self._allocate_resources_gateway()
        self._request_mdm_handle()

        self._allocate_resources_client()
        self._request_client_mdm_handle()

        self._create_and_prepare_gateway()
        self._prepare_setup_gateway()
        # Must run the gateway connection, else the client can't finish prepare stage
        self.RunGateway()

        self._create_and_prepare_client()
        self._prepare_setup_client()

    def RunGateway(self):
        status = self.gateway.CONN_LIVE_Run(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_Run failed")

    def RunClient(self):
        logger.info("run client")
        status = self.client.CONN_LIVE_Run(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_Run failed")
        
        status, pSystemException = self.client.CONN_LIVE_WaitForState(self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_RUNNING, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_WaitForState failed")

        if self.wait_for_decoding:
            status = self.client.CONN_WaitForDecoding(True,self.client_media_conn,1000,10,10,self.client.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_WaitForDecoding failed")

        if self.display_target == self.target.TARGET_PIP:
            status = self.client.BEM_ResizePlaneForPip(self.display_target)
            MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "client.BEM_ResizePlaneForPip failed")

        if not self.display_target == self.target.TARGET_FASTZAPPING:
            status = self.client.BEM_MakeVisibleByTarget(self.display_target, True)
            MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "client.BEM_MakeVisible failed")

    def Run(self):
        self.RunClient()
        # No need to run gateway, already run it after the prepare stage

    def AutoRestart(self):

        self.autoRestart = True
        self._prepare_setup_gateway()
        # send PSI on the client again
        self._prepare_setup_client()
        
        self.autoRestart = False

    def StopGateway(self):

        # TODO: avds close session
        status = self.gateway.CONN_LIVE_Stop(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_Stop failed")
        
        status, pSystemException = self.gateway.CONN_LIVE_WaitForState(self.media_conn,
            self.gateway.MCM_MEDIACONN_STATE_STOPPED, 10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_WaitForState failed")

    def StopClient(self):
        status = self.client.CONN_LIVE_Stop(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_Stop failed")
        
        status, pSystemException = self.client.CONN_LIVE_WaitForState(self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_STOPPED, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_WaitForState failed")
        
        if self.wait_for_decoding:
            status = self.client.CONN_WaitForDecoding(False,self.client_media_conn,1000,10,10,self.client.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_WaitForDecoding failed")
        
        if not self.display_target == self.client.TARGET_FASTZAPPING:
            status = self.client.BEM_MakeVisibleByTarget(self.display_target, False)
            MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "client.BEM_MakeVisible failed")

        if self.display_target == self.client.TARGET_PIP:
            status = self.client.BEM_ResetPlane(self.display_target)
            MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "client.BEM_ResetPlane failed")

    def Stop(self):
        self.StopGateway()
        self.StopClient()

    def DestroyGateway(self):
        status = self.gateway.CONN_LIVE_Free(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_Free failed")
        
        status, pSystemException = self.gateway.CONN_LIVE_WaitForState(self.media_conn,
            self.gateway.MCM_MEDIACONN_STATE_FREED, 10)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_WaitForState failed")

        status = self.gateway.CONN_LIVE_Destroy(self.media_conn)
        MSL_ASSERT(status==self.gateway.MSL_SRV_STATUS_OK, "gateway.CONN_LIVE_Destroy failed")
        self._release_resources_gateway()

    def DestroyClient(self):
        status = self.client.CONN_LIVE_Free(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_Free failed")
        
        status, pSystemException = self.client.CONN_LIVE_WaitForState(self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_FREED, 10)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_WaitForState failed")

        status = self.client.CONN_LIVE_Destroy(self.client_media_conn)
        MSL_ASSERT(status==self.client.MSL_SRV_STATUS_OK, "client.CONN_LIVE_Destroy failed")
        self._release_resources_client()

    def Destroy(self):
        self.DestroyGateway()
        self.DestroyClient()

    def FastZapping(self, predicated_media_conn_object, destroy_old=True):
        MSL_ASSERT( self.display_target == self.client.TARGET_MAIN, "FastZapping can be called only on TARGET_MAIN")
        MSL_ASSERT( predicated_media_conn_object.display_target == self.client.TARGET_FASTZAPPING,
            "FastZapping can be called only with TARGET_FASTZAPPING")

        status = self.client.BEM_FastZappingSwitchPlanes()
        MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK, "client.BEM_FastZappingSwitchPlanes failed")

        self.display_target = self.client.TARGET_FASTZAPPING
        predicated_media_conn_object.display_target = self.client.TARGET_MAIN

        self.sendDTI()
        predicated_media_conn_object.sendDTI()

    def __repr__(self):
        return "<RemoteLive conn:%s, cmd_id:%s>" % (str(self.media_conn), str(self.cmd_id) )
