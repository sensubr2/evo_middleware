from server import MslSystem, MSL_ASSERT

import logging
logger = logging.getLogger("MSL")


class MediaConnection(object):
    """
    `MediaConnection` is the abstract base class from which all media connections should inherit.

    This class defines the high level API of all media connections (e.g., Prepare, Run, Stop, etc)

    .. note:
        All methodes starting with _ are consider private implementations and tests may not calling them directly.

    Attributes:
        name:               String. The key used in any call to msl_srv that need keys to store information related to this Media Connection and for debugging, avoid repetition.
        service:            MSL_MASTER_SRV: The service used, given as an index defined in the the msl_streams.cfg file
        media_conn:         MCM_MEDIACONN_HANDLE. TODO: propose a place to create this
        job_type:           SYSTEMJOB_TYPE. Normally this is created in a child class's :func:__init__
        srcLocator:         SYSTEMLOCLTOR. Normally this is created in a child class's :func:_allocate_resources
        destLocator:        SYSTEMLOCATOR. Normally this is created in a child class's :func:_allocate_resources
        wait_for_decoding:  Boolean. dictates if we wait for decoding in :func:MediaConnection.Run (currently for disabling it for audio only channels) 
        target:             String. Name of the target (i.e. "GW", "CL1") defaults to "GW"
        display_target:     String. on which plane to configure the video to, ("MAIN", "FASTZAPPING", "PIP")
    """

    def __init__(self, name, service=None, wait_for_decoding=True, target="GW", display_target="MAIN", **kwargs):
        self.name = name
        self.media_conn = None
        self.srcLocator = None
        self.destLocator = None
        self.mdmHandle = None
        msm_indexer_handle = None
        self.wait_for_decoding = wait_for_decoding

        self.target = MslSystem.Connect(target)
        map_display_targets = dict(
            MAIN=self.target.TARGET_MAIN,
            FASTZAPPING=self.target.TARGET_FASTZAPPING,
            PIP=self.target.TARGET_PIP
        )
        self.display_target = map_display_targets[display_target]

        self.service = service

    def _allocate_resources(self):
        '''
        This function should allocate all necessary resources to start playback. No stateful changes are made (except for populating the SimDeviceman and SimDelivery mocks, which are not generally part of the flow under test), and no MSL_SRV_CONN_* calls take place.

        Prerequisites:
            service: defined (TODO: classes where the source is not defined by a service)
        Postcondition:
            srcLocator: created
            destLocator: created
        '''
        raise NotImplementedError

    def _create_and_prepare(self):
        '''
        This function performs all necessary MSL_SRV_CONN_* calls to bring the connection to the MCM state 'PREPARED'

        Prerequisites:
            :func:_allocate_resources completed successfully
        Postcondition:
            MCM connection is in the PREPARED stated
        '''
        raise NotImplementedError

    def _request_mdm_handle(self, reuse_mdm_handle=None):
        '''
        This function, which is generally not overridden by the child classes, configures MDM

        Prerequisites:
            job_type: set
            srcLocator: set
            destLocator: set
        Postcondition:
            mdmHandle: set
        '''
        if reuse_mdm_handle is None: reuse_mdm_handle = self.target.MDM_HANDLE_INVALID

        jobInfo = self.target.JOB_CONCURRENT_INFO()
        jobInfo.job_type = self.job_type
        jobInfo.source_locator = self.srcLocator
        jobInfo.destination_locator = self.destLocator
        jobInfo.reuse_mdm_handle = self.target.MDM_HANDLE_INVALID
        jobInfo.preserve_mdm_handle = self.target.MDM_HANDLE_INVALID

        status, self.mdmHandle = self.target.MDM_QueryConcurrency(jobInfo)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "MDM_QueryConcurrency failed")
        del jobInfo

    def _release_resources(self):
        '''
        This function should free all resources allocated in :func:_allocate_resources.

        Prerequisites:
            :func:_allocate_resources completed successfully
        Postcondition:
            srcLocator: deleted
            destLocator: deleted
        '''
        raise NotImplementedError

    def Prepare(self, service):
        raise NotImplementedError

    def Run(self):
        raise NotImplementedError

    def Stop(self):
        raise NotImplementedError

    def Destroy(self):
        raise NotImplementedError

    def map_errors(self):
        '''
        This function converts a number value of SYSTEM_EXCEPTION_TYPE into its corresponding string.

        TODO: These values should be cached.
        TODO: What if the system exception values differ between various clients
        TODO: Move this function to a better place (presumably MslServer)
        '''
        map_errors = dict()
        for key, val in self.target.StringifySYSTEM_EXCEPTION_TYPE_.items():
            map_errors[val] = key

        return map_errors

    def _waitForMSSI(self, target, target_string, target_mcon, type="FREEZE", reason=None, timeout=30):
        '''
        Internal function to actually wait for the MSSI. Tests should use either :func:GatewayWaitForMSSI or :func:ClientWaitForMSSI instead.

        :param target: The MslServer which will wait for the MSSI
        :param target_string: A string used for debug prints only (MslServer.__repr__ is overloaded)
        :param target_mcon: The media connection
        :param type: A string from [FREEZE, RESUME, STOP]. Defaults to "FREEZE"
        :param reason: The value of SYSTEMOBJECT_MSSI_PROPID_I_REASON to be validated. Default is no validation
        :param timeout: Timeout to wait for the MSSI

        '''

        status, mssiHandle = target.CONN_LIVE_WaitForMso(target_mcon,
                                                         target.SYSTEMOBJECT_TYPE_MSSI, target.SYSTEMOBJECT_STATUS_OK, timeout)
        err_str = "%s.CONN_LIVE_WaitForMso failed" % target_string
        MSL_ASSERT(status == target.MSL_SRV_STATUS_OK, err_str)

        map_mssi = dict(
            FREEZE=target.SYSTEMOBJECT_MSSI_TYPE_STREAMING_FREEZED,
            RESUME=target.SYSTEMOBJECT_MSSI_TYPE_STREAMING_RESUMED,
            STOP=target.SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED,
        )
        if type in map_mssi:
            type = map_mssi[type]
            status, value = target.SYSTEMOBJECT_GetInteger(mssiHandle,
                                                           target.SYSTEMOBJECT_MSSI_PROPID_I_TYPE)
            err_str = "%s.SYSTEMOBJECT_GetInteger failed" % target_string
            MSL_ASSERT(status == target.SYSTEMOBJECT_STATUS_OK, err_str)
            MSL_ASSERT(type == value, "Got wrong type of MSSI")

        if reason:
            status, value = target.SYSTEMOBJECT_GetInteger(mssiHandle,
                                                           target.SYSTEMOBJECT_MSSI_PROPID_I_REASON)
            reason_type = self.map_errors()[reason]

            MSL_ASSERT(reason_type == value,
                       "Got wrong reason MSSI [exp.=%s , got=%s[%d]]" %
                       (reason, target.StringifySYSTEM_EXCEPTION_TYPE_.get(
                        value, "UNKNOWN"), value)
                       )

        status = target.SYSTEMOBJECT_Delete(mssiHandle)
        err_str = "%s.SYSTEMOBJECT_Delete failed" % target_string
        MSL_ASSERT(status == target.SYSTEMOBJECT_STATUS_OK, err_str)

    def WaitForMSSI(self, type="FREEZE", reason=None, timeout=30):
        '''
        Wait for an MSSI on a "standalone" connection

        :param type: A string from [FREEZE, RESUME, STOP]. Defaults to "FREEZE"
        :param reason: The value of SYSTEMOBJECT_MSSI_PROPID_I_REASON to be validated. Default is no validation
        :param timeout: Timeout to wait for the MSSI
        '''
        self._waitForMSSI(self.target, "standalone", self.media_conn,
                          type=type, reason=reason, timeout=timeout)
    
    def extractPidsFromSCSI(self, sciHandle, scsiHandle):
        '''
            get the video and audio pids from SCSI, 
            was created for calling Cerbeus with pid, now we call Cerberus with PMT.
            hence this function is absuolte, it's here as an example of code to use with SYSTEMOBJECT API
        '''
        # extract the video and audio pid selected
        # assumption is that the scsi is on the gateway
        # extract the video and audio pid from SCSI, for send it to cerberus client
        logger.info("extractPidsFromSCSI start ")
        video_pids = {}
        audio_pids = {}
        audio_types = [self.target.SYSTEMOBJECT_ESI_STREAM_TYPE_AC3_AUDIO,
                       self.target.SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_AUDIO,
                       self.target.SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AAC,
                       self.target.SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_AUDIO,
                       self.target.SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AUDIO]

        video_types = [self.target.SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_VIDEO,
                       self.target.SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO,
                       self.target.SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO]

        selected_audio_pid = None
        selected_video_pid = None

        # get the component array from SCSI
        components_list = self.target.uintArray(self.target.SYSTEMOBJECT_SCSI_IA_COMPONENT_IDS_MAX)

        status, temp, num_of_components = self.target.SYSTEMOBJECT_GetIntegerArray(scsiHandle,
            self.target.SYSTEMOBJECT_SCSI_PROPID_IA_COMPONENT_IDS, components_list)

        # get the pid numbers from SCI
        status, num_child = self.target.SYSTEMOBJECT_GetNumChildObjects(sciHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "self.target.SYSTEMOBJECT_GetNumChildObjects failed")

        for i in range(num_child):
            status, childHandle= self.target.SYSTEMOBJECT_GetChildObjectHandle(sciHandle,i)
            MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "self.target.SYSTEMOBJECT_GetChildObjectHandle failed")

            status, mso_type = self.target.SYSTEMOBJECT_GetType(childHandle)
            MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "self.target.SYSTEMOBJECT_GetType failed")

            if mso_type == self.target.SYSTEMOBJECT_TYPE_ESI:
                status, component_id= self.target.SYSTEMOBJECT_GetInteger(childHandle,
                    self.target.SYSTEMOBJECT_ESI_PROPID_I_COMPONENT_ID)
                MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "self.target.SYSTEMOBJECT_GetInteger failed")

                status, tpid = self.target.SYSTEMOBJECT_GetInteger(childHandle,
                    self.target.SYSTEMOBJECT_ESI_PROPID_I_ESTPID)
                MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "self.target.SYSTEMOBJECT_GetInteger failed")

                status, stream_type = self.target.SYSTEMOBJECT_GetInteger(childHandle,
                    self.target.SYSTEMOBJECT_ESI_PROPID_I_TYPE)
                MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "self.target.SYSTEMOBJECT_GetInteger failed")

                if stream_type in audio_types:
                    audio_pids[component_id] = tpid
                elif stream_type in video_types:
                    video_pids[component_id] = tpid

        # match component_id to pid
        for i in range(num_of_components):
            if components_list[i] in video_pids:
                selected_video_pid = video_pids[components_list[i]]
            elif components_list[i] in audio_pids:
                selected_audio_pid = audio_pids[components_list[i]]
        self.selected_video_pid = selected_video_pid
        self.selected_audio_pid = selected_audio_pid
        logger.info("extractPidsFromSCSI end ")
        return selected_video_pid, selected_audio_pid

    def RegisterAssignCloseListener(self):
        status = self.target.CONN_RegisterAssignCloseListener(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "RegisterAssignCloseListener failed")
        logger.info("RegisterAssignCloseListener OK")

    def UnRegisterAssignCloseListener(self):
        status = self.target.CONN_UnRegisterAssignCloseListener(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "RegisterAssignCloseListener failed")
        logger.info("RegisterAssignCloseListener OK")

    def Terminate(self):
        status = self.target.CONN_Terminate()
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MSM Terminate")
        logger.info("MSM Terminate OK")

    def unimplemented(self):
        status = self.target.MSM_Unimplemented()
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MSL_SRV_MSM_Unimplemented failed")
        logger.info("invokeing unimplemented mathod OK")

    def isSameHandle(self):
        status = self.target.MSM_IsSameHandle()
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "isSameHandle")
        logger.info("isSameHandle OK")

    def CloseIndex(self):
        status = self.target.CONN_CloseIndex(self.msm_indexer_handle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CloseIndex")
        logger.info("CloseIndex OK")

class MSL_ClientConnectionMixing(object):

    def __init__(self, **kwargs):
        self.clientSessionHandle = MslSystem.getSessionHandle(kwargs['client'])
        
    def _allocate_resources_client(self):
        '''
        TODO: should this function be moved to the respective classes? I assume it's here since both network_live and network_playback treat the client the same way (and probably SP as well)
        This function should allocate all necessary resources to start playback. No stateful changes are made, and no MSL_SRV_CONN_* calls take place.

        Prerequisites:
        Postcondition:
            srcLocator: created
            destLocator: created
        '''

        status, self.clientDestLocator = self.client.BEM_CreateDestLocator(self.display_target)
        MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK,
                   "client.BEM_CreateDestLocator failed")

        status, self.clientSrcLocator = self.client.CONN_PLAY_CreateNetworkSrcLocator(self.gateway_ip, self.cmd_id)
        MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK,
                   "client.CONN_PLAY_CreateNetworkSrcLocator failed")

    def _request_client_mdm_handle(self, reuse_mdm_handle=None):
        '''
        This function, which is generally not overridden by the child classes, configures MDM

        Prerequisites:
            job_type: set
            clientSrcLocator: set
            clientDestLocator: set
        Postcondition:
            mdmHandle: set
        '''
        if reuse_mdm_handle is None: reuse_mdm_handle = self.client.MDM_HANDLE_INVALID
            
        jobInfo = self.client.JOB_CONCURRENT_INFO()
        # fill the parameters of jobInfo
        # using SYSTEMJOB_TYPE_STREAM_FROM_HTTP event that there are jobs called PLAY_FROM_HTTP and LIVE_FROM_HTTP,
        # MDM doesn't handle them correctly
        jobInfo.job_type = self.client.SYSTEMJOB_TYPE_STREAM_FROM_HTTP
        jobInfo.source_locator = self.clientSrcLocator
        jobInfo.destination_locator = self.clientDestLocator
        jobInfo.reuse_mdm_handle = reuse_mdm_handle
        jobInfo.preserve_mdm_handle = self.client.MDM_HANDLE_INVALID

        status, self.clientMdmHandle = self.client.MDM_QueryConcurrency(jobInfo)
        MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK,
                   "client.MDM_QueryConcurrency failed")
        del jobInfo

