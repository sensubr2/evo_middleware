from media_conn import MediaConnection, RandomAccessMixing
from playback import PlaybackConnection
from server import MslSystem, MSL_TEST_FAIL, MSL_ASSERT, extend_docstring
from server.mpegts import *
import rpyc

import logging
logger = logging.getLogger("MSL")

class TranscodePlaybackConnection(PlaybackConnection):

    def __init__(self, name, transcoding_profile, service=None, initial_position=None, initial_speed=1000, **kwargs):
        super(TranscodePlaybackConnection, self).__init__(name, service, **kwargs)

        self.job_type = self.target.SYSTEMJOB_TYPE_TRANSCODE_RECORDING_TO_HTTP
        self.mcmType = self.target.MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP
        self.transcoding_profile = transcoding_profile
        self.speed = initial_speed

    def GetUrl(self):
        gateway_ip = str(MslSystem.servers["GW"]['server'].internal_hostname)
        cfg_file = MslSystem.GetConfigFile("/NDS/config/systemcommon.cfg")

        port = int(cfg_file.get('TRANSCODING', 'TRANSCODE_PORT_NUMBER'), 0)
        uri = cfg_file.get('TRANSCODING', 'TRANSCODE_URI_PATH').strip('"')
        url = "http://%s:%d/%s/%s" % (gateway_ip, port, uri, self.name)
        logger.info("url=[%s]" % url)
        return url

    def _allocate_resources(self):
        status , self.destLocator = self.target.SYSTEMLOCATOR_CreateEmpty (self.target.SYSTEMLOCATOR_PROTOCOL_LOCAL,
            self.target.SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION)
        MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_CreateEmpty failed")

        status =  self.target.SYSTEMLOCATOR_SetStringProperty (self.destLocator, self.target.SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS, self.client_ip)
        MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_SetStringProperty failed")

        status =  self.target.SYSTEMLOCATOR_SetStringProperty (self.destLocator, self.target.SYSTEMLOCATOR_PROPID_S_CONTENT_URI, self.uri)
        MSL_ASSERT(status==self.target.SYSTEMLOCATOR_STATUS_OK, "SYSTEMLOCATOR_SetStringProperty failed")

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
        
        self._generate_txi()

        #TODO: check if we need those calls here ?
        # MS team comfirmed those call should be removed
        # self.SetSpeed(self.initial_speed)
        # self.SetPosition(self.initial_position[1],self.initial_position[0], validate_position=False)

        status = self.target.CONN_PLAY_Prepare(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Prepare failed")
        
        status, self.msciHandle = self.target.CONN_LIVE_WaitForMso(self.media_conn,
            self.target.SYSTEMOBJECT_TYPE_SCI, self.target.SYSTEMOBJECT_STATUS_OK, 20)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_WaitForMso(SCI) failed")

        status, scsiHandle = self.target.STREAM_CreateSCSIbyMso(audio_index,self.msciHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MSL_SRV_STREAM_CreateSCSIbyMso failed")

        status = self.target.CONN_LIVE_SetMso(self.media_conn, scsiHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_SetMso(SCSI) failed")

        self._generate_pat_pmt_and_send_psi()

        status, pSystemException = self.target.CONN_PLAY_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_PREPARED, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForState [MCM_MEDIACONN_STATE_PREPARED] failed")
    
    def _generate_txi(self):
        status, txiHandle = self.target.SYSTEMOBJECT_Create(self.target.SYSTEMOBJECT_TYPE_TXI)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_CreateEmpty failed")

        status = self.target.SYSTEMOBJECT_SetInteger(txiHandle, self.target.SYSTEMOBJECT_TXI_PROPID_I_TRANSCODING_PROFILE_ID, self.transcoding_profile)
        MSL_ASSERT(status==self.target.SYSTEMOBJECT_STATUS_OK, "SYSTEMOBJECT_SetInteger() failed")

        status = self.target.CONN_LIVE_SetMso(self.media_conn, txiHandle)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_LIVE_SetMso(TXI) failed")
        #TODO: when to delete TXI object ?

    def _generate_pat_pmt_and_send_psi(self):
        cfg_file = MslSystem.GetConfigFile("/NDS/config/systemcommon.cfg")

        video_foramt = int(cfg_file.get('TRANSCODING_PROFILE_%d' % self.transcoding_profile, 'VIDEO_ENCODER_FORMAT'), 0)
        audio_foramt = int(cfg_file.get('TRANSCODING_PROFILE_%d' % self.transcoding_profile, 'AUDIO_ENCODER_FORMAT'), 0)

        pat = createPAT(int(cfg_file.get('TRANSCODING', 'PMT_TPID'), 0))
        pmt = createPMT(video_pid=int(cfg_file.get('TRANSCODING', 'VIDEO_STREAM_TPID'), 0), 
                        audio_pid=int(cfg_file.get('TRANSCODING', 'AUDIO_STREAM_TPID'), 0), 
                        pcr_pid=int(cfg_file.get('TRANSCODING', 'PCR_TPID'), 0),
                        video_format=video_foramt,
                        audio_format=audio_foramt)
        logger.info(binascii.hexlify(pat))
        logger.info(binascii.hexlify(pmt))

        status, psiHandle = self.target.PARSE_PMT_CreatePSI(pat, len(pat), pmt, len(pmt))
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "MSL_SRV_PARSE_PMT_CreatePSI failed")

        status = self.target.SimMockSendMso(self.media_conn, psiHandle)
        MSL_ASSERT(status==self.target.SIM_DEVICEMAN_STATUS_OK, "SimMockSendMso failed")

    def Prepare(self):

        logger.info("Waiting for Client request")
        status, self.pHttpConn, self.pMSMCookie, self.client_ip, self.uri = self.target.SP_WaitForNetwork(120)
        MSL_ASSERT(status == self.target.MSL_SRV_STATUS_OK, "SP_WaitForNetwork failed")
        self.url_target = self.uri
        logger.info("Got client request, uri = %s ,url_target = %s" % (self.uri, self.url_target))

        self._allocate_resources()
        self._request_mdm_handle()
        self._create_and_prepare()
    
    def Run(self):        
        status = self.target.CONN_PLAY_Run(self.media_conn)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_Run failed")

        status, pSystemException = self.target.CONN_PLAY_WaitForState(self.media_conn,
            self.target.MCM_MEDIACONN_STATE_RUNNING, 10)
        MSL_ASSERT(status==self.target.MSL_SRV_STATUS_OK, "CONN_PLAY_WaitForState [MCM_MEDIACONN_STATE_RUNNING] failed")


import urllib2
import threading

class TestClient(object):
    ret_code = None
    target_url = None

    def __init__(self, target_url, target="CL1"):
        class Client(threading.Thread):
            def run(self):
                logger.info(target_url)
                f = urllib2.urlopen(target_url)

                ret_code = f.getcode()
                data = f.read(100)
                for i in range(200):
                    data = f.read(100)


        self.target_url =  target_url
        self.client = Client()

    def Prepare(self):
        self.client.start()

    def Run(self):
        print self.ret_code       

class CerberusClient(object):
    def __init__(self, target_url, target="TRANSCODING_CLIENT"):
        self.target_url = target_url        
        self.target = MslSystem.Connect(target, "CLIENT")

    def Prepare(self, pmt=None):
        #TODO: replace with Cerberus API
        self.client = self.target.HorizontalClient(self.target_url)
        if not MslSystem.UnitTest:
            self.status = rpyc.async(self.client.StartStreaming)()
        else:
            self.status = 0
    def Run(self):
        #TODO: check how to print the assert from async
        print self.status
        #MSL_ASSERT(self.status.get()==0, "MSL_blabla failed")

    def Stop(self):
        self.client.StopStreaming()

    def Destroy(self):
        pass
