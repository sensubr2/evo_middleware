from playback import PlaybackConnection
from server import MslSystem, MSL_TEST_FAIL, MSL_ASSERT

import logging
logger = logging.getLogger("MSL")


class HorizontalPlaybackConnection(PlaybackConnection):
    def __init__(self, name, url_source, service=None):
        # TODO: think if we need service on playback
        # I think we should leave it here cause of AVDS
        # later on we'll put this info together with the "Event" information
        super(HorizontalPlaybackConnection, self).__init__(name, service=None)
        self.job_type = self.target.SYSTEMJOB_TYPE_PLAY_FROM_HORIZONTAL_FILE
        self.mcmType = self.target.MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE
        self.url_source = url_source
        self.sci_type = self.target.SYSTEMOBJECT_TYPE_MSCI
        self.service = self.target.MSL_MASTER_SRV_1  # dummy service for now... , cause AVDS on run need it

    def _allocate_resources(self):

        status, self.destLocator = self.target.BEM_CreateDestLocator(1)  # TODO write what's 1
        status, self.srcLocator = self.target.CONN_PLAY_CreateURILocator(self.url_source)

    def  _release_resources(self):

        status = self.target.MDM_DeleteMdmHandle(self.mdmHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MDM_DeleteMdmHandle failed")

        status = self.target.SYSTEMLOCATOR_Delete(self.destLocator)
        MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_Delete failed")

    def _create_and_prepare(self,audio_index=1):
        status, self.media_conn = self.target.CONN_PLAY_Create_Ex(MslSystem.getSessionHandle(),
                                                          self.srcLocator, self.destLocator, self.mdmHandle, self.mcmType)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Create_Ex failed")

        self.SetSpeed(self.initial_speed)
        self.SetPosition(self.initial_position[1],self.initial_position[0], validate_position=False)
        
        status = self.target.CONN_PLAY_Prepare(self.media_conn)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Prepare failed")

        # TODO: Move this whole function to playback, and call self._stream_select. For HorizontalPlaybackConnection, _stream_select will use MSCI and SCSI (WP378 style)
        status = self.target.CONN_PLAY_WaitForMsoAndSetIt(self.media_conn,
                                                  self.sci_type, self.target.SYSTEMOBJECT_STATUS_OK, 40, audio_index, 0, 1)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForMsoAndSetIt failed")

        status, pSystemException = self.target.CONN_PLAY_WaitForState(self.media_conn,
                                                              self.target.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForState failed")
        MSL_ASSERT(pSystemException == self.target.SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION, "Failed to validate NO EXCEPTION!")

        status = self.target.CONN_SetMediaConnServiceId(self.media_conn, self.service)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "CONN_SetMediaConnServiceId failed")