class CerberusConnectionMixing(object):
    """
    This class is a mixing which add the ability to do home network tests with Cerberus Client to `RemoteConnectionMixing`.
    
    It doing that by removing some of the function(i.e. `_request_client_mdm_handle`, and replacing others (`RunClient`, `StopClient`)
    """
    def __init__(self, **kwargs):
        self.cm_id = kwargs['cmd_id']
        self.uri_tag = kwargs['uri_tag']
        self._request_client_mdm_handle = lambda: None
        self._allocate_resources_client = lambda: None
        self._prepare_setup_client = lambda: None
        self._create_and_prepare_client = lambda: None
        self._release_resources_client = lambda: None
        self.DestroyClient = lambda: None
        
        self.RunClient = self.CerberusRunClient
        self.StopClient = self.CerberusStopClient
    
    def CerberusRunClient(self):
        #TODO: handle this right getting the prefix from gateway
        uri = "http://%s:80/stream/msl" % self.gateway_ip

        self.cerberus = self.client.CerberusClient(uri, self.cm_id, self.uri_tag, self.pmt_details)
        self.cerberus.StartStreaming()

    def CerberusStopClient(self):
        self.cerberus.StopStreaming()

class RemoteConnectionMixing(MSL_ClientConnectionMixing, CerberusConnectionMixing):
    """
    `RemoteConnectionMixing` is the mixing class which adds home network functionality to the `MediaConnection` classes

    This class defines utility and HN functionality

    .. note:
        All methodes starting with _ are consider private implementations and tests may not calling them directly.

    Attributes:
        gateway:      MslServer. Instance representing the gateway in this media connection
        client:       MslServer. Instance representing the client in this media connection
        cmd_id:       Integer. A four byte integer containing two bytes of legacy cmd_id and two bytes for the uri tag.
    """

    def __init__(self, client=None, gateway=None, cmd_id=1234, uri_tag=1111, **kwargs):
        # setup client and gateway connection           

        #syntactic sugar for default client and gateway
        if not client: client = "CL1"
        if not gateway: gateway = "GW"
        
        self.gateway = MslSystem.Connect(gateway)
        self.target = self.gateway

        # include connection id and uri tag into cmd_id
        self.cmd_id = ((cmd_id << 16) & 0xFFFF0000) + (uri_tag & 0x0000FFFF)
        logger.info("cmd_id=[0x%X]" % self.cmd_id)
    
        self.client_type = MslSystem.servers[client].get('type', 'MSL')

        if self.client_type == "MSL":
            self.client = MslSystem.Connect(client, "MSL")
            MSL_ClientConnectionMixing.__init__(self, client=client, gateway=gateway, cmd_id=cmd_id, uri_tag=uri_tag, **kwargs)

        elif self.client_type == "Cerberus":
            self.client = MslSystem.Connect(client, "CLIENT")
            CerberusConnectionMixing.__init__(self, client=client, gateway=gateway, cmd_id=cmd_id, uri_tag=uri_tag, **kwargs)
        else:
            raise MSL_TEST_FAIL("Client type[%s] is not supported", self.client_type)

        # We cannot just use the hostname given in config.json, since it's possible that we're connecting via a port-forwarding router, and config.json contains the IP and port of the router, rather than the IP that the Client can use to reach the Gateway
        self.gateway_ip = str(
            MslSystem.servers["GW"]['server'].internal_hostname)

    def _release_resources_gateway(self):
        raise NotImplementedError

    def _release_resources_client(self):
        raise NotImplementedError

    def _release_resources(self):
        '''
        This function calls the :func:_release_resources for both the gateway and client. See :func:_release_resources for a description
        '''
        self._release_resources_gateway()
        self._release_resources_client()

    def sendDTI(self):
        if not "NO_WP1337" in self.gateway.defines: 
            status, self.dtiHandle = self.gateway.SYSTEMOBJECT_Create(self.gateway.SYSTEMOBJECT_TYPE_DTI)
            MSL_ASSERT(status == self.gateway.SYSTEMOBJECT_STATUS_OK,
                       "gateway.SYSTEMOBJECT_Create failed")
            
            status = self.gateway.SYSTEMOBJECT_SetInteger(self.dtiHandle, self.gateway.SYSTEMOBJECT_DTI_PROPID_I_MC_DISPLAY_TARGET ,self.display_target)
            MSL_ASSERT(status == self.gateway.SYSTEMOBJECT_STATUS_OK,
                       "gateway.SYSTEMOBJECT_SetInteger failed")
    
            status = self.gateway.CONN_PLAY_SetMso(self.media_conn, self.dtiHandle)
            MSL_ASSERT(status == self.gateway.MSL_SRV_STATUS_OK,
                       "gateway.CONN_PLAY_SetMso failed")
    
    def PrepareSwitch(self, old_connection):
        '''
        This function prepares a new connection using the WP1365 Optimized switching. The new connection can then be Run().

        :param old_connection an object of type `MediaConnection` representing the old connection (it will be closed)

        Prerequisites:
            old_connection: A running connection
        Postcondition:
        '''

        self._allocate_resources_gateway()
        self._request_mdm_handle(reuse_mdm_handle=old_connection.mdmHandle)

        self._allocate_resources_client()
        self._request_client_mdm_handle(reuse_mdm_handle=old_connection.clientMdmHandle)

        self._create_and_prepare_gateway()
        self._create_and_prepare_client()

        # stop old connection
        old_connection.Stop()

        logger.debug("Wait for Pending")
        # wait pending state

        status, pSystemException = self.gateway.CONN_PLAY_WaitForState(
            self.media_conn,
            self.gateway.MCM_MEDIACONN_STATE_PENDING, 10)
        MSL_ASSERT(status == self.gateway.MSL_SRV_STATUS_OK,
                   "gateway.CONN_PLAY_WaitForState failed")

        status, pSystemException = self.client.CONN_PLAY_WaitForState(
            self.client_media_conn,
            self.client.MCM_MEDIACONN_STATE_PENDING, 10)
        MSL_ASSERT(status == self.client.MSL_SRV_STATUS_OK,
                   "client.CONN_PLAY_WaitForState failed")

        logger.debug("Stopping old connection")
        # free/destroy old connection
        old_connection.Destroy()

        self._prepare_setup_gateway()
        self.RunGateway()
        self._prepare_setup_client()

    def GatewayWaitForMSSI(self, type="FREEZE", reason=None, timeout=30):
        '''
        Wait for an MSSI on the Gateway side of the connection

        :param type: A string from [FREEZE, RESUME, STOP]. Defaults to "FREEZE"
        :param reason: The value of SYSTEMOBJECT_MSSI_PROPID_I_REASON to be validated. Default is no validation
        :param timeout: Timeout to wait for the MSSI
        '''
        self._waitForMSSI(self.gateway, "gateway", self.media_conn,
                          type=type, reason=reason, timeout=timeout)

    def ClientWaitForMSSI(self, type="FREEZE", reason=None, timeout=30):
        '''
        Wait for an MSSI on the Gateway side of the connection

        :param type: A string from [FREEZE, RESUME, STOP]. Defaults to "FREEZE"
        :param reason: The value of SYSTEMOBJECT_MSSI_PROPID_I_REASON to be validated. Default is no validation
        :param timeout: Timeout to wait for the MSSI
        '''
        self._waitForMSSI(self.client, "client", self.client_media_conn,
                          type=type, reason=reason, timeout=timeout)
