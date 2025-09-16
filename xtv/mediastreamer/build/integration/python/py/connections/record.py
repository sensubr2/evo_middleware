from media_conn import MediaConnection
from server import MslSystem, MSL_TEST_FAIL, BackgroundTasks, MSL_ASSERT

import logging
logger = logging.getLogger("MSL")

class RecordConnection(MediaConnection):
    shrecHandle = None
    shrecLocator = None
    vgv_obj_handle = 0

    def __init__(self, name, service=None, append_recording=None):
        self.job_type = SYSTEMJOB_TYPE_RECORD
        self.media_conn_type = MCM_MEDIACONN_TYPE_RECORDING
        self.append_recording = append_recording

        # list of the vFiles in this recording [(handle, locator, state), ]
        self.vfiles = {}
        super(RecordConnection, self).__init__(name, service)


    def _allocate_resources(self):
    
        if self.isBDL(): # if BDL Recording no Shrec
            self.destLocator = self.target.SYSTEMLOCATOR_NULL_HANDLE

        else: # Normal Recording
            if self.append_recording:
                # check if it's append
                status, recVfileLoc =\
                    self.target.CONN_RECORD_GetVfileLoc(MslSystem.VFilesDB, self.append_recording)
                MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_GetVfileLoc failed")
    
                status, self.shrecLocator  = self.target.MFS_GetCloneShrecByVfileLocator(recVfileLoc)
                MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_GetCloneShrecByVfileLocator failed")
    
                status = self.target.MFS_TruncateShrec(self.shrecLocator)
                MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_TruncateShrec failed")
    
                status, self.shrecHandle = self.target.MFS_AppendShrec(self.shrecLocator)
                MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_AppendShrec failed")
    
                self.vfiles[self.append_recording] = (None, recVfileLoc , "STOP")
    
            else: # Normal Recording
                status, self.shrecHandle, self.shrecLocator = self.target.MFS_StartShrecRecording(MslSystem.RecordingPartition)
                MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_StartShrecRecording failed")
    
            self.destLocator = self.shrecLocator

        status ,self.srcLocator = self.target.STREAM_CreateLocatorByServiceId(self.service)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateLocatorByServiceId failed")
        
        status ,tsStreamType, specInversion, carrierNetworkId = \
            self.target.STREAM_GetBroadcasterConfigurationByServiceId(self.service)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_GetBroadcasterConfigurationByServiceId failed")

        status, dsi_type = self.target.STREAM_GetDsiObjectTypeByServiceId(self.service)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_GetDsiObjectTypeByServiceId failed")
        status, dsiHandle = self.target.STREAM_CreateMsoByServiceId(self.service, dsi_type)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateMsoByServiceId failed")

        status = self.target.SimDeliveryMockSetMsoByLocator (self.name, self.srcLocator, dsiHandle)
        # TODO: fix it
        #MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "SimDeliveryMockSetMsoByLocator  failed")
        broadcast_config = self.target.BROADCASTER_CONFIGURATION()
        broadcast_config.transportStreamType = tsStreamType
        broadcast_config.spectrumInversion = specInversion
        broadcast_config.carrierNetworkId = carrierNetworkId

        status = self.target.SimDeliveryMockSetBroadcasterConfiguration(self.srcLocator, broadcast_config)
        MSL_ASSERT(status==self.target.SIM_DELIVERY_STATUS_OK, "SimDeliveryMockSetBroadcasterConfiguration failed")        
        status, sciHandle = self.target.STREAM_CreateMsoByServiceId(self.service, self.target.SYSTEMOBJECT_TYPE_SCI)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "STREAM_CreateMsoByServiceId failed")

        status = self.target.SimDevicemanMockSetMsoByLocator (self.srcLocator, sciHandle)
        MSL_ASSERT(status==self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockSetMsoByLocator  failed")
        del broadcast_config

        status = self.target.SYSTEMOBJECT_Delete(sciHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (SCI) failed")

        status = self.target.SimDevicemanMockSetServiceIdByLocator(self.srcLocator, self.service)
        MSL_ASSERT(status==self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockSetServiceIdByLocator failed")

    def _create_and_prepare(self):
        status, self.media_conn = self.target.CONN_RECORD_Create_Ex(MslSystem.SessionHandle,
                               self.srcLocator, self.destLocator, self.mdmHandle, self.media_conn_type)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_Create failed")

        status = self.target.RASP_Register(self.media_conn, self.target.MCM_MEDIACONN_TYPE_RECORDING)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "RASP_Register failed")
        
        status = self.target.CONN_RECORD_Prepare(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_Prepare failed")

    def _tune(self):
        
        status, ssiHandle = self.target.UTIL_TuneToService(self.media_conn, 10 ) #10 sec timeout
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "UTIL_TuneToService failed")
        
        status = self.target.SYSTEMOBJECT_Delete(ssiHandle)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (SSI) failed")

        status = self.target.CONN_RECORD_WaitForMsoAndSetIt(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_SCI, self.target.SYSTEMOBJECT_STATUS_OK, 40, 5, 0, 1) #TODO Document this
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_WaitForMsoAndSetIt failed")

        if not self.isBDL():  # for BDL we don't need to handle DRM or wait for CASI 

            if self.append_recording:
                status, self.vgv_obj_handle = self.target.VGDRM_RetrieveAndSetLicenseIdAndBlob_Append(MslSystem.VFilesDB, self.append_recording)
                status, drmi_handle = self.target.VGDRM_CreateDRMIObject(self.media_conn, self.job_type)
                if drmi_handle != 0:
                    status, drmi_handle = self.target.VGDRM_UpdateIdentifierInDrmi(self.vgv_obj_handle, drmi_handle)
            else:
                status, drmi_handle = self.target.VGDRM_CreateDRMIObject(self.media_conn, self.job_type)
    
            if drmi_handle != 0:
                self.target.CONN_RECORD_SetMso(self.media_conn, drmi_handle)
    
            status, casiHandle = self.target.CONN_RECORD_WaitForMso(self.media_conn,
                self.target.SYSTEMOBJECT_TYPE_CASI, self.target.SYSTEMOBJECT_STATUS_OK, 20)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_WaitForMso [SYSTEMOBJECT_TYPE_CASI] failed")
    
            status, isValid = self.target.UTIL_ValidateSystemObject(casiHandle, self.target.MSL_SRV_VALID_AUTHORIZED)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "UTIL_ValidateSystemObject failed")
            
            if not self.append_recording:
                status, drmsi_handle = self.target.VGDRM_GetDrmsiFromCASI(casiHandle)
                if drmsi_handle != 0:
                    status, self.vgv_obj_handle = self.target.VGDRM_GetLicenseIdentifier(drmsi_handle)
                else:
                    self.vgv_obj_handle = 0
    
            status = self.target.SYSTEMOBJECT_Delete(casiHandle)
            MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_Delete (CASI) failed")
        # end if not self.isBDL()

        status, pSystemException = self.target.CONN_RECORD_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_WaitForState [MCM_MEDIACONN_STATE_PREPARED] failed")

    def _release_resources(self):
        # in SEGMENTED_DOWNLOAD connection MDM is not involved, so no MDM handle
        if self.mdmHandle != self.target.MDM_HANDLE_INVALID:
            status = self.target.MDM_DeleteMdmHandle(self.mdmHandle)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MDM_DeleteMdmHandle failed")

        status = self.target.SimDeliveryMockReleaseLocator(self.name, self.srcLocator)
        MSL_ASSERT(status==self.target.SIM_DELIVERY_STATUS_OK, "SimDeliveryMockReleaseLocator failed")

        status = self.target.SimDevicemanMockReleaseLocator(self.srcLocator)
        MSL_ASSERT(status==self.target.SIM_DEVICEMAN_STATUS_OK, "SimDevicemanMockReleaseLocator failed")

        for k, v in self.vfiles.items():
            if v[2] is "START":
                #TODO: think if to close them automatically
                logger.info( self.vfiles )
                self.StopVFile(k)
                #raise MSL_TEST_FAIL("Not all vFiles are closed [%s]" % k)
        if not self.isBDL():
            status = self.target.MFS_StopShrecRecording(self.shrecHandle)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_StopShrecRecording failed")
            self.shrecHandle = None
            
        # Save it for possible append...
        # TODO: think when to delete it ? if at all...
        # status = self.target.SYSTEMLOCATOR_Delete(self.shrecLocator) # ???
        #MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_Delete failed")
    
    def StartDummyAssignments(self, delay=5000):
        status , self.msm_indexer_handle = self.target.CONN_RECORD_CreateDummyAssignmentHandle(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_CreateDummyAssignmentHandle failed")
        status = self.target.CONN_RECORD_StartDummyAssignments(delay)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_StartDummyAssignments failed")
    
    def CreateDummyAssignmentHandle(self):
        status ,  self.msm_indexer_handle = self.target.CONN_RECORD_CreateDummyAssignmentHandle(self.media_conn)
        logger.info(("CreateIndexByMCMHandle return status 0x%x,  handle 0x%x") % (status , self.msm_indexer_handle))
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_CreateDummyAssignmentHandle failed")
        
    def setAssignmentsAtLastStart(self,data):
        status = self.target.CONN_RECORD_SetNewAssignmentAtLastStartPosition(self.msm_indexer_handle,len(data),data)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_setAssignmentsAtLastStart failed")
        logger.info("setAssignmentsAtLastStart OK")

    def setDummyAssignmentCallback(self):
        status = self.target.CONN_RECORD_StartDummyAssignments(500)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_StartDummyAssignments failed")
        logger.info("tartDummyAssignments(500) OK")

    def SetAssignment(self , data):
        status = self.target.CONN_RECORD_SetAssignment(self.msm_indexer_handle , len(data),data)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "SetAssignmen")
        logger.info("SetAssignment OK")

    def SetNewAssignmentByPacket(self,data,pocketOffset):
        status = self.target.CONN_RECORD_SetNewAssignmentByPacket(self.msm_indexer_handle , len(data),data, pocketOffset,10,False)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "SetAssignmentByPacke")
        logger.info("SetAssignment OK")

    def MSMinit(self):
        status = self.target.CONN_RECORD_MSMinit()
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MSM_init")
        logger.info("MSM_init OK")

    def GetLastStartPosition(self):
        status = self.target.CONN_PLAY_GetLastStartPosition(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "GetLastStartPosition")
        logger.info("GetLastStartPosition OK")
    
    def SetAssignmentListener(self,indexName = "dummy"):
        status , listener_handle = self.target.CONN_RECORD_SetAssignmentListener(self.media_conn ,indexName)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "SetAssignmentListener")
        logger.info("SetAssignmentListener OK")
    
    def CancelDummyAssignments(self):
        status = self.target.CONN_RECORD_CancelDummyAssignments()
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_CancelDummyAssignments failed")
        logger.info("CancelDummyAssignments OK")       
        
    def Prepare(self):
        self._allocate_resources()
        self._request_mdm_handle()
        self._create_and_prepare()
        self._tune()

    def StartVFile(self, name):

        if not self.isBDL():
            status , vfileHandle, vfileLocator = self.target.MFS_CreateVfile(self.shrecHandle, False)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_CreateVfile failed")
            
            status = self.target.MFS_StartVfileRecording(vfileHandle)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_StartVfileRecording failed")

        else:
            status, vfileLocator, vfileHandle  = self.target.MFS_CreateBdlVFileLocator()
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_CreateBdlVFileLocato failed")

        status = self.target.CONN_RECORD_SaveVfileLoc(self.service, MslSystem.VFilesDB, name, vfileLocator)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_SaveVfileLoc failed")

        self.vfiles[name] = (vfileHandle, vfileLocator , "START")
        
        return vfileLocator

    def StopVFile(self, name):
        vfileHandle, vfileLocator, state = self.vfiles[name]
        
        if not self.isBDL():
            status = self.target.MFS_StopVfileRecording(vfileHandle)
            MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_StopVfileRecording failed")
        
        status = self.target.MFS_CloseVfile(vfileHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_CloseVfile failed")
        self.vfiles[name] = (vfileHandle, vfileLocator , "STOP")

    def DeleteVFile(self, name):
        vfileHandle, vfileLocator, state = self.vfiles[name]
        
        status = self.target.MFS_DeleteVfile(vfileLocator)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_DeleteVfile failed")
        self.vfiles[name] = (vfileHandle, vfileLocator , "DELETE")

    def AppendVFile(self, name):
        vfileHandle, vfileLocator, state = self.vfiles[name]
        if state is not "STOP":
            raise MSL_TEST_FAIL("Can't append if VFile isn't stopped")
        
        status, tempVFileHandle, tempVFileLoc = self.target.MFS_CloneVfileByLocator(vfileLocator, 1, 0)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_CloneVfileByLocator failed")
        
        status = self.target.MFS_ResumeVfileRecording(tempVFileHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_ResumeVfileRecording failed")
        
        status, vfileHandle = self.target.MFS_AppendVfile(vfileLocator)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_AppendVfile failed")
        
        status = self.target.MFS_ResumeVfileRecording(vfileHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_ResumeVfileRecording failed")

        status = self.target.MFS_DeleteVfile(tempVFileLoc)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_DeleteVfile failed")

        self.vfiles[name] = vfileHandle, vfileLocator, "START"

    def Append(self, name):
        self.Prepare(self.service)
        self.AppendVFile(name)
        self.Run()
    
    def GetVFileEnd(self, name=None):
        '''
        Get the end of the vfile as MSM_VFILE_POSITION
        :param name: the name of the vfile, if not defined it will be the first vfile
        '''
        if name:
            vfileHandle, vfileLocator, state = self.vfiles[name]
        else:
            vfileHandle, vfileLocator, state = self.vfiles.values()[0]

        position = self.target.MSM_VFILE_POSITION()
        status = self.target.MFS_GetEnd(vfileHandle, self.target.MSM_REF_POINT_POSITION, position)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MFS_GetEnd(MSM_REF_POINT_POSITION) failed")
        return position


    def Run(self):
        status = self.target.CONN_RECORD_Run(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_Run failed")
        
        status = self.target.RASP_AddEvent(self.media_conn, self.target.NON_PID_EVENT_MASK, self.target.PARSE_PMT_GetEsTpid())
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "RASP_AddEvent failed")
        
        status, pSystemException = self.target.CONN_RECORD_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_RUNNING, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_WaitForState [MCM_MEDIACONN_STATE_RUNNING] failed")

        if self.vgv_obj_handle != 0:
            # TBD: what happens if we have more than 1 vfile per shrec? The monolithic C code also assumes that the DB on the STB can contain a license per vfile.
            name = self.vfiles.keys()[0]
            status = self.target.VGDRM_GetAndStoreLicenseIdAndBlob(self.vgv_obj_handle, MslSystem.VFilesDB, name)

    def Stop(self):
        status = self.target.RASP_RemEvent(self.media_conn, self.target.NON_PID_EVENT_MASK)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "RASP_RemEvent failed")
        
        status = self.target.RASP_UnRegister(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "RASP_UnRegister failed")
        
        status = self.target.CONN_RECORD_Stop(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_Stop failed")
        
        status, pSystemException = self.target.CONN_RECORD_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_STOPPED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_WaitForState [MCM_MEDIACONN_STATE_STOPPED] failed")

    def Destroy(self):
        status = self.target.CONN_RECORD_Free(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_Free failed")
        
        status, pSystemException = self.target.CONN_RECORD_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_FREED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_WaitForState [MCM_MEDIACONN_STATE_FREED] failed")

        status = self.target.CONN_RECORD_Destroy(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_Destroy failed")

        self._release_resources()
    def isBDL(self):
        return self.media_conn_type == MCM_MEDIACONN_TYPE_BDL_RECORDING
    
    def __repr__(self):
        return "<Record  conn:%s, service:%s>" % (str(self.media_conn), str(self.service))


from server.stoppable_thread import StoppableThreadMixing

class BackgroundRecording(StoppableThreadMixing):
    counter = "A"
    current_recording = None
    
    def __init__(self, service, event_duration_sec=60, event_duration_min=None,*argv, **kwarg):
        if event_duration_min: event_duration_sec = event_duration_min * 60.0
        logger.info("== Event Duration is %0.2fsec==" % event_duration_sec)
        StoppableThreadMixing.__init__(self, event_duration_sec, *argv, **kwarg)
        BackgroundTasks.append(self)
        self.service = service
        self.record_list = []
        # make a unique name for each recording
        self.id = hex(hash(tuple([service, self])))[4:]
        self.record_connection = RecordConnection("rec-%s" % self.id, service)

    def Action(self):
        # stop current VFile
        if self.current_recording:
            logger.info("== Stop VFile: %s ==" % self.current_recording)
            self.record_connection.StopVFile(self.current_recording)

        event_name = "%s-Event%s" % (self.id,self.counter)

        # start new VFile
        logger.info("== Start VFile:%s ==" % event_name)
        self.record_connection.StartVFile(event_name)

        # run connection in the first loop
        if self.current_recording is None:
            self.record_connection.Run()

        self.current_recording = event_name
        self.record_list.append(self.current_recording)
        self.counter = chr (ord(self.counter) + 1)

    def Cleanup(self):
        logger.info('%s cleanup' % self.id)
        if self.current_recording:
            logger.info("== Stop Record: %s ==" % self.current_recording)
            self.record_connection.StopVFile(self.current_recording)
        self.record_connection.Stop()
        self.record_connection.Destroy()
        logger.info("record_list:%s" % self.record_list)
