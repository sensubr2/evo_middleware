#PYTHONPATH=/mnt/ms/stb_storage/7401_fs/build/hfrenkel/cunit/XSI_PC/dunash/gen/out:/view/hfrenkel_ms_comp_pc/vobs/BUILD_SYSTEM/DUNASH/:/view/hfrenkel_ms_comp_pc/vobs/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/host

# import time
# import httplib, urllib
# import ms_dunash_host_actives_gen
# import ms_dunash_host_passives_gen
# import ms_dunash_constants
# from dunash.test_driver.handlers import PassiveHandler

# SYSTEM_STATUS_OK = ms_dunash_constants.constants['MSM_NETWORK_STATUS_OK']
# MS_EXPORT_STATUS_OK = ms_dunash_constants.constants['MS_EXPORT_STATUS_OK']


# def printInfo(func_name, status, ok_status):
#     if status == ok_status:
#         print func_name + " STATUS OK"
#     else:
#         print func_name + " STATUS ERROR"
#     return status

# def wait_for_cb():
#     global callback_called
#     while (callback_called < 1):
#         time.sleep(1)
#     callback_called = 0

# def HttpClientListenerFunc(conn_handle, cookie):
#     global callback_called
#     global cb_conn, cb_cookie
#     cb_conn = conn_handle
#     cb_cookie = cookie
#     callback_called = 1
#     print "cb: HttpClientListenerFunc Done"

# def HttpRequestFunc(h_media_conn, request, status):
#     global callback_called
#     global cb_request, cb_req_status, cb_req_conn
#     cb_request = request
#     cb_req_status = status
#     #cb_req_conn = conn
#     callback_called = 1
#     printInfo("cb: HttpRequestFunc", status, MS_EXPORT_STATUS_OK)

# def WriteCompletedFunc(h_media_conn, status):
#     callback_called = 1
#     printInfo("cb:WriteCompletedFunc", status, MS_EXPORT_STATUS_OK)

# def main():
#     port = 7563
#     global callback_called
#     callback_called = 0
#     t = ms_dunash_host_actives_gen.MsTarget("localhost", port, PassiveHandler)

#     stat = printInfo("func:PREP INIT", t.MS_RunLevelRequest(ms_dunash_constants.constants['SYSINIT_RunLevelRequestPrepare'], 0),ms_dunash_constants.constants['MSM_STATUS_OK'])
#     if stat != (ms_dunash_constants.constants['MSM_STATUS_OK']):
#         exit(1)
#     printInfo ("func:ACTIVE", t.MS_RunLevelRequest(ms_dunash_constants.constants['SYSINIT_RunLevelRequestActive'], 0), SYSTEM_STATUS_OK)

#     #register new client
#     printInfo("func:MSM_NETWORK_RegisterNewClientListener", t.MSM_NETWORK_RegisterNewClientListener(HttpClientListenerFunc), SYSTEM_STATUS_OK)
#     wait_for_cb()
    
#     #open    
#     h_media_conn = 103
#     h_replace_mc = 105
#     source = 2
#     destination = 4
#     params_bag = {"params_bit_mask":0, "record_open_type":0}
    
#     printInfo("func:MS_DEVICEMAN_Open", t.MS_DEVICEMAN_Open(h_media_conn , h_replace_mc, ms_dunash_constants.constants['MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP'] ,source, destination, params_bag), ms_dunash_constants.constants['MSM_DEVICEMAN_STATUS_OK'])


#     #notify status
#     printInfo("func:MSM_NETWORK_NotifiyStatus", t.MSM_NETWORK_NotifiyStatus(cb_conn, cb_cookie, SYSTEM_STATUS_OK), SYSTEM_STATUS_OK)

#     #prepare, run
#     printInfo("func:MS_DEVICEMAN_Prepare", t.MS_DEVICEMAN_Prepare(h_media_conn, ms_dunash_constants.constants['MSM_MC_ACT_BUFFER_STREAM'], params_bag), ms_dunash_constants.constants['MSM_DEVICEMAN_STATUS_OK'])
#     printInfo("func:MS_DEVICEMAN_Run", t.MS_DEVICEMAN_Run(h_media_conn, params_bag), ms_dunash_constants.constants['MSM_DEVICEMAN_STATUS_OK'])

#     #wait for request
#     printInfo("func:MS_EXPORT_WaitForRequests", t.MS_EXPORT_WaitForRequests(h_media_conn, HttpRequestFunc), MS_EXPORT_STATUS_OK)
#     wait_for_cb()
#     #notify request status
#     printInfo("func:MS_EXPORT_NotifyRequestStatus", t.MS_EXPORT_NotifyRequestStatus(h_media_conn, cb_request, cb_req_status, WriteCompletedFunc), MS_EXPORT_STATUS_OK)
#     wait_for_cb()
    
#     #status = t.MS_DEVICEMAN_Term()
#     #print ("term status=%d" %status)

#     t.terminate()

# main()
    


from ms_dunash_host_actives_gen import MsTarget as target
from ms_dunash_constants import constants
