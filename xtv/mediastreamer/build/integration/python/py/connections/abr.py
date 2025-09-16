from media_conn import MediaConnection, RandomAccessMixing
from server import MslSystem, MSL_ASSERT

import logging
logger = logging.getLogger("MSL")

class AbrLiveConnection(MediaConnection, RandomAccessMixing):

    def __init__(self, name, service=None, url_source=None, **kwargs):
        MSL_ASSERT(not (service is None and url_source is None), "service or url_source should be pass to AbrLiveConnection") 
        
        super(AbrLiveConnection, self).__init__(name, service, **kwargs)
        self.job_type = self.target.SYSTEMJOB_TYPE_OTT_ABR_LIVE
        self.media_conn = self.target.MCM_MEDIACONN_TYPE_OTT_ABR_LIVE
        self.url_source = url_source

    def _allocate_resources(self):
        status , self.destLocator = self.target.BEM_CreateDestLocator(1) #TODO write what's 1
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "BEM_CreateDestLocator failed")
        
        if self.url_source == None:
            logger.info("with service ID")
            status ,self.srcLocator = self.target.STREAM_CreateLocatorByServiceId(self.service)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateLocatorByServiceId failed")
        else:
            logger.info("without service ID")
            status ,self.srcLocator = self.target.STREAM_CreateABRSrcLocator(self.url_source)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateABRSrcLocator failed")

        #status, dsi_type = self.target.STREAM_GetDsiObjectTypeByServiceId(self.service)
        #MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_GetDsiObjectTypeByServiceId failed")
        #status, dsiHandle = self.target.STREAM_CreateMsoByServiceId(self.service, dsi_type)
        #MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateMsoByServiceId failed")
        
        status, dsiHandle = self.target.SYSTEMOBJECT_Create(self.target.SYSTEMOBJECT_TYPE_ABRDSI)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Create SYSTEMOBJECT_TYPE_ABRDSI failed")

        status = self.target.SimDeliveryMockSetMsoByLocator (self.name, self.srcLocator, dsiHandle)
        MSL_ASSERT(status==self.target.SIM_DELIVERY_STATUS_OK, "SimDeliveryMockSetMsoByLocator  failed")
        
        #status, sciHandle = self.target.STREAM_CreateMsoByServiceId(self.service, self.target.SYSTEMOBJECT_TYPE_SCI)
        #MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateMsoByServiceId failed")

        status, sciHandle = self.target.SYSTEMOBJECT_Create(self.target.SYSTEMOBJECT_TYPE_SCI)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Create SYSTEMOBJECT_TYPE_SCI failed")
        
        status = self.target.SimDevicemanMockSetMsoByLocator (self.srcLocator, sciHandle)
        MSL_ASSERT(status==self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockSetMsoByLocator  failed")

        status = self.target.SYSTEMOBJECT_Delete(sciHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")

        #status = self.target.SimDevicemanMockSetServiceIdByLocator(self.srcLocator, self.service)
        #MSL_ASSERT(status==self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockSetServiceIdByLocator failed")

    def _create_and_prepare(self):
        status, self.media_conn = self.target.CONN_LIVE_Create_Ex(MslSystem.getSessionHandle(),
            self.srcLocator, self.destLocator, self.mdmHandle, self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Create failed")

        status = self.target.CONN_LIVE_Prepare(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Prepare failed")

    def _prepare_setup(self):
    
        status, eabrHandle = self.target.CONN_LIVE_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_EABR, self.target.SYSTEMOBJECT_STATUS_OK, 20)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso failed")
        
        status, drmiHandle = self.target.VGDRM_CreateDRMIObject(self.media_conn, self.job_type)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "VGDRM_CreateDRMIObject failed")
        
        # get the asset ID from the EABR object, set in drmi
        status, eabrAssetId = self.target.SYSTEMOBJECT_GetByteArray(eabrHandle,
            self.target.SYSTEMOBJECT_EABR_PROPID_BA_ASSET_ID, 1024)  #self.target.SYSTEMOBJECT_EABR_BA_MAX_BYTES
        MSL_ASSERT(status != self.target.SYSTEMOBJECT_STATUS_NOT_OK, "SYSTEMOBJECT_GetByteArray failed")
        if status == self.target.SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET:
            #if Asset ID wasn't set, set source encryption type = clear 
            status = self.target.SYSTEMOBJECT_SetInteger(drmiHandle,
                self.target.SYSTEMOBJECT_DRMI_PROPID_DRM_SOURCE_ENCRYPTION, self.target.SYSTEMOBJECT_DRMI_ENCRYPTION_CLEAR)
            MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetInteger failed")
        elif status == self.target.SYSTEMOBJECT_STATUS_OK:
            logger.info("asset ID")
            status = self.target.SYSTEMOBJECT_SetByteArray(drmiHandle, 
                self.target.SYSTEMOBJECT_DRMI_PROPID_BA_EVENT_ID, eabrAssetId, len(eabrAssetId) )
            MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetByteArray failed")
        
        # set secure session identifier type
        status = self.target.SYSTEMOBJECT_SetInteger(drmiHandle,
            self.target.SYSTEMOBJECT_DRMI_PROPID_I_SECURE_SESSION_IDENTIFIER_TYPE, self.target.SYSTEMOBJECT_DRMI_SESSION_IDENTIFIER_TYPE_SESSION_TYPE)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetInteger failed")
        
        #set secure session identifier size
        status = self.target.SYSTEMOBJECT_SetInteger(drmiHandle,
            self.target.SYSTEMOBJECT_DRMI_PROPID_I_SECURE_SESSION_IDENTIFIER_SIZE, 1)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetInteger failed")
        
        #set secure session identifier
        status = self.target.SYSTEMOBJECT_SetBlob(drmiHandle,self.target.SYSTEMOBJECT_DRMI_PROPID_BLOB_SECURE_SESSION_IDENTIFIER, 
           chr(self.target.VGC_DEFAULT_AUTHENTICATION_URL_TYPE), 1)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetBlob failed")
        
        #Set provider ID -done in VGDRM_CreateDRMIObject
        #status = self.target.SYSTEMOBJECT_SetInteger(drmiHandle,
         #   self.target.SYSTEMOBJECT_DRMI_PROPID_I_PROVIDER_ID , 0x4E445300) # 4e=N 44=D 53=S
        
        if "NO_WP1725" not in MslSystem.GetDefines():
            logger.info("not NO_WP1725")
            self.setHFECM(eabrHandle, drmiHandle)
        
        status = self.target.CONN_LIVE_SetMso(self.media_conn, drmiHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_SetMso failed")
        
        status = self.target.SYSTEMOBJECT_Delete(eabrHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")
        
        #status, casiHandle = self.target.CONN_PLAY_WaitForCASIHack(self.media_conn,
        #    self.target.SYSTEMOBJECT_STATUS_OK, 40)
        #MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForCASIHack failed")
        
        status, casiHandle = self.target.CONN_LIVE_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_CASI, self.target.SYSTEMOBJECT_STATUS_OK, 30)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso failed")
        
        status = self.target.VGDRM_PrintDRMStatus(casiHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "VGDRM_PrintDRMStatus failed")

        status, isValid = self.target.UTIL_ValidateSystemObject(casiHandle, self.target.MSL_SRV_VALID_AUTHORIZED)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "UTIL_ValidateSystemObject failed")
        
        status = self.target.SYSTEMOBJECT_Delete(casiHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")
        
        status, psiHandle = self.target.CONN_LIVE_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_PSI, self.target.SYSTEMOBJECT_STATUS_OK, 30)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso failed")

        status = self.target.SYSTEMOBJECT_Delete(psiHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")
        
        status, sciHandle = self.target.CONN_LIVE_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_SCI, self.target.SYSTEMOBJECT_STATUS_OK, 20)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso failed")

        status, scsiHandle = self.target.STREAM_CreateSCSIbyMso(1,sciHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateSCSIbyMso failed")
        
        status = self.target.CONN_LIVE_SetMso(self.media_conn, scsiHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_SetMso failed")

        status, pSystemException = self.target.CONN_LIVE_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_PREPARED, 30)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState failed")
        
        status = self.target.SYSTEMOBJECT_Delete(sciHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")
        
        #status = self.target.SYSTEMOBJECT_Delete(scsiHandle)
        #MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")
        

    def _release_resources(self):
        if self.srcLocator:
            #TODO: cq1078385 - need to resolve below failure when LIVE on both GW and IPC.
            status = self.target.SimDeliveryMockReleaseLocator(self.name, self.srcLocator)
#            MSL_ASSERT(status==self.target.SIM_DELIVERY_STATUS_OK, "SimDeliveryMockReleaseLocator failed")
            
            status = self.target.SimDevicemanMockReleaseLocator(self.srcLocator)
            MSL_ASSERT(status==self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockReleaseLocator failed")

            self.srcLocator = None

        if self.destLocator: 
            status = self.target.SYSTEMLOCATOR_Delete(self.destLocator)
            MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_Delete failed")
            self.destLocator = None

        if self.mdmHandle:
            status = self.target.MDM_DeleteMdmHandle(self.mdmHandle)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MDM_DeleteMdmHandle failed")
            self.mdmHandle = None

    def Prepare(self):
        self._allocate_resources()
        self._request_mdm_handle()
        self._create_and_prepare()
        self._prepare_setup()

    def Run(self):
        status = self.target.CONN_LIVE_Run(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Run failed")
        
        status, pSystemException = self.target.CONN_LIVE_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_RUNNING, 30)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState failed")
        
        if self.wait_for_decoding:
            status = self.target.CONN_WaitForDecoding(
                True, self.media_conn, 1000, 10, 10, self.target.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_WaitForDecoding failed")

        status = self.target.BEM_MakeVisible(True)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "BEM_MakeVisible failed")

    def Stop(self):
        status = self.target.CONN_LIVE_Stop(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Stop failed")
        
        status, pSystemException = self.target.CONN_LIVE_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_STOPPED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState failed")

        if self.wait_for_decoding:
            status = self.target.CONN_WaitForDecoding(
                False, self.media_conn, 1000, 10, 10, self.target.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_WaitForDecoding failed")

        status = self.target.BEM_MakeVisible(False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "BEM_MakeVisible failed")


    def Destroy(self):
        status = self.target.CONN_LIVE_Free(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Free failed")
        
        status, pSystemException = self.target.CONN_LIVE_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_FREED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState failed")

        status = self.target.CONN_LIVE_Destroy(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Destroy failed")
        self._release_resources()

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

    def setHFECM(self, eabrHandle, drmiHandle):       
        #pass
        HFECM_set = True
        logger.info("setHFECM")
        # get the HFECM from the EABR object, set in drmi
        status, eabrHFECM = self.target.SYSTEMOBJECT_GetByteArray(eabrHandle,
            self.target.SYSTEMOBJECT_EABR_PROPID_BA_HFECM, self.target.SYSTEMOBJECT_EABR_BA_HFECM_MAX_BYTES)
        MSL_ASSERT(status != self.target.SYSTEMOBJECT_STATUS_NOT_OK, "SYSTEMOBJECT_GetByteArray failed")
        if status == self.target.SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET:
            logger.info("no HFECM")
            HFECM_set = False
            #if HFECM wasn't set, set source encryption type = clear  
            #status = self.target.SYSTEMOBJECT_SetInteger(drmiHandle,
            #    self.target.SYSTEMOBJECT_DRMI_PROPID_DRM_SOURCE_ENCRYPTION, self.target.SYSTEMOBJECT_DRMI_ENCRYPTION_CLEAR)
            #MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetInteger failed")
        elif status == self.target.SYSTEMOBJECT_STATUS_OK:
            logger.info("there is HFECM")
            status = self.target.SYSTEMOBJECT_SetByteArray(drmiHandle, 
                self.target.SYSTEMOBJECT_DRMI_PROPID_BA_HFECM, eabrHFECM, len(eabrHFECM) )
            MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetByteArray failed")
        else:
            logger.info("error with HFECM")
        
    def __repr__(self):
        return "<AbrLive conn:%s, service:%s>" % (str(self.media_conn), str(self.service))

class AbrVodConnection(AbrLiveConnection):
    def __init__(self, name, service=None, url_source=None):
        super(AbrVodConnection, self).__init__(name, service, url_source)
        self.job_type = self.target.SYSTEMJOB_TYPE_OTT_ABR_VOD
        self.media_conn = self.target.MCM_MEDIACONN_TYPE_OTT_ABR_VOD
        self.url_source = url_source
        
    def setHFECM(self, eabrHandle, drmiHandle):
        HFECM_set = True
        logger.info("setHFECM")
        # get the HFECM from the EABR object, set in drmi
        status, eabrHFECM = self.target.SYSTEMOBJECT_GetByteArray(eabrHandle,
            self.target.SYSTEMOBJECT_EABR_PROPID_BA_HFECM, self.target.SYSTEMOBJECT_EABR_BA_HFECM_MAX_BYTES)
        MSL_ASSERT(status != self.target.SYSTEMOBJECT_STATUS_NOT_OK, "SYSTEMOBJECT_GetByteArray failed")
        if status == self.target.SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET:
            logger.info("no HFECM")
            HFECM_set = False
            #if HFECM wasn't set, set source encryption type = clear  
            status = self.target.SYSTEMOBJECT_SetInteger(drmiHandle,
                self.target.SYSTEMOBJECT_DRMI_PROPID_DRM_SOURCE_ENCRYPTION, self.target.SYSTEMOBJECT_DRMI_ENCRYPTION_CLEAR)
            MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetInteger failed")
        elif status == self.target.SYSTEMOBJECT_STATUS_OK:
            logger.info("there is HFECM")
            status = self.target.SYSTEMOBJECT_SetByteArray(drmiHandle, 
                self.target.SYSTEMOBJECT_DRMI_PROPID_BA_HFECM, eabrHFECM, len(eabrHFECM) )
            MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetByteArray failed")
        else:
            logger.info("error with HFECM")
