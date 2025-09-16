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
        cb_req_status = {"status":status,"actual_offset":request.offset,"actual_length":request.length}
        # cb_req_conn = conn
        callback_called = 1
        self.printInfo("cb: HttpRequestFunc", status, constants['MS_EXPORT_STATUS_OK'])

    def WriteCompletedFunc(self, h_media_conn, status):
        callback_called = 1
        self.printInfo("cb:WriteCompletedFunc", status, constants['MS_EXPORT_STATUS_OK'])


    def setUp(self):
        super(TestMsXSIBasic, self).setUp()
        # if we want to create a new client for each run, we need to use spawn. for now, only one client is used for all tests (created in the script)
#        new_port = global_info.control_target.spawn_target(
#                     "/mnt/ms/stb_storage/7401_fs/build/hfrenkel/cunit/XSI_PC/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin/MS_Process", ['0'], {})
#        self.target = MsTarget("localhost", new_port, PassiveHandler)
        self.target = MsTarget("localhost", 47668, PassiveHandler)


    def tearDown(self):
        super(TestMsXSIBasic, self).tearDown()
        self.target.terminate()



#     def test_shared_planner(self):
#         global callback_called
#         callback_called = 0
        
#         t = self.target
        
#         stat = self.printInfo("func:PREP INIT", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestPrepare'], 0), constants['MSM_STATUS_OK'])
#         if stat != (constants['MSM_STATUS_OK']):
#             exit(1)
#         self.printInfo("func:ACTIVE", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestActive'], 0), constants['MSM_NETWORK_STATUS_OK'])

#         #register new client
#         self.printInfo("func:MSM_NETWORK_RegisterNewClientListener", t.MSM_NETWORK_RegisterNewClientListener(self.HttpClientListenerFunc), constants['MSM_NETWORK_STATUS_OK'])
#         self.wait_for_cb()
        
#         #open    
#         h_media_conn = 103
#         h_replace_mc = 105
#         source = 2
#         destination = 4
#         params_bag = {"params_bit_mask":0, "record_open_type":0}
        
#         self.printInfo("func:MS_DEVICEMAN_Open", t.MS_DEVICEMAN_Open(h_media_conn , h_replace_mc, constants['MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP'] ,source, destination, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
         
#         #notify status
#         self.printInfo("func:MSM_NETWORK_NotifiyStatus", t.MSM_NETWORK_NotifiyStatus(cb_conn, cb_cookie, constants['MSM_NETWORK_STATUS_OK']), constants['MSM_NETWORK_STATUS_OK'])

