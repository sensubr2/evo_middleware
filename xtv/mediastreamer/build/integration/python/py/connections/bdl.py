from media_conn import MediaConnection
from server import MslSystem, MSL_TEST_FAIL, MSL_ASSERT
from record import RecordConnection
import threading
from Queue import Queue
import logging
logger = logging.getLogger("MSL")


class BDLRecordConnection(RecordConnection):
    START_ACQ_TIMEOUT = 60

    def __init__(self, name, service=None, append_recording=None):
        super(BDLRecordConnection, self).__init__(name, service=service,append_recording=append_recording)

        self.job_type = self.target.SYSTEMJOB_TYPE_RECORD  # Why the heck SYSTEMJOB_TYPE_BDL_RECORD can't be used ?!?!?
        self.media_conn_type = self.target.MCM_MEDIACONN_TYPE_BDL_RECORDING

        self.import_status_queue = Queue(maxsize=5)

    def StartAcquisition(self, vfileName, content_id):
        # assuming there's only one vFile started. (why want you have two vfile in BDL recordning ???)
        self.content_id = content_id

        vfileHandle, vfileLocator, state = self.vfiles[vfileName]
        
        status, self.acq_session_handle = self.target.ACQ_OpenSession(self.media_conn, vfileLocator)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "ACQ_OpenSession failed")

        status = self.target.ACQ_SetCID(self.acq_session_handle, content_id)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "ACQ_SetCID failed")

       
        status = self.target.ACQ_StartCEAcquisition(self.acq_session_handle)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "ACQ_StartCEAcquisition failed")
        
        logger.info("wait for CE to start")
        status = self.target.ACQ_WaitForSessionEventAndStatus(self.acq_session_handle,
                                self.target.MSM_ACQ_CE_EVENT_STARTED, self.target.MSM_ACQ_CE_STATUS_EMPTY, self.START_ACQ_TIMEOUT)
                                                      
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "ACQ_WaitForSessionEventAndStatus failed")

    def WaitForEventFinish(self, timeout):
        status = self.target.ACQ_WaitForSessionEventAndStatus(self.acq_session_handle,
                                                      self.target.MSM_ACQ_CE_EVENT_FINISHED, self.target.MSM_ACQ_CE_STATUS_COMPLETED, timeout)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "ACQ_WaitForSessionEventAndStatus failed")
        
    def WaitForEventPartial(self, timeout):
        status = self.target.ACQ_WaitForSessionEventAndStatus(self.acq_session_handle,
                                                      self.target.MSM_ACQ_CE_EVENT_FINISHED, self.target.MSM_ACQ_CE_STATUS_PARTIAL, timeout)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "ACQ_WaitForSessionEventAndStatus failed")

    def StopAcquisition(self):
        status = self.target.ACQ_StopCEAcquisition(self.acq_session_handle)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "ACQ_StopCEAcquisition failed")
        
        status = self.target.ACQ_CloseSession(self.acq_session_handle)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "ACQ_CloseSession failed")
    
    def Resume(self):
        status, recVfileLoc =\
                   self.target.CONN_RECORD_GetVfileLoc(MslSystem.VFilesDB, self.append_recording)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_RECORD_GetVfileLoc failed")
        
        status, vfileHandle = self.target.MFS_OpenVfile(recVfileLoc)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "MFS_OpenVfile failed")
        
        self.vfiles[self.append_recording] = (vfileHandle, recVfileLoc , "START")
        self._checkShrecStatus(vfileHandle)
        
        self.Prepare()
        self.Run()
        
    def _checkShrecStatus(self,vfileHandle):
        status, shrecLocator = self.target.MFS_GetShrec(vfileHandle)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "MFS_GetShrec failed")
        
        status, shrecState = self.target.MFS_GetShrecState(shrecLocator)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "MFS_GetShrecState failed")
        MSL_ASSERT(shrecState == self.target.E_MSM_MFS_SHREC_STATE_NOT_AFFECTED, "shrec in wrong state")
    
    def Import(self, vfileName, expected_filesize):
        vfileHandle, vfileLocator, state = self.vfiles[vfileName]

        status, index_path = self.target.MSM_IMPORT_GetIndexPath(vfileHandle)
        MSL_ASSERT(status == self.target.MSM_IMPORT_STATUS_OK, "MSM_IMPORT_GetIndexPath failed")

        logger.info("index_path=%s" % index_path)
        data_path = MslSystem.GetStreamDataPath()
        src_path = "%s/%s.bin" %  (data_path, str(self.content_id))

        if not MslSystem.UnitTest:
            # copy the data only if in real test
            conn = MslSystem.servers["GW"]["server"].connection
            conn.modules.shutil.copyfile(src_path, index_path)
            
        status , import_session = self.target.MSM_IMPORT_OpenSession(vfileHandle)
        MSL_ASSERT(status == self.target.MSM_IMPORT_STATUS_OK, "MSM_IMPORT_OpenSession failed")

        status = self.target.MSM_IMPORT_SetContentFileSize(import_session, expected_filesize)
        MSL_ASSERT(status == self.target.MSM_IMPORT_STATUS_OK, "MSM_IMPORT_SetContentFileSize failed")

        status = self.target.pyMSM_IMPORT_SetSciCallback(import_session, self.sci_callback)
        MSL_ASSERT(status == self.target.MSM_IMPORT_STATUS_OK, "pyMSM_IMPORT_SetSciCallback failed")
        
        status = self.target.MSM_MFS_ImportProcessStarted(import_session)
        MSL_ASSERT(status == self.target.MSM_MFS_STATUS_OK, "MSM_MFS_ImportProcessStarted failed")
        
        status = self.target.MSM_IMPORT_SetPECMValidationPolicy(import_session ,self.target.MSM_IMPORT_PECM_VALIDATION_POLICY_VALIDATION_NEEDED)
        MSL_ASSERT(status == self.target.MSM_IMPORT_STATUS_OK, "MSM_IMPORT_SetPECMValidationPolicy failed")

        status = self.target.pyMSM_IMPORT_StartProcessIndex(import_session, self.status_callback)
        MSL_ASSERT(status == self.target.MSM_IMPORT_STATUS_OK, "pyMSM_IMPORT_StartProcessIndex failed")
        if not MslSystem.UnitTest:        
            # wait for status callbacks only in real test
            status = self.import_status_queue.get(timeout=5)
            MSL_ASSERT(status == self.target.MSM_IMPORT_SESSION_STATUS_STARTED, "import fail to start")

            status = self.import_status_queue.get(timeout=60)
            MSL_ASSERT(status == self.target.MSM_IMPORT_SESSION_STATUS_SUCCESS, "import fail to end")

        status = self.target.MSM_IMPORT_CloseSession(import_session)
        MSL_ASSERT(status == self.target.MSM_IMPORT_STATUS_OK, "MSM_IMPORT_CloseSession failed")


    def sci_callback(self, sessionHandle, sci_object_handle):
        #TODO build the prmt object, if I know what it is...
        # right now it's not need cause none of the stream use Pid Remaping, let hope it won't change any time soon
        p_prmt_object_handle, bSciCorrectable = 0, 1
        logger.info("sessionHandle=%d, sci_object_handle=%d" % (sessionHandle, sci_object_handle))
        return p_prmt_object_handle, bSciCorrectable        

    def status_callback(self, sessionHandle, status):
        logger.info("sessionHandle=%d, status=%d" % (sessionHandle, status))
        logger.info("status=[%s]" % self.target.StringifyMSM_IMPORT_SESSION_STATUS_[status])
        # send event that status changed
        self.import_status_queue.put_nowait(status)
        return 0

    #TODO: Add Run (super.Run, StartAcquisition) and Stop (.StopAcquisition, super.Stop). TBD: where does Import go? (probably in the end of .Stop)
