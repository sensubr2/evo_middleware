import calendar
import datetime
from media_conn import MediaConnection
from server import MslSystem, MSL_ASSERT, extend_docstring

import logging
logger = logging.getLogger("MSL")


class LiveConnection(MediaConnection):
    """
    `LiveConnection` is used for all Local Live connections. Network live and ABR live are not included
    """

    @extend_docstring(MediaConnection.__init__)
    def __init__(self, name, service=None, **kwargs):
        ''' {0} '''
        super(LiveConnection, self).__init__(name, service, **kwargs)
        # figure out if it's IPTV
        status, dsi_type = self.target.STREAM_GetDsiObjectTypeByServiceId(self.service)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "STREAM_GetDsiObjectTypeByServiceId failed")
        if dsi_type == self.target.SYSTEMOBJECT_TYPE_IPTVDSI:
            self.media_conn_type = self.target.MCM_MEDIACONN_TYPE_IPTV_LIVE
            self.job_type = self.target.SYSTEMJOB_TYPE_IPTV_LIVE
        else:
            self.media_conn_type = self.target.MCM_MEDIACONN_TYPE_LIVEVIEWING
            self.job_type = self.target.SYSTEMJOB_TYPE_LIVE_VIEWING

    @extend_docstring(MediaConnection._allocate_resources)
    def _allocate_resources(self):
        '''{0}'''
        status, self.destLocator = self.target.BEM_CreateDestLocator(self.display_target)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "BEM_CreateDestLocator failed")

        status, self.srcLocator = self.target.STREAM_CreateLocatorByServiceId(self.service)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "STREAM_CreateLocatorByServiceId failed")

        status, tsStreamType, specInversion, carrierNetworkId = \
            self.target.STREAM_GetBroadcasterConfigurationByServiceId(self.service)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "STREAM_GetBroadcasterConfigurationByServiceId failed")

        status, dsi_type = self.target.STREAM_GetDsiObjectTypeByServiceId(self.service)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "STREAM_GetDsiObjectTypeByServiceId failed")

        status, dsiHandle = self.target.STREAM_CreateMsoByServiceId(self.service, dsi_type)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "STREAM_CreateMsoByServiceId failed")

        status = self.target.SimDeliveryMockSetMsoByLocator(self.name, self.srcLocator, dsiHandle)
        MSL_ASSERT(status == self.target.SIM_DELIVERY_STATUS_OK, "SimDeliveryMockSetMsoByLocator  failed")

        broadcast_config = self.target.BROADCASTER_CONFIGURATION()
        broadcast_config.transportStreamType = tsStreamType
        broadcast_config.spectrumInversion = specInversion
        broadcast_config.carrierNetworkId = carrierNetworkId

        status = self.target.SimDeliveryMockSetBroadcasterConfiguration(self.srcLocator, broadcast_config)
        MSL_ASSERT(status == self.target.SIM_DELIVERY_STATUS_OK, "SimDeliveryMockSetBroadcasterConfiguration failed")

        status, sciHandle = self.target.STREAM_CreateMsoByServiceId(self.service, self.target.SYSTEMOBJECT_TYPE_SCI)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "STREAM_CreateMsoByServiceId failed")

        status = self.target.SimDevicemanMockSetMsoByLocator(self.srcLocator, sciHandle)
        MSL_ASSERT(status == self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockSetMsoByLocator  failed")

        del broadcast_config

        status = self.target.SYSTEMOBJECT_Delete(sciHandle)
        MSL_ASSERT(status == self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (SCI) failed")

        status = self.target.SimDevicemanMockSetServiceIdByLocator(self.srcLocator, self.service)
        MSL_ASSERT(status == self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockSetServiceIdByLocator failed")

    @extend_docstring(MediaConnection._allocate_resources)
    def _create_and_prepare(self):
        '''{0}'''
        status, self.media_conn = self.target.CONN_LIVE_Create_Ex(
            MslSystem.getSessionHandle(), self.srcLocator, self.destLocator, self.mdmHandle, self.media_conn_type)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Create_Ex failed")

        status = self.target.RASP_Register(self.media_conn, self.media_conn_type)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "RASP_Register failed")

        status = self.target.CONN_LIVE_Prepare(self.media_conn)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Prepare failed")

        # TODO: Confirm that this belongs before Prepare and not afterwards
        # status = self.target.RASP_Register( self.media_conn, self.target.MCM_MEDIACONN_TYPE_LIVEVIEWING)
        # TODO: wrong text..
        # MSL_ASSERT( status == self.target.MSL_SRV_STATUS_OK, "RASP_Register failed")
        
        if self.media_conn_type == self.target.MCM_MEDIACONN_TYPE_LIVEVIEWING:
            status, ssiHandle = self.target.UTIL_TuneToService(self.media_conn, 10)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "UTIL_TuneToService failed")
    
            status = self.target.SYSTEMOBJECT_Delete(ssiHandle)
            MSL_ASSERT(status == self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete failed")
    
        status, sciHandle = self.target.CONN_LIVE_WaitForMso(
            self.media_conn, self.target.SYSTEMOBJECT_TYPE_SCI, self.target.SYSTEMOBJECT_STATUS_OK, 10)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso failed")
        
        # decided which type of stream selection to do
        if self.media_conn_type == self.target.MCM_MEDIACONN_TYPE_LIVEVIEWING:
            status, scsiHandle = self.target.STREAM_SciSelectAudioForPlayback(1, sciHandle)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "STREAM_SciSelectAudioForPlayback failed")
        else:
            status, scsiHandle = self.target.STREAM_CreateSCSIbySCI(sciHandle);
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "STREAM_CreateSCSIbySCI failed")

        status = self.target.CONN_LIVE_SetMso(self.media_conn, scsiHandle)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_SetMso failed")

        status = self.target.SYSTEMOBJECT_Delete(sciHandle)
        MSL_ASSERT(status == self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (SCI) failed")

        status, drmi_handle = self.target.VGDRM_CreateDRMIObject(self.media_conn, self.job_type)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "VGDRM_CreateDRMIObject failed")

        if drmi_handle != 0:
            status = self.target.CONN_LIVE_SetMso(self.media_conn, drmi_handle)

        status, casiHandle = self.target.CONN_LIVE_WaitForMso(
            self.media_conn, self.target.SYSTEMOBJECT_TYPE_CASI, self.target.SYSTEMOBJECT_STATUS_OK, 10)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso [SYSTEMOBJECT_TYPE_CASI] failed")

        status, isValid = self.target.UTIL_ValidateSystemObject(casiHandle, self.target.MSL_SRV_VALID_AUTHORIZED)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "UTIL_ValidateSystemObject failed")

        status = self.target.SYSTEMOBJECT_Delete(casiHandle)
        MSL_ASSERT(status == self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (CASI) failed")

        status = self.target.SYSTEMOBJECT_Delete(scsiHandle)
        MSL_ASSERT(status == self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (SCSI) failed")

        status, pSystemException = self.target.CONN_LIVE_WaitForState(
            self.media_conn, self.target.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState [MCM_MEDIACONN_STATE_PREPARED] failed")

    @extend_docstring(MediaConnection._release_resources)
    def _release_resources(self):
        '''{0}'''
        # TODO: do we want to be generic here to support classes which inherit
        # from live, or should each class implement it's own _release_resources?
        if self.srcLocator:
            status = self.target.SimDeliveryMockReleaseLocator(self.name, self.srcLocator)
            MSL_ASSERT(status == self.target.SIM_DELIVERY_STATUS_OK, "SimDeliveryMockReleaseLocator failed")

            status = self.target.SimDevicemanMockReleaseLocator(self.srcLocator)
            MSL_ASSERT(status == self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockReleaseLocator failed")

            self.srcLocator = None

        if self.destLocator:
            status = self.target.SYSTEMLOCATOR_Delete(self.destLocator)
            MSL_ASSERT(status == self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_Delete failed")
            self.destLocator = None

        if self.mdmHandle:
            status = self.target.MDM_DeleteMdmHandle(self.mdmHandle)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "MDM_DeleteMdmHandle failed")
            self.mdmHandle = None

    @extend_docstring(MediaConnection.Prepare)
    def Prepare(self):
        '''{0}'''
        self._allocate_resources()
        self._request_mdm_handle()
        self._create_and_prepare()

    @extend_docstring(MediaConnection.Run)
    def Run(self):
        '''{0}'''
        status = self.target.CONN_LIVE_Run(self.media_conn)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Run failed")

        status = self.target.RASP_AddEvent(
            self.media_conn, self.target.NON_PID_EVENT_MASK, self.target.PARSE_PMT_GetEsTpid())
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "RASP_AddEvent failed")

        status, pSystemException = self.target.CONN_LIVE_WaitForState(
            self.media_conn, self.target.MCM_MEDIACONN_STATE_RUNNING, 10)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState failed")

        if self.wait_for_decoding:
            status = self.target.CONN_WaitForDecoding(
                True, self.media_conn, 1000, 10, 10, self.target.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_WaitForDecoding failed")

        if self.display_target == self.target.TARGET_PIP:
            status = self.target.BEM_ResizePlaneForPip(self.display_target)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "BEM_ResizePlaneForPip failed")
        
        if not self.display_target == self.target.TARGET_FASTZAPPING:
            status = self.target.BEM_MakeVisibleByTarget(self.display_target, True)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "BEM_MakeVisible failed")

    @extend_docstring(MediaConnection.Stop)
    def Stop(self):
        '''{0}'''
        status = self.target.RASP_RemEvent(self.media_conn, self.target.NON_PID_EVENT_MASK)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "RASP_RemEvent failed")


        status = self.target.CONN_LIVE_Stop(self.media_conn)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Stop failed")

        status, pSystemException = self.target.CONN_LIVE_WaitForState(
            self.media_conn, self.target.MCM_MEDIACONN_STATE_STOPPED, 10)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState failed")
        if self.wait_for_decoding:
            status = self.target.CONN_WaitForDecoding(
                False, self.media_conn, 1000, 10, 10, self.target.SYSTEMOBJECT_STATUS_OK)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_WaitForDecoding failed")

        if not self.display_target == self.target.TARGET_FASTZAPPING:
            status = self.target.BEM_MakeVisibleByTarget(self.display_target, False)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "BEM_MakeVisible failed")

        if self.display_target == self.target.TARGET_PIP:
            status = self.target.BEM_ResetPlane(self.display_target)
            MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "BEM_ResetPlane failed")

    @extend_docstring(MediaConnection.Destroy)
    def Destroy(self):
        '''{0}'''
        # TODO: Move this API to media_conn.
        # TODO: Once this is moved, unregister RASP if and only if we registered a RASP listener
        status = self.target.RASP_UnRegister(self.media_conn)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "RASP_UnRegister failed")

        status = self.target.CONN_LIVE_Free(self.media_conn)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Free failed")

        status, pSystemException = self.target.CONN_LIVE_WaitForState(self.media_conn,
                                                                      self.target.MCM_MEDIACONN_STATE_FREED, 10)
        MSL_ASSERT( status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForState [MCM_MEDIACONN_STATE_FREED] failed")

        status = self.target.CONN_LIVE_Destroy(self.media_conn)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_Destroy failed")
        self._release_resources()

    def WaitForTime(self, expected_time, timeout, stream_end_time_sec):
        '''
        This function waits for the system clock (set by TOT) to be after the given time

        :param expected_time: The time to wait for in the form "day/month/year hour:minute:second"
        '''
        status = self.target.SFM_RequestTOTFromStream(self.media_conn)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "SFM_RequestTOT failed")
        expected_time = int(calendar.timegm(datetime.datetime.strptime(
            expected_time, "%d/%m/%Y %H:%M:%S").timetuple()))

        # let the TOT catch at least one section, so the clock will be set
        MslSystem.Wait(10)
        status = self.target.CONN_WaitForTime(expected_time, timeout,stream_end_time_sec)
        
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_WaitForTime failed")
        # TODO:
        # status = self.target.SFM_CancelTOT(self.media_conn)

    def FastZapping(self, predicated_media_conn_object, destroy_old=True):
        MSL_ASSERT( self.display_target == self.target.TARGET_MAIN, "FastZapping can be called only on TARGET_MAIN")
        MSL_ASSERT( predicated_media_conn_object.display_target == self.target.TARGET_FASTZAPPING, 
            "FastZapping can be called only with TARGET_FASTZAPPING")
        
        status = self.target.BEM_FastZappingSwitchPlanes()
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "BEM_FastZappingSwitchPlanes failed")
        
        self.display_target = self.target.TARGET_FASTZAPPING
        predicated_media_conn_object.display_target = self.target.TARGET_MAIN

    def __repr__(self):
        return "<Live conn:%s, service:%s>" % (str(self.media_conn), str(self.service))
