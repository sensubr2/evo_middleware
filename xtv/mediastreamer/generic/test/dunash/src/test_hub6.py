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

class testHub6(MsTestCase):

   def printInfo(self, func_name, status, ok_status):
        if status == ok_status:
            logging.debug(func_name + " STATUS OK")
        else:
            logging.debug(func_name + " STATUS ERROR")
        return status

   def live_to_net_client_thread(self, client_name, client_num, client_file):
        logging.debug('%s Thread Started', client_name)
        global callback_called
	streams_match = 1
        my_client_ip = "192.168.1.1"
        
	chunk_size=188
	ts_header_sync = '47'
        

        if (client_num == 2):
            my_client_ip = "192.168.1.2"
            #self.execute_lock2.acquire()
            logging.debug('%s Sending Live Get Request on port: %s', client_name, str(self.httpPort+1))
            conn = requests.get("http://127.0.0.1:" + str(self.httpPort+1) + "/streams/users/okohalsk/myLive1.fs", headers={"clientIp":my_client_ip,"scid.dlna.org":"1002","MS_Prefix.http_callback_id":"1235","MS_Prefix.connection_type":"1","MS_Prefix.protocol_version":"0"}, stream=True)
       
        elif (client_num == 1):
            #self.execute_lock.acquire()
            logging.debug('%s Sending Live Get Request on port: %s', client_name, str(self.httpPort+1))
            conn = requests.get("http://127.0.0.1:" + str(self.httpPort+1) + "/streams/users/okohalsk/myLive.fs", headers={"clientIp":my_client_ip,"scid.dlna.org":"1001","MS_Prefix.http_callback_id":"1234","MS_Prefix.connection_type":"1","MS_Prefix.protocol_version":"0"}, stream=True)

        elif (client_num == 3):
            my_client_ip = "192.168.1.3"
            #self.execute_lock3.acquire()
            logging.debug('%s Sending Live Get Request on port: %s', client_name, str(self.httpPort+1))
            conn = requests.get("http://127.0.0.1:" + str(self.httpPort+1) + "/streams/users/okohalsk/myLive2.fs", headers={"clientIp":my_client_ip,"scid.dlna.org":"1003","MS_Prefix.http_callback_id":"1236","MS_Prefix.connection_type":"1","MS_Prefix.protocol_version":"0"}, stream=True)
           


        logging.debug('%s Receiving Get Response', client_name)
	logging.debug(conn)

	logging.debug('%s Receiving Data Buffers..', client_name)
	
	chunk_num = 0
	for data in conn.iter_content(chunk_size): 
            if ((chunk_num == 72042) and (client_num == 1)):
		break
            chunk_num += 1
            if data: # filter out keep-alive new chunks
                sync_dat = "".join("{0:x}".format(ord(c)) for c in data[0])
		if (sync_dat != ts_header_sync):
                    #serverBuff = serverFile.read(chunk_size)
                    #if (serverBuff != data):
                        #streams_match = 0
                    client_file.write(data)
                    client_file.flush()

	if (streams_match == 1):
            logging.debug("STREAM MATCH")
	else:
            logging.debug("ERROR: STREAMS MISMATCH!")

        logging.debug('%s Closing Connection', client_name)

        #conn.close()
        #if (client_num == 2):		
        #    self.execute_lock2.release()
        #elif (client_num == 1):		
        #    self.execute_lock.release()
        #conn.close()		
	client_file.close()		


    # **************
    # * TEST Hub 6 *
    # **************
   def test_hub_6(self):
        logging.debug('***********************')
        logging.debug('* Starting Hub 6 Test *')
        logging.debug('***********************')
        cb_lock = thread.allocate_lock()
        self.cb_lock = cb_lock
        self.cb_lock.acquire()
	execute_lock = thread.allocate_lock()
	self.execute_lock = execute_lock
	execute_lock2 = thread.allocate_lock()
	self.execute_lock2 = execute_lock2
        global callback_called
        callback_called = 0

        l_OutputPath = "/users/" + os.environ['USER'] + "/cunit/results/XSI_PC/"
	clientFile = open(l_OutputPath+"myLive.ts","wb")
        clientFile1 = open(l_OutputPath+"myLive1.ts","wb")
	clientFile2 = open(l_OutputPath+"myLive2.ts","wb")
 
        stat = self.printInfo("func:PREP INIT", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestPrepare'], 0), constants['MSM_STATUS_OK'])
        if stat != (constants['MSM_STATUS_OK']):
            exit(1)
        self.printInfo("func:ACTIVE", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestActive'], 0), constants['MSM_NETWORK_STATUS_OK'])

        #register new client
        #self.printInfo("func:MSM_NETWORK_RegisterNewClientListener", t.MSM_NETWORK_RegisterNewClientListener(self.HttpClientListenerFunc), constants['MSM_NETWORK_STATUS_OK'])
	self.printInfo("func:MS_DEVICEMAN_RegisterActivityResponseListener", t.MS_DEVICEMAN_RegisterActivityResponseListener(msapi.activityListenerFuncCb), constants['MSM_DEVICEMAN_STATUS_OK'])


#        logging.debug("ABOUT TO OPEN Record CONNECTION")
        #***********************************************
        source = (t.SYSTEMLOCATOR_Create(constants['SYSTEMLOCATOR_TYPE_SHREC'])[1])["handlePtr"]
        destination = (t.SYSTEMLOCATOR_Create(constants['SYSTEMLOCATOR_TYPE_SHREC'])[1])["handlePtr"]
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_SHARED_RECORD'], l_OutputPath+"file_rec")
        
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

        #time.sleep(1)

        logging.debug("ABOUT TO OPEN LIVE CONNECTION 1")
        #***********************************************
        #open  client 1  
        h_media_conn = 101
        h_replace_mc = 111
        params_bag = {"params_bit_mask":0, "record_open_type":0}

    
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_SHREC'])
        source = params['handle']
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION'])
        destination = params['handle']
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS'], "192.168.1.1")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_UDN'], "1001")
        t.SYSTEMLOCATOR_SetIntegerProperty(destination, constants['SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID'], 1001)
        t.SYSTEMLOCATOR_SetIntegerProperty(destination, constants['SYSTEMLOCATOR_PROPID_I_STREAMING_URI_TAG'], 1234)
        self.printInfo("func:MS_DEVICEMAN_Open", t.MS_DEVICEMAN_Open(h_media_conn , h_replace_mc, constants['MCM_MEDIACONN_TYPE_LIVE_TO_HTTP'] ,source, destination, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])

	#SYSTEMOBJECT_TYPE_DTI
        (result, params) = t.SYSTEMOBJECT_Create(constants['SYSTEMOBJECT_TYPE_DTI'])
        h_dti_sys_obj = params['sys_object_handle'] # Is Review Buffer
        t.SYSTEMOBJECT_SetInteger(h_dti_sys_obj, constants['SYSTEMOBJECT_DTI_PROPID_I_MC_DISPLAY_TARGET'], 1)
        self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_dti_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])

	    
        #prepare, run
	self.printInfo("func:MS_DEVICEMAN_Prepare - CONFIGURE_DEMUX_OUTPUT", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE'], constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'])     
        msapi.waitForActivityCb()
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
	#msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_RUN'], 0)     
        #msapi.waitForActivityCb()

        time.sleep(1)

	logging.debug("Starting Live Client 1")
	
	try:
            thread.start_new_thread( self.live_to_net_client_thread, ("Live To Net Client 1", 1, clientFile) )
            #thread.start_new_thread( self.live_to_net_client_thread, ("Live To Net Client 2", 2, clientFile1) )
	except:
            logging.debug("Error: unable to start client thread")
        time.sleep(1)



        logging.debug("ABOUT TO OPEN LIVE CONNECTION 2")
        #***********************************************
        #open  client 2  
        h_media_conn = 102
        h_replace_mc = 112
        params_bag = {"params_bit_mask":0, "record_open_type":0}

    
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_SHREC'])
        source = params['handle']
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION'])
        destination = params['handle']
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS'], "192.168.1.2")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_UDN'], "1002")
        t.SYSTEMLOCATOR_SetIntegerProperty(destination, constants['SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID'], 1002)
        t.SYSTEMLOCATOR_SetIntegerProperty(destination, constants['SYSTEMLOCATOR_PROPID_I_STREAMING_URI_TAG'], 1235)
        self.printInfo("func:MS_DEVICEMAN_Open", t.MS_DEVICEMAN_Open(h_media_conn , h_replace_mc, constants['MCM_MEDIACONN_TYPE_LIVE_TO_HTTP'] ,source, destination, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])

	#SYSTEMOBJECT_TYPE_DTI
        #(result, params) = t.SYSTEMOBJECT_Create(constants['SYSTEMOBJECT_TYPE_DTI'])
        #h_dti_sys_obj = params['sys_object_handle'] # Is Review Buffer
        #t.SYSTEMOBJECT_SetInteger(h_dti_sys_obj, constants['SYSTEMOBJECT_DTI_PROPID_I_MC_DISPLAY_TARGET'], 1)
        self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_dti_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])

	    
        #prepare, run
	self.printInfo("func:MS_DEVICEMAN_Prepare - CONFIGURE_DEMUX_OUTPUT", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE'], constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'])     
        msapi.waitForActivityCb()
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
	#msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_RUN'], 0)     
        #msapi.waitForActivityCb()

        time.sleep(1)

	logging.debug("Starting Live Client 2")
	
	try:
            #thread.start_new_thread( self.live_to_net_client_thread, ("Live To Net Client 1", 1, clientFile) )
            thread.start_new_thread( self.live_to_net_client_thread, ("Live To Net Client 2", 2, clientFile1) )
	except:
            logging.debug("Error: unable to start client thread")

        logging.debug("ALL THREE ITEMS RUNNING...")
        time.sleep(10)

