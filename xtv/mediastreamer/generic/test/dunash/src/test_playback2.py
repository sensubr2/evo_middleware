import logging
import unittest
import requests
import time
import thread
import os

import test_queue
from test_queue import tests_q
from ms_test_case import MsTestCase
from dunash.test_driver.validation_funcs import system_status_is_ok, system_status_is_not_ok
from ms_dunash_constants import constants

logger = logging.getLogger(__name__)

class testPlaybackToNetwork(MsTestCase):

   def printInfo(self, func_name, status, ok_status):
        if status == ok_status:
            logging.debug(func_name + " STATUS OK")
        else:
            logging.debug(func_name + " STATUS ERROR")
        return status

   def HttpClientListenerFunc(self, conn_handle, cookie):
        logging.debug("HttpClientListenerFunc CB called")
	global callback_called
        global cb_conn, cb_cookie
	cb_conn = conn_handle
        cb_cookie = cookie
        callback_called += 1
        logging.debug( "cb: HttpClientListenerFunc Done")
        self.cb_lock.release()

   def dlna_client_thread(self, client_name, client_num, client_file):
        logging.debug("%s Thread Started!", client_name)
        global callback_called
	streams_match = 1
        my_client_ip = "192.168.1.1"
        #my_requested_file = "/tmp/playback.fs"
        my_requested_file = "/users/okohalsk/erez.fs"
	chunk_size=188
	ts_header_sync = '47'
        

        if (client_num == 2):
            my_client_ip = "192.168.1.2"
            #my_requested_file = "/tmp/playback1.fs"
            my_requested_file = "/users/okohalsk/erez1.fs"
             

	serverFile = open(my_requested_file,"rb")
	serverFile.seek(0)


        if (client_num == 2):
            self.execute_lock2.acquire()
            logging.debug('%s Sending Live Get Request on port: %s', client_name, str(self.httpPort+1))
#            conn = requests.get("http://127.0.0.1:" + str(self.httpPort+1) + "/streams/tmp/playback1.fs", headers={"clientIp":my_client_ip}, stream=True)
            conn = requests.get("http://127.0.0.1:" + str(self.httpPort+1) + "/streams/users/okohalsk/erez1.fs", headers={"clientIp":my_client_ip,"PlaySpeed":"speed=2"}, stream=True)
            
        elif (client_num == 1):
            self.execute_lock.acquire()           
            logging.debug('%s Sending Live Get Request on port: %s', client_name, str(self.httpPort+1))
