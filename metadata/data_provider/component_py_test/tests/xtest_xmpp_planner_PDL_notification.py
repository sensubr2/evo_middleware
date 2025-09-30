import logging
import signal
import threading
import time

from utils import *
from xmpp_utils import *
from device_utils import get_STB_deviceId
from content_utils import *
from library_utils import *

EventToBook=0
errno=0
# Required for synchronize the event notificaiton and the python test
e = threading.Event()

def setup_module(module):
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global device_Id, PDL_download_url, PDL_url, PDL_delete_url, data, xmpp_jid, xmpp_pass
    #with open("../db/PDL_payloads_data.json") as data_file:
    #    data = json.load(data_file)
    #data = json.loads(json.dumps(PDLs))

    #PDL_download_url = make_base_url() + str("/pps/households/123/pdl")
    #PDL_url = make_base_url() + str("/agg/library/planner?embed=eventBooking&bookingType=vod")
    #PDL_delete_url = make_base_url() + str("/pps/households/123/catalog/")
    Usercredentials = get_xmpp_user_credentials()
    xmpp_jid = Usercredentials[0]
    xmpp_pass = Usercredentials[1]

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..."

def timer_callback():
    print "\n WAIT TIME OVER",time.time()
    exit_testcase(1)

def exit_testcase(stat):
    global xmpp_server, xmpp_node, e, errno

    print "\n EXIT TEST CASE"
    xmpp_stop(xmpp_server, xmpp_node)
    clear_wait_time()
    if(stat > 0):
        errno = 2
        print "\n TEST CASE FAILURE"
    e.set()
    e.clear()

def handle_post_login():
    global xmpp_server, xmpp_node
    try:
        xmpp_server = get_pubsub_id()
        xmpp_node = get_xmpp_pubsub_node_name("planner")
        xmpp_subscribe(xmpp_server, xmpp_node)
        handle_next_state("None", "None", "None") # Call for booking an Event
    except:
        print "\n Something went wrong while XMPP Login"
        exit_testcase(1)

def planner_addPDLEvent():
    global JsonLoad, XMPPteststate, event, EventToBook, errno, data
    print json.dumps(data["pdl"][EventToBook])
    body = data["pdl"][EventToBook]
    response = call_ref_url("post",PDL_download_url,body)
    if(response.status_code != 201):
        print "\n PDL Post JSON Response",response.status_code
        errno = 1 #"Event booking Failed"

def planner_delPDLEvent(id):
    global PDL_url, EventToBook, data
    time.sleep(5)
    response = call_ref_url("delete",str(PDL_delete_url)+str(id))
    if(response.status_code != 200):
        errno = 3 #"PDL download deletion Failed"

def validate_notification(jsonresp):
    global errno
    if jsonresp['notificationType'] == "added":
        if jsonresp['payload']['downloadState'] != "notStarted":
            errno = 2 #"Wrong Recording state in the Notification recieved"
        if jsonresp['payload']['downloadContentState'] != "empty":
            errno = 2 #"Wrong Recording state in the Notification recieved"
    elif jsonresp['notificationType'] == "updated":
        if (jsonresp['payload']['downloadState'] != "inProgress" and
            jsonresp['payload']['downloadState'] != "ended"):
            errno = 2 #"Wrong Recording state in the Notification recieved"

def handle_pubsub_msg(msg):
    jsonresponse = parsingXML_toJson(msg)
    # Assert for the response against the schema
    if(validate_json_draft4(get_schema_path("notification.json"), jsonresponse) == False):
        errno = 5
        handle_next_state()
    validate_notification(jsonresponse)
    if(jsonresponse['notificationType'] == "deleted"):
        handle_next_state(jsonresponse['notificationType'], "None", jsonresponse['payload']['id'])
    else:
        handle_next_state(jsonresponse['notificationType'], jsonresponse['payload']['downloadState'], jsonresponse['payload']['id'])

def handle_next_state(notifyType, downloadState,id):
    global errno, xmpp_server, xmpp_node, XMPPtestmode
    global xmpp
    print "\n NotifyType ", notifyType, "downloadState",downloadState, "Errno", errno

    if notifyType == "None":
        planner_addPDLEvent()
    elif notifyType == "deleted":
        exit_testcase(0)
    if downloadState == "ended" or downloadState == "suspended":
        planner_delPDLEvent(id)
    if XMPPtestmode == "ONLYPDLBOOKING" and downloadState == "inProgress":
        planner_delPDLEvent(id)
        exit_testcase(0)
    #print "\n Post Errno", errno
    if(errno != 0):
        exit_testcase(1)

@pytest.mark.PDL
def test_planner_pdl_download_notification():
    global XMPPtestmode, EventToBook, xmpp_jid, xmpp_pass, errno
    print "test_planner_pdl_download_notification"
    XMPPtestmode = "ONLYPDLBOOKING"
    EventToBook = 1
    #logging.basicConfig(level=logging.DEBUG, format='%(levelname)-8s %(message)s')
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0, "Booking Failed"

@pytest.mark.PDL
def test_planner_pdl_delete_notification():
    global XMPPtestmode, EventToBook, xmpp_jid, xmpp_pass, errno
    print"test_planner_pdl_delete_notification"
    XMPPtestmode = "PDL_DOWNLOAD_DELETE"
    EventToBook = 1
    #logging.basicConfig(level=logging.DEBUG, format='%(levelname)-8s %(message)s')
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0, "Booking Failed"

@pytest.mark.PDL
def test_planner_pdl_downloadtransitionflow_notification():
    global XMPPtestmode, EventToBook, xmpp_jid, xmpp_pass, errno
    print "test_planner_pdl_downloadtransitionflow_notification"
    XMPPtestmode = "PDL_DOWNLOAD_TRANSITION_FLOW"
    EventToBook = 1
    #logging.basicConfig(level=logging.DEBUG, format='%(levelname)-8s %(message)s')
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0, "Booking Failed"