class RandomAccessMixing(object):
    '''

    '''
    def SetSpeed(self, speed):
        status = self.target.CONN_PLAY_SetSpeed(self.media_conn, speed)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_SetSpeed failed")

        status, new_speed = self.target.CONN_PLAY_WaitForSpeed(self.media_conn,
                                                       self.target.MSM_SP_NFY_REASON_UPDATE , self.target.MSM_SP_STATUS_OK ,10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForSpeed failed")

        MSL_ASSERT(speed==new_speed,
                   "Speed hasn't changed [%d]!=[%d]" % (speed, new_speed))
        self.speed = speed
        #status = AVDS.Start_Session("PLAY", AVDS.CheckSpeed, AVDS.USE_SAME_SPEED_AS_BEFORE, 0)

    def SetPosition(self, offset, relative_to=None):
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

    def GetPosition(self, relative_to=None ):
        if relative_to is None: relative_to = self.target.MSM_REF_POINT_VSTART

        status = self.target.CONN_PLAY_GetPosition(self.media_conn, relative_to, self.target.MSM_UNIT_V_OFFSET)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_GetPosition failed")

        pPosition = self.target.MSM_POSITION()
        status, pUnits = self.target.CONN_PLAY_WaitForPosition(self.media_conn,
                                                       self.target.MSM_SP_NFY_REASON_QUERY, self.target.MSM_SP_STATUS_OK ,10, pPosition)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForPosition failed")

        return pPosition.vfile_offset_msec.offset
        # TODO: add validation
        # status = self.target.UTIL_ValidatePosition( pPosition.vfile_offset_ms.offset)