#            conn = requests.get("http://127.0.0.1:" + str(self.httpPort+1) + "/streams/tmp/playback.fs", headers={"clientIp":my_client_ip}, stream=True)
            conn = requests.get("http://127.0.0.1:" + str(self.httpPort+1) + "/streams/users/okohalsk/erez.fs", headers={"clientIp":my_client_ip,"getAvailableSeekRange.dlna.org":"1","TimeSeekRange.dlna.org":"npt=500-"}, stream=True)

        
    	
	logging.debug("%s Received Get Response", client_name)
	logging.debug(conn)
        logging.debug("Received Headers: %s",conn.headers)

        logging.debug("%s Receiving Data Buffers...", client_name)
	
	for data in conn.iter_content(chunk_size): 
            if data: # filter out keep-alive new chunks
                sync_dat = "".join("{0:x}".format(ord(c)) for c in data[0])
		if (sync_dat != ts_header_sync):
                    serverBuff = serverFile.read(chunk_size)
                    if (serverBuff != data):
                        streams_match = 0
                    client_file.write(data)
                    client_file.flush()

	if (streams_match == 1):
            logging.debug("STREAM MATCH")
	else:
            logging.debug("ERROR: STREAMS MISMATCH!")

        logging.debug("%s Closing Connection", client_name)
        if (client_num == 2):		
            self.execute_lock2.release()
        elif (client_num == 1):		
            self.execute_lock.release()
        conn.close()		
	client_file.close()		
	serverFile.close()

   def test_playback_to_network(self):
        logging.debug('*************************************')
        logging.debug('* Starting PLAYBACK TO NETWORK Test *')
        logging.debug('*************************************')
        #global g_RunLevelsExecuted
        cb_lock = thread.allocate_lock()
        self.cb_lock = cb_lock
        self.cb_lock.acquire()
	execute_lock = thread.allocate_lock()
	self.execute_lock = execute_lock
	execute_lock2 = thread.allocate_lock()
	self.execute_lock2 = execute_lock2
        global callback_called
        callback_called = 0

        t = self.ms_target

        l_OutputPath = "/users/" + os.environ['USER'] + "/cunit/results/XSI_PC/"
        clientFile1 = open(l_OutputPath+"playback1.ts","wb")
	clientFile = open(l_OutputPath+"playback.ts","wb")

        stat = self.printInfo("func:PREP INIT", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestPrepare'], 0), constants['MSM_STATUS_OK'])
        if stat != (constants['MSM_STATUS_OK']):
           exit(1)
        self.printInfo("func:ACTIVE", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestActive'], 0), constants['MSM_NETWORK_STATUS_OK'])
        
        #register new client
        self.printInfo("func:MSM_NETWORK_RegisterNewClientListener", t.MSM_NETWORK_RegisterNewClientListener(self.HttpClientListenerFunc), constants['MSM_NETWORK_STATUS_OK'])
	#self.printInfo("func:MS_DEVICEMAN_RegisterActivityResponseListener", t.MS_DEVICEMAN_RegisterActivityResponseListener(self.HttpClientListenerFunc), constants['MSM_NETWORK_STATUS_OK'])

	logging.debug('Starting Client and Waiting for HttpClientListenerFunc CB')
	
	try:
            thread.start_new_thread( self.dlna_client_thread, ("DLNA Client 1", 1, clientFile) )
            thread.start_new_thread( self.dlna_client_thread, ("DLNA Client 2", 2, clientFile1) )
	except:
            logging.debug('Error: unable to start client thread')

        #self.wait_for_cb()
        logging.debug('Waiting For First Client Register CB')
        self.cb_lock.acquire()
        #logging.debug('Waiting For Second Client Register CB')
        #self.cb_lock.acquire()

        logging.debug('ABOUT TO OPEN CONNECTION 1')
    
        #open  client 1  
        h_media_conn = 101
        h_replace_mc = 111
        params_bag = {"params_bit_mask":0, "record_open_type":0}

    
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_VFILE'])
        source = params['handle']
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION'])
        destination = params['handle']
        t.SYSTEMLOCATOR_SetStringProperty(source, constants['SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS'], "192.168.1.2")
        t.SYSTEMLOCATOR_SetStringProperty(source, constants['SYSTEMLOCATOR_PROPID_S_CONTENT_URI'], "/users/okohalsk/erez1.fs")
        t.SYSTEMLOCATOR_SetStringProperty(source, constants['SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE'], "/users/okohalsk/erez1.fs")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS'], "192.168.1.2")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_CONTENT_URI'], "/users/okohalsk/erez1.fs")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE'], "/users/okohalsk/erez1.fs")
        self.printInfo("func:MS_DEVICEMAN_Open", t.MS_DEVICEMAN_Open(h_media_conn , h_replace_mc, constants['MCM_MEDIACONN_TYPE_PLAY_TO_HTTP'] ,source, destination, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])


        #notify status
        #self.printInfo("func:MSM_NETWORK_NotifiyStatus", t.MSM_NETWORK_NotifiyStatus(cb_conn, cb_cookie, constants['MSM_NETWORK_STATUS_OK']), constants['MSM_NETWORK_STATUS_OK'])



        (result, params) = t.SYSTEMOBJECT_Create(constants['SYSTEMOBJECT_TYPE_CONTI'])
        h_conti_sys_obj = params['sys_object_handle'] # Configure DLNA Playback Allowed Features
        formatStr = 'video/mpeg'
        params = {}
        (result, params) = self.ms_target.SYSTEMSTRING_Create(formatStr,len(formatStr), 6, 65535, True)
        format_string_handle = params['handle']
        t.SYSTEMOBJECT_SetString(h_conti_sys_obj, constants['SYSTEMOBJECT_CONTI_PROPID_S_CONTENT_FORMAT'], format_string_handle)
        additionalInfoStr = 'DLNA.ORG_PN=AVC_TS_MP_SD_HEAAC_L2_ISO;DLNA.ORG_OP=00;DLNA.ORG_CI=1;DLNA.ORG_PS=2,4,8,16,32,-2,-4,-8,-16,-32'
        params = {}
        (result, params) = self.ms_target.SYSTEMSTRING_Create(additionalInfoStr,len(additionalInfoStr), 6, 65535, True)
        additional_info_string_handle = params['handle']
        t.SYSTEMOBJECT_SetString(h_conti_sys_obj, constants['SYSTEMOBJECT_CONTI_PROPID_S_ADDITIONAL_INFO'], additional_info_string_handle)
        self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_conti_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])
                
        (result, params) = t.SYSTEMOBJECT_Create(constants['SYSTEMOBJECT_TYPE_RTI'])
        h_rti_sys_obj = params['sys_object_handle'] # Is Review Buffer
        t.SYSTEMOBJECT_SetInteger(h_rti_sys_obj, constants['SYSTEMOBJECT_RTI_PROPID_I_REVIEW_BUFFER'], 0)

        self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_rti_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])
        #prepare, run
        self.printInfo("func:MS_DEVICEMAN_Prepare", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        self.printInfo("func:MS_DEVICEMAN_Prepare", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_BUFFER_STREAM'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])

        (result, params) = t.SYSTEMOBJECT_Create(constants['SYSTEMOBJECT_TYPE_PSI'])
        h_psi_sys_obj = params['sys_object_handle'] # PAT_PMT
        my_pat = 'myPat                                                                                                                                                                                 '
        t.SYSTEMOBJECT_SetByteArray(h_psi_sys_obj, constants['SYSTEMOBJECT_PSI_PROPID_BA_PAT'], my_pat, 183)
        my_pmt = 'myPmt                                                                                                                                                                                 '
        t.SYSTEMOBJECT_SetByteArray(h_psi_sys_obj, constants['SYSTEMOBJECT_PSI_PROPID_BA_PMT'], my_pmt, 183)
	self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_psi_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])

		
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])


        logging.debug('ABOUT TO OPEN CONNECTION 2')
        #open client 2   
        h_media_conn = 102
        h_replace_mc = 112
        params_bag = {"params_bit_mask":0, "record_open_type":0}
            

        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_VFILE'])
        source = params['handle']
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION'])
        destination = params['handle']
        t.SYSTEMLOCATOR_SetStringProperty(source, constants['SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS'], "192.168.1.1")
        t.SYSTEMLOCATOR_SetStringProperty(source, constants['SYSTEMLOCATOR_PROPID_S_CONTENT_URI'], "/users/okohalsk/erez.fs")
        t.SYSTEMLOCATOR_SetStringProperty(source, constants['SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE'], "/users/okohalsk/erez.fs")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS'], "192.168.1.1")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_CONTENT_URI'], "/users/okohalsk/erez.fs")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE'], "/users/okohalsk/erez.fs")
        self.printInfo("func:MS_DEVICEMAN_Open", t.MS_DEVICEMAN_Open(h_media_conn , h_replace_mc, constants['MCM_MEDIACONN_TYPE_PLAY_TO_HTTP'] ,source, destination, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])

	self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_conti_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])
        self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_rti_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])
        #prepare, run
        self.printInfo("func:MS_DEVICEMAN_Prepare", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        self.printInfo("func:MS_DEVICEMAN_Prepare", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_BUFFER_STREAM'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
	self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_psi_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])

    
	logging.debug('Waiting for Clients to receive full stream..')
	time.sleep(1)
        logging.debug('Waiting for First Client to Close Connection')
	self.execute_lock.acquire()
        logging.debug('Waiting for Second Client to Close Connection')
        self.execute_lock2.acquire()
        #self.wait_for_cb()
	#time.sleep(5)
		
        logging.debug('Starting to Stop and close Mcon1')
        h_media_conn = 101
	try:
            logging.debug('trying to STOP')
            self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
            logging.debug('trying to FREE 1')
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_BUFFER_STREAM']), constants['MSM_DEVICEMAN_STATUS_OK'])
            logging.debug('trying to FREE 2')
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES']), constants['MSM_DEVICEMAN_STATUS_OK'])		
            logging.debug('trying to CLOSE')
            self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        except Exception as e:
            logging.debug('Exception!')
            logging.debug(e.args)
            logging.debug(e.message)
            exc_type, exc_obj, exc_tb = sys.exc_info()
            logging.fatal("Error:exc_type[%s] exc_obj[%s]", exc_type, exc_obj)
		
        logging.debug('2nd Connection Starting to Stop and close Mcon2')
        h_media_conn = 102
	try:
            logging.debug('trying to STOP')
            self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
            logging.debug('trying to FREE 1')
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_BUFFER_STREAM']), constants['MSM_DEVICEMAN_STATUS_OK'])
            logging.debug('trying to FREE 2')
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES']), constants['MSM_DEVICEMAN_STATUS_OK'])		
            logging.debug('trying to CLOSE')
            self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        except Exception as e:
            logging.debug('Exception!')
            logging.debug(e.args)
            logging.debug(e.message)
            exc_type, exc_obj, exc_tb = sys.exc_info()
            logging.fatal("Error:exc_type[%s] exc_obj[%s]", exc_type, exc_obj)	
 
	self.execute_lock.release()
        self.execute_lock2.release()
        logging.debug('Playback To Network 1,2 Test Done')
        time.sleep(3)