#	logging.debug("Waiting for Clients to receive full stream..")
#	time.sleep(1)
#        logging.debug("Waiting for First Client to Close Connection")
#	self.execute_lock.acquire()
#        logging.debug("Waiting for Second Client to Close Connection")
#        self.execute_lock2.acquire()
  
        logging.debug("Starting to Stop and close Record")
        #***************************************
        h_media_conn = 100
        #time.sleep(3)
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
        self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])

	
        time.sleep(3)

        logging.debug("Starting to Stop and close Live 2")
        #***************************************
        h_media_conn = 102
	try:
            logging.debug("trying to STOP")
            self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
            msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_STOP'], 0)
            msapi.waitForActivityCb()
            logging.debug("trying to FREE 1")
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT']), constants['MSM_DEVICEMAN_STATUS_OK'])		
            msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_FREE'], constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'])
            msapi.waitForActivityCb()
            logging.debug("trying to CLOSE")
            self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        except Exception as e:
            logging.debug("Exception!")
            logging.debug(e.args)
            logging.debug(e.message)
            exc_type, exc_obj, exc_tb = sys.exc_info()
            logging.fatal("Error:exc_type[%s] exc_obj[%s]", exc_type, exc_obj)
	
        time.sleep(3)	
 

        logging.debug("ABOUT TO OPEN LIVE CONNECTION 3")
        #***********************************************
        #open  live client 3  
        h_media_conn = 103
        h_replace_mc = 113
        params_bag = {"params_bit_mask":0, "record_open_type":0}

    
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_SHREC'])
        source = params['handle']
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION'])
        destination = params['handle']
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS'], "192.168.1.3")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_UDN'], "1003")
        t.SYSTEMLOCATOR_SetIntegerProperty(destination, constants['SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID'], 1003)
        t.SYSTEMLOCATOR_SetIntegerProperty(destination, constants['SYSTEMLOCATOR_PROPID_I_STREAMING_URI_TAG'], 1236)
        self.printInfo("func:MS_DEVICEMAN_Open", t.MS_DEVICEMAN_Open(h_media_conn , h_replace_mc, constants['MCM_MEDIACONN_TYPE_LIVE_TO_HTTP'] ,source, destination, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])

	#SYSTEMOBJECT_TYPE_DTI
        self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_dti_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])

	    
        #prepare, run
	self.printInfo("func:MS_DEVICEMAN_Prepare - CONFIGURE_DEMUX_OUTPUT", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE'], constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'])     
        msapi.waitForActivityCb()
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])

        time.sleep(1)

	logging.debug("Starting Live Client 3")
	
	try:
            thread.start_new_thread( self.live_to_net_client_thread, ("Live To Net Client 3", 3, clientFile2) )
	except:
            logging.debug("Error: unable to start client thread")

        time.sleep(3)



        logging.debug("Starting to Stop and close Live 1")
        #***************************************
        h_media_conn = 101
	try:
            logging.debug("trying to STOP")
            self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
            msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_STOP'], 0)
            msapi.waitForActivityCb()
            logging.debug("trying to FREE 1")
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT']), constants['MSM_DEVICEMAN_STATUS_OK'])		
            msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_FREE'], constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'])
            msapi.waitForActivityCb()
            logging.debug("trying to CLOSE")
            self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        except Exception as e:
            logging.debug("Exception!")
            logging.debug(e.args)
            logging.debug(e.message)
            exc_type, exc_obj, exc_tb = sys.exc_info()
            logging.fatal("Error:exc_type[%s] exc_obj[%s]", exc_type, exc_obj)
	
	time.sleep(3)

 
        logging.debug("Starting to Stop and close Live 3")
        #***************************************
        h_media_conn = 103
	try:
            logging.debug("trying to STOP")
            self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
            msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_STOP'], 0)
            msapi.waitForActivityCb()
            logging.debug("trying to FREE 1")
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT']), constants['MSM_DEVICEMAN_STATUS_OK'])		
            msapi.waitActivitySetInfo(h_media_conn, constants['MCM_MEDIACONN_ACTIVITY_TYPE_FREE'], constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'])
            msapi.waitForActivityCb()
            logging.debug("trying to CLOSE")
            self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        except Exception as e:
            logging.debug("Exception!")
            logging.debug(e.args)
            logging.debug(e.message)
            exc_type, exc_obj, exc_tb = sys.exc_info()
            logging.fatal("Error:exc_type[%s] exc_obj[%s]", exc_type, exc_obj)
	
	time.sleep(3)
 
      
	#self.execute_lock.release()
        #self.execute_lock2.release()
      
        logging.debug("HUB 6 - Test Done")
        time.sleep(2)
        
