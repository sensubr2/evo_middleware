import getpass
import time
import thread
import httplib, urllib
import requests
import sys
import logging

from dunash.test_driver.handlers import PassiveHandler
from dunash.test_driver import global_info
from dunash.test_driver.dunash_unittest import *

from ms_dunash_host_actives_gen import MsTarget
from ms_dunash_constants import constants

import ConfigParser 

class TestMsXSIBasic(DunashUnmanagedTestCase):

    def printInfo(self, func_name, status, ok_status):
        if status == ok_status:
            print func_name + " STATUS OK"
        else:
            print func_name + " STATUS ERROR"
        return status

    def wait_for_cb(self):
        global callback_called
        while (callback_called < 1):
            time.sleep(1)
        
        if (callback_called > 0):
            callback_called -= 1

    def HttpClientListenerFunc(self, conn_handle, cookie):
        print "HttpClientListenerFunc CB called"
	global callback_called
        global cb_conn, cb_cookie
	cb_conn = conn_handle
        cb_cookie = cookie
        callback_called += 1
        print "cb: HttpClientListenerFunc Done"
        self.cb_lock.release()

    def HttpRequestFunc(self, h_media_conn, request, status):
        global callback_called
        global cb_request, cb_req_status, cb_req_conn
        cb_request = request
        cb_req_status = status
        # cb_req_conn = conn
        callback_called = 1
        printInfo("cb: HttpRequestFunc", status, constants['MS_EXPORT_STATUS_OK'])

    def WriteCompletedFunc(self, h_media_conn, status):
        callback_called = 1
        printInfo("cb:WriteCompletedFunc", status, constants['MS_EXPORT_STATUS_OK'])


    def setUp(self):
        super(TestMsXSIBasic, self).setUp()
        self.target = MsTarget("localhost", 47668, PassiveHandler)

    #def tearDown(self):
    #    super(TestMsXSIBasic, self).tearDown()
    #    self.target.terminate()



    def live_to_net_client_thread(self, client_name, client_num, client_file):
        print client_name
        print " Thread Started!"
        global callback_called
	streams_match = 1
        my_client_ip = "192.168.1.1"
        
	chunk_size=188
	ts_header_sync = '47'
        

        if (client_num == 2):
            my_client_ip = "192.168.1.2"
            self.execute_lock2.acquire()
            print client_name
            print " Sending Get Request"
            conn = requests.get("http://127.0.0.1:12345/streams/users/okohalsk/myLive1.fs", headers={"clientIp":my_client_ip,"scid.dlna.org":"1002","MS_Prefix.http_callback_id":"1235","MS_Prefix.connection_type":"1","MS_Prefix.protocol_version":"0"}, stream=True)
           
 
        elif (client_num == 1):
            self.execute_lock.acquire()
            print client_name
            print " Sending Live Get Request"
            conn = requests.get("http://127.0.0.1:12345/streams/users/okohalsk/myLive.fs", headers={"clientIp":my_client_ip,"scid.dlna.org":"1001","MS_Prefix.http_callback_id":"1234","MS_Prefix.connection_type":"1","MS_Prefix.protocol_version":"0"}, stream=True)

        print client_name
	print " Received Get Response"
	print conn

        print client_name
	print " Receiving Data Buffers..."
	
	chunk_num = 0
	for data in conn.iter_content(chunk_size): 
            if (chunk_num == 42042):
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
            print ("STREAM MATCH")
	else:
            print ("ERROR: STREAMS MISMATCH!")

        print client_name
	print " Closing Connection"
        #conn.close()
        if (client_num == 2):		
            self.execute_lock2.release()
        elif (client_num == 1):		
            self.execute_lock.release()
        conn.close()		
	client_file.close()		


    # *******************************************
    # * TEST LIVE TO NETWORK                    *
    # *******************************************
    def test_live_to_network(self):
        cb_lock = thread.allocate_lock()
        self.cb_lock = cb_lock
        self.cb_lock.acquire()
	execute_lock = thread.allocate_lock()
	self.execute_lock = execute_lock
	execute_lock2 = thread.allocate_lock()
	self.execute_lock2 = execute_lock2
        global callback_called
        callback_called = 0

        t = self.target

	clientFile = open("/users/okohalsk/cunit/results/XSI_PC/myLive.ts","wb")
        clientFile1 = open("/users/okohalsk/cunit/results/XSI_PC/myLive1.ts","wb")
 
        stat = self.printInfo("func:PREP INIT", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestPrepare'], 0), constants['MSM_STATUS_OK'])
        if stat != (constants['MSM_STATUS_OK']):
            exit(1)
        self.printInfo("func:ACTIVE", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestActive'], 0), constants['MSM_NETWORK_STATUS_OK'])

        #register new client
        #self.printInfo("func:MSM_NETWORK_RegisterNewClientListener", t.MSM_NETWORK_RegisterNewClientListener(self.HttpClientListenerFunc), constants['MSM_NETWORK_STATUS_OK'])
	#self.printInfo("func:MS_DEVICEMAN_RegisterActivityResponseListener", t.MS_DEVICEMAN_RegisterActivityResponseListener(self.HttpClientListenerFunc), constants['MSM_NETWORK_STATUS_OK'])

	
        print "ABOUT TO OPEN LIVE CONNECTION 1"
        #**************************************
        #open  client 1  
        h_media_conn = 104
        h_replace_mc = 106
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
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])


        print "ABOUT TO OPEN LIVE CONNECTION 2"
        #**************************************
        #open  client 2  
        h_media_conn = 103
        h_replace_mc = 105
        params_bag = {"params_bit_mask":0, "record_open_type":0}

    
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_SHREC'])
        source = params['handle']
        (result, params) = t.SYSTEMLOCATOR_CreateEmpty(0, constants['SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION'])
        destination = params['handle']
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS'], "192.168.1.2")
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_UDN'], "1001")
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
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])




	print "Starting Live Clients"
	
	try:
            thread.start_new_thread( self.live_to_net_client_thread, ("Live To Net Client 1", 1, clientFile) )
            thread.start_new_thread( self.live_to_net_client_thread, ("Live To Net Client 2", 2, clientFile1) )
	except:
            print "Error: unable to start client thread"


    
	print "Waiting for Clients to receive full stream.."
	time.sleep(1)
        print "Waiting for First Client to Close Connection"
	self.execute_lock.acquire()
        print "Waiting for Second Client to Close Connection"
        self.execute_lock2.acquire()
  
		
        print "Starting to Stop and close Mcon1"
        #***************************************
        h_media_conn = 104
	try:
            print "trying to STOP"
            self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
            print "trying to FREE 1"
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT']), constants['MSM_DEVICEMAN_STATUS_OK'])		
            print "trying to CLOSE"
            self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        except Exception as e:
            print "Exception!"
            print e.args
            print e.message
            exc_type, exc_obj, exc_tb = sys.exc_info()
            logging.fatal("Error:exc_type[%s] exc_obj[%s]", exc_type, exc_obj)
		
        print "Starting to Stop and close Mcon2"
        #***************************************
        h_media_conn = 103
	try:
            print "trying to STOP"
            self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
            print "trying to FREE 1"
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT']), constants['MSM_DEVICEMAN_STATUS_OK'])		
            print "trying to CLOSE"
            self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        except Exception as e:
            print "Exception!"
            print e.args
            print e.message
            exc_type, exc_obj, exc_tb = sys.exc_info()
            logging.fatal("Error:exc_type[%s] exc_obj[%s]", exc_type, exc_obj)
      
	self.execute_lock.release()
        self.execute_lock2.release()
      
        print "Live To Network 1,2 Test Done"
        time.sleep(4)
        
 
