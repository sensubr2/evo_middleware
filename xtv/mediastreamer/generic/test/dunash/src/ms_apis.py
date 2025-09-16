import logging
import unittest
import requests
import time
import thread

import test_queue
from test_queue import tests_q
from ms_test_case import MsTestCase
from dunash.test_driver.validation_funcs import system_status_is_ok, system_status_is_not_ok
from ms_dunash_constants import constants

logger = logging.getLogger(__name__)

class msApis():
    global activity_cb_called
    activity_cb_called = 0
    global http_cb_lock
    http_cb_lock =  thread.allocate_lock()

    def waitForActivityCb(self):
        global activity_cb_called
        while (activity_cb_called < 1):
            time.sleep(1)

        if (activity_cb_called > 0):
            activity_cb_called = 0

    def waitActivitySetInfo(self, h_media_connection, activity_type, activity):
        global activity_cb_called
        logging.debug("waitActivitySetInfo - xcon=%d, activity type = %d, activity = %d", h_media_connection, activity_type, activity)
        self.m_WaitMediaConnHandle = h_media_connection
        self.m_WaitActivityType = activity_type
        self.m_WaitActivity = activity
        activity_cb_called = 0


    def activityListenerFuncCb(self, h_media_connection, activity_type, activity, status):
        global activity_cb_called
        logging.debug("ActivityListenerFuncCb - xcon=%d, activity type = %d, activity = %d, status = %d", h_media_connection, activity_type, activity, status)
        if ((self.m_WaitMediaConnHandle == h_media_connection) and (self.m_WaitActivityType == activity_type)):
            #&& (self.m_WaitActivity == activity)):
            activity_cb_called = 1


    def httpClientListenerFunc(self, conn_handle, cookie):
        logging.debug("httpClientListenerFunc CB called")
        global http_cb_lock
        global cb_conn, cb_cookie
	cb_conn = conn_handle
        cb_cookie = cookie
        logging.debug( "cb: httpClientListenerFunc Done")
        http_cb_lock.release()	

    def initHttpClientListenerCBLock(self):	
        global http_cb_lock
        logging.debug("initHttpClientListenerCBLock CB called - Lock initial state Set")
        http_cb_lock.acquire()	
		
    def waitHttpClientListenerCB(self):	
        global http_cb_lock
        logging.debug("waitHttpClientListenerCB CB called")
        http_cb_lock.acquire()
			
msapi = msApis()
