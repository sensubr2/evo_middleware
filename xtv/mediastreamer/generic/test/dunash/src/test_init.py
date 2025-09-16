import logging
import unittest
import requests
import time
import thread
import os
import test_queue
import ms_apis

from ms_apis import msapi
from test_queue import tests_q
from ms_test_case import MsTestCase
from dunash.test_driver.validation_funcs import system_status_is_ok, system_status_is_not_ok
from ms_dunash_constants import constants

logger = logging.getLogger(__name__)

class testInit(MsTestCase):

   def printInfo(self, func_name, status, ok_status):
        if status == ok_status:
            logging.debug(func_name + " STATUS OK")
        else:
            logging.debug(func_name + " STATUS ERROR")
        return status


   def test_init(self):
        logging.debug('*************************************')
        logging.debug('* Starting Init Test - Run Levels   *')
        logging.debug('*************************************')
 
        t = self.ms_target

        l_OutputPath = "/users/" + os.environ['USER'] + "/cunit/results/XSI_PC/"
  
	logging.debug('Moving Media Streamer to Run Level Prepare')
        stat = self.printInfo("func:PREP INIT", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestPrepare'], 0), constants['MSM_STATUS_OK'])
        if stat != (constants['MSM_STATUS_OK']):
           exit(1)

	logging.debug('Moving Media Streamer to Run Level Active')
        self.printInfo("func:ACTIVE", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestActive'], 0), constants['MSM_NETWORK_STATUS_OK'])

        logging.debug('Register Activity Response Listener')
        self.printInfo("func:MS_DEVICEMAN_RegisterActivityResponseListener", t.MS_DEVICEMAN_RegisterActivityResponseListener(msapi.activityListenerFuncCb), constants['MSM_DEVICEMAN_STATUS_OK'])
        logging.debug('Register New Http Client Listener')
        self.printInfo("func:MSM_NETWORK_RegisterNewClientListener", t.MSM_NETWORK_RegisterNewClientListener(msapi.httpClientListenerFunc), constants['MSM_NETWORK_STATUS_OK'])
        logging.debug('Switch Http Listener CB Initial lock status to locked')
        msapi.initHttpClientListenerCBLock()
		
        logging.debug('Init Test - Run Levels Done')
        time.sleep(3)



