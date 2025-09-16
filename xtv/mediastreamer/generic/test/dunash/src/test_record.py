import logging
import unittest
import requests
import time
import os
import test_queue
import ms_apis

from ms_apis import msapi
from test_queue import tests_q
from ms_test_case import MsTestCase
from dunash.test_driver.validation_funcs import system_status_is_ok, system_status_is_not_ok
from ms_dunash_constants import constants

logger = logging.getLogger(__name__)

class testRecord(MsTestCase):

    def printInfo(self, func_name, status, ok_status):
        if status == ok_status:
            logging.debug(func_name + " STATUS OK")
        else:
            logging.debug(func_name + " STATUS ERROR")
        return status

    def test_record(self):
        global callback_called
        callback_called = 0
      
        logging.debug('************************')
        logging.debug('* Starting RECORD Test *')
        logging.debug('************************')

        t = self.ms_target
	l_OutputPath = "/users/" + os.environ['USER'] + "/cunit/results/XSI_PC/"

	#self.printInfo("func:MS_DEVICEMAN_RegisterActivityResponseListener", t.MS_DEVICEMAN_RegisterActivityResponseListener(msapi.activityListenerFuncCb), constants['MSM_DEVICEMAN_STATUS_OK'])
	
        source = (t.SYSTEMLOCATOR_Create(constants['SYSTEMLOCATOR_TYPE_SHREC'])[1])["handlePtr"]
        destination = (t.SYSTEMLOCATOR_Create(constants['SYSTEMLOCATOR_TYPE_SHREC'])[1])["handlePtr"]
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_SHARED_RECORD'], l_OutputPath+"file_rec")
        
#        stat = self.printInfo("func:PREP INIT", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestPrepare'], 0), constants['MSM_STATUS_OK'])
#        if stat != (constants['MSM_STATUS_OK']):
#            exit(1)
#        self.printInfo("func:ACTIVE", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestActive'], 0), constants['MSM_NETWORK_STATUS_OK'])

        # Starting Record Session - Open, Prepare, Run
        #open    
        h_media_conn = 100
        h_replace_mc = 110

        params_bag = {"params_bit_mask": constants['MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE'], "record_open_type":constants['MSM_PARAMS_BAG_RECORD_OPEN_TYPE_NEW']}
        self.printInfo("func:MS_DEVICEMAN_Open", t.MS_DEVICEMAN_Open(h_media_conn , h_replace_mc, constants['MCM_MEDIACONN_TYPE_RECORDING'] ,source, destination, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        #prepare
        self.printInfo("func:MS_DEVICEMAN_Prepare - CONFIGURE_DEMUX_OUTPUT", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE'], constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'])     
        msapi.waitForActivityCb()
		
        self.printInfo("func:MS_DEVICEMAN_Prepare - INDEX_FILES", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE'], constants['MSM_MC_ACT_OPEN_INDEX_FILES'])     
        msapi.waitForActivityCb()
		
        #run
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_RUN'], 0)     
        msapi.waitForActivityCb()

        # Recording for 3 Seconds
        time.sleep(3)

        #Starting To Stop, Free and Close connection
        #stop
        self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
	msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_STOP'], 0)
        msapi.waitForActivityCb()		
        #free
        self.printInfo("func:MS_DEVICEMAN_Free - INDEX_FILES", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES']), constants['MSM_DEVICEMAN_STATUS_OK'])
	msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_FREE'], constants['MSM_MC_ACT_OPEN_INDEX_FILES'])
        msapi.waitForActivityCb()
        
	self.printInfo("func:MS_DEVICEMAN_Free - CONFIGURE_DEMUX_OUTPUT", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT']), constants['MSM_DEVICEMAN_STATUS_OK'])
        msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_FREE'], constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'])
        msapi.waitForActivityCb()
        
	#close
	self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        time.sleep(3)


  