#         #prepare, run
#         self.printInfo("func:MS_DEVICEMAN_Prepare", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_BUFFER_STREAM'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
#         self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
#         #wait for request
#         self.printInfo("func:MS_EXPORT_WaitForRequests", t.MS_EXPORT_WaitForRequests(h_media_conn, self.HttpRequestFunc), constants['MS_EXPORT_STATUS_OK'])
#         self.wait_for_cb()
#         #notify request status
#         self.printInfo("func:MS_EXPORT_NotifyRequestStatus", t.MS_EXPORT_NotifyRequestStatus(h_media_conn, cb_request, cb_req_status, self.WriteCompletedFunc), constants['MS_EXPORT_STATUS_OK'])
#         self.wait_for_cb()  
#         #status = t.MS_DEVICEMAN_Term()


    def test_record(self):
        global callback_called
        callback_called = 0
        
        t = self.target

        source = (t.SYSTEMLOCATOR_Create(constants['SYSTEMLOCATOR_TYPE_SHREC'])[1])["handlePtr"]
        destination = (t.SYSTEMLOCATOR_Create(constants['SYSTEMLOCATOR_TYPE_SHREC'])[1])["handlePtr"]
        t.SYSTEMLOCATOR_SetStringProperty(destination, constants['SYSTEMLOCATOR_PROPID_S_SHARED_RECORD'], "/users/hfrenkel/file_rec")

        stat = self.printInfo("func:PREP INIT", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestPrepare'], 0), constants['MSM_STATUS_OK'])
        if stat != (constants['MSM_STATUS_OK']):
            exit(1)
        self.printInfo("func:ACTIVE", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestActive'], 0), constants['MSM_NETWORK_STATUS_OK'])
   
        #open    
        h_media_conn = 103
        h_replace_mc = 105
#        source = 2
#        destination = 11
        
        params_bag = {"params_bit_mask": constants['MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE'], "record_open_type":constants['MSM_PARAMS_BAG_RECORD_OPEN_TYPE_NEW']}
        self.printInfo("func:MS_DEVICEMAN_Open", t.MS_DEVICEMAN_Open(h_media_conn , h_replace_mc, constants['MCM_MEDIACONN_TYPE_RECORDING'] ,source, destination, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        #prepare
        self.printInfo("func:MS_DEVICEMAN_Prepare - CONFIGURE_DEMUX_OUTPUT", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        self.printInfo("func:MS_DEVICEMAN_Prepare - INDEX_FILES", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        
        #run
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        
        time.sleep(3)
        #stop
        self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        #free
        self.printInfo("func:MS_DEVICEMAN_Free - INDEX_FILES", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES']), constants['MSM_DEVICEMAN_STATUS_OK'])
        self.printInfo("func:MS_DEVICEMAN_Free - CONFIGURE_DEMUX_OUTPUT", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT']), constants['MSM_DEVICEMAN_STATUS_OK'])
        self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])

    def dlna_client_thread(self, client_name, client_num, client_file):
        print client_name
        print " Thread Started!"
        global callback_called
	streams_match = 1
        my_client_ip = "192.168.1.1"
        my_requested_file = "/users/okohalsk/erez.fs"
	chunk_size=188
	ts_header_sync = '47'
        

        if (client_num == 2):
            my_client_ip = "192.168.1.2"
            my_requested_file = "/users/okohalsk/erez1.fs"

	serverFile = open(my_requested_file,"rb")
	serverFile.seek(0)


        if (client_num == 2):
            #conn = requests.get("http://127.0.0.1:12345/streams/REC_SD05/streami.str", headers={"clientIp":"192.168.1.1"}, stream=True)
            self.execute_lock2.acquire()
            print client_name
            print " Sending Get Request"
            conn = requests.get("http://127.0.0.1:12345/streams/users/okohalsk/erez1.fs", headers={"clientIp":my_client_ip}, stream=True)
             
 
        elif (client_num == 1):
            self.execute_lock.acquire()
            print client_name
            print " Sending Get Request"
            conn = requests.get("http://127.0.0.1:12345/streams/users/okohalsk/erez.fs", headers={"clientIp":my_client_ip}, stream=True)

        
    	
	print client_name
	print " Received Get Response"
	print conn

        

        print client_name
	print " Receiving Data Buffers..."
	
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
            print ("STREAM MATCH")
	else:
            print ("ERROR: STREAMS MISMATCH!")

        print client_name
	print " Closing Connection"
        if (client_num == 2):		
            self.execute_lock2.release()
        elif (client_num == 1):		
            self.execute_lock.release()
        conn.close()		
	client_file.close()		
	serverFile.close()

    def test_playback_to_network(self):        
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

	#clientFile = open("/users/okohalsk/cunit/results/XSI_PC/erez.ts","wb")
        clientFile1 = open("/users/okohalsk/cunit/results/XSI_PC/erez1.ts","wb")
	clientFile = open("/users/okohalsk/cunit/results/XSI_PC/erez.ts","wb")
 
        stat = self.printInfo("func:PREP INIT", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestPrepare'], 0), constants['MSM_STATUS_OK'])
        if stat != (constants['MSM_STATUS_OK']):
            exit(1)
        self.printInfo("func:ACTIVE", t.MS_RunLevelRequest(constants['SYSINIT_RunLevelRequestActive'], 0), constants['MSM_NETWORK_STATUS_OK'])

        #register new client
        self.printInfo("func:MSM_NETWORK_RegisterNewClientListener", t.MSM_NETWORK_RegisterNewClientListener(self.HttpClientListenerFunc), constants['MSM_NETWORK_STATUS_OK'])
	#self.printInfo("func:MS_DEVICEMAN_RegisterActivityResponseListener", t.MS_DEVICEMAN_RegisterActivityResponseListener(self.HttpClientListenerFunc), constants['MSM_NETWORK_STATUS_OK'])

	print "Starting Client and Waiting for HttpClientListenerFunc CB"
	
	try:
            thread.start_new_thread( self.dlna_client_thread, ("DLNA Client 2", 1, clientFile) )
            thread.start_new_thread( self.dlna_client_thread, ("DLNA Client 1", 2, clientFile1) )
	except:
            print "Error: unable to start client thread"

        #self.wait_for_cb()
        print "Waiting For First Client Register CB"
        self.cb_lock.acquire()
        print "Waiting For Second Client Register CB"
        self.cb_lock.acquire()

        print "ABOUT TO OPEN CONNECTION 1"
    
        #open  client 1  
        h_media_conn = 104
        h_replace_mc = 106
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


        print "ABOUT TO OPEN CONNECTION 2"
        #open client 2   
        h_media_conn = 103
        h_replace_mc = 105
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


        #notify status
        #self.printInfo("func:MSM_NETWORK_NotifiyStatus", t.MSM_NETWORK_NotifiyStatus(cb_conn, cb_cookie, constants['MSM_NETWORK_STATUS_OK']), constants['MSM_NETWORK_STATUS_OK'])

        self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_rti_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])
        #prepare, run
        self.printInfo("func:MS_DEVICEMAN_Prepare", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
        self.printInfo("func:MS_DEVICEMAN_Prepare", t.MS_DEVICEMAN_Prepare(h_media_conn, constants['MSM_MC_ACT_BUFFER_STREAM'], params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])
	self.printInfo("func:MS_DEVICEMAN_UpdateMSO",t.MS_DEVICEMAN_UpdateMediaSelectionObject(h_media_conn, h_psi_sys_obj), constants['MSM_DEVICEMAN_STATUS_OK'])
        self.printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), constants['MSM_DEVICEMAN_STATUS_OK'])

    
	print "Waiting for Clients to receive full stream.."
	time.sleep(1)
        print "Waiting for First Client to Close Connection"
	self.execute_lock.acquire()
        print "Waiting for Second Client to Close Connection"
        self.execute_lock2.acquire()
        #self.wait_for_cb()
	#time.sleep(5)
		
        print "Starting to Stop and close Mcon1"
        h_media_conn = 104
	try:
            print "trying to STOP"
            self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
            print "trying to FREE 1"
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_BUFFER_STREAM']), constants['MSM_DEVICEMAN_STATUS_OK'])
            print "trying to FREE 2"
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES']), constants['MSM_DEVICEMAN_STATUS_OK'])		
            print "trying to CLOSE"
            self.printInfo("func:MS_DEVICEMAN_Close", t.MS_DEVICEMAN_Close(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
        except Exception as e:
            print "Exception!"
            print e.args
            print e.message
            exc_type, exc_obj, exc_tb = sys.exc_info()
            logging.fatal("Error:exc_type[%s] exc_obj[%s]", exc_type, exc_obj)
		
        print "2nd Connection Starting to Stop and close Mcon2"
        h_media_conn = 103
	try:
            print "trying to STOP"
            self.printInfo("func:MS_DEVICEMAN_Stop", t.MS_DEVICEMAN_Stop(h_media_conn), constants['MSM_DEVICEMAN_STATUS_OK'])
            print "trying to FREE 1"
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_BUFFER_STREAM']), constants['MSM_DEVICEMAN_STATUS_OK'])
            print "trying to FREE 2"
            self.printInfo("func:MS_DEVICEMAN_Free", t.MS_DEVICEMAN_Free(h_media_conn, constants['MSM_MC_ACT_OPEN_INDEX_FILES']), constants['MSM_DEVICEMAN_STATUS_OK'])		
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
        print "Playback To Network 1,2 Test Done"
        time.sleep(4)
		
 

 