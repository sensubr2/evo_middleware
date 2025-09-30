import logging
import signal
import threading
import re
from utils import *
from playback_utils import *
from xmpp_utils import *
import time

from content_utils import *
from library_utils import *


XMPPteststate="None"
XMPPtestmode="None"
EventToBook=0
errno=0
# Required for synchronize the event notificaiton and the python test
e = threading.Event()


def setup_module(module):
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global xmpp_jid, xmpp_pass, data, eventInstanceId, booked_ids, EventToBook, errno, bookingID, stop_url, booking_url
    eventInstanceId = []
    booked_ids = []
    device_id = get_STB_deviceId()
    playout_url = make_playout_url(device_id)
    booking_url = make_booking_url()
    #response = requests.put(playout_url, json.dumps(
    #    {"id": "dvb://ac.1.3"}))
    body= {"id": "dvb://ac.1.3"}
    response = call_ref_url("put",playout_url,body)
    assert response.status_code == 200
    sleep(3)
    Usercredentials = get_xmpp_user_credentials()
    stop_url = "recordingState/inProgress/"
    xmpp_jid = Usercredentials[0]
    xmpp_pass = Usercredentials[1]
    print "userid :" , xmpp_jid
    print "xmpp_pass:" , xmpp_pass
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 1)

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..."
    XMPPteststate = "DELETING"
    handle_next_state()
    sleep(10)

def handler(signum, frame):
    global XMPPteststate
    print "\n Timeout "
    XMPPteststate = "DELETING"
    handle_next_state()

def handle_post_login():
    global xmpp_server, xmpp_node
    try:
        xmpp_server = get_pubsub_id()
        xmpp_node = get_xmpp_pubsub_node_name("planner")
        xmpp_subscribe(xmpp_server, xmpp_node)
        handle_next_state() # Call for booking an Event
    except:
        print "\n Something went wrong while XMPP Login"
        exit_testcase(1)

def stop_ongoing_recording():
    global booked_ids, stop_url
    print "\n Stop ongoing recording"
    sleep(3)
    filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress'
    planner_response = call_ref_url('get', make_booking_filter_url(filter_query))
    assert planner_response.status_code == 200
    #print "Booking ID ::::::::::::", booked_ids[0]
    stop_url1 = stop_url + booked_ids[0]
    planner_response = call_ref_url('delete', make_delete_url(stop_url1))
    sleep(3)
    assert planner_response.status_code == 200
    sleep(3)
    filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress'
    planner_response = call_ref_url('get', make_booking_filter_url(filter_query))
    assert planner_response.status_code == 204

def planner_addEvent():
    global JsonLoad, XMPPteststate, EventToBook, booked_ids
	# book current and future event
    #print "Event to book :::::::::::::::: " , EventToBook
    eventInstanceId.append(data[data.keys()[0]][EventToBook])
    for instanceId in eventInstanceId:
        body = {
                "contentInstanceId": instanceId,
                "bookingType": "event"
               }
        response = call_ref_url('post',booking_url, body)
        if (response.status_code == 201):
            print "INFO: booking success: " + str(response.json()['id'])
            booked_ids.append(response.json()['id'])
        else:
            print "response:", response.status_code
            print "ERROR: unable to book id: " + str(content)
            print response.json()['errors']
            exit_testcase(1)
    JsonResponse = response.json()
    JsonDump = json.dumps(JsonResponse)
    JsonLoad = json.loads(JsonDump)

    #cleaning the list
    del eventInstanceId[:]

def planner_delEvent():
    for bookingID in booked_ids:
        print "Delete id: " + str(bookingID)
        response = call_ref_url('delete', make_delete_url(bookingID))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(bookingID)
            errno = 3 #"PDL download deletion Failed"
            #cleaning the list
        #cleaning the list
        del booked_ids[:]

def validate_notification(teststate, jsonresp):
    if teststate == "BOOKING":
        if (jsonresp['notificationType'] != "added" and
            jsonresp['payload']['contentInstanceId'] != JsonLoad['contentInstanceId']):
            errno = 2 #"Wrong Recording state in the Notification recieved"
    elif teststate == "UPDATED_START_REC":
        if (jsonresp['notificationType'] != "updated" and
            jsonresp['payload']['recordingState'] != "inProgress"):
            errno = 2 #"Wrong Recording state in the Notification recieved"
    elif teststate == "UPDATED_STOP_REC":
        if (jsonresp['notificationType'] != "updated" and
            jsonresp['payload']['recordingState'] != "ended"):
            errno = 2 #"Wrong Recording state in the Notification recieved"
    elif teststate == "DELETING":
        if (jsonresp['notificationType'] != "deleted" and
            jsonresp['payload']['id'] != JsonLoad['id']):
            errno = 2 #"Wrong Recording state in the Notification recieved"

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


def handle_pubsub_msg(msg):
    global XMPPteststate
#   print "Message Recieved:::::::::::::::: \n"
    jsonresponse = parsingXML_toJson(msg)
#   print "Message recieved :::::::::: " , jsonresponse
#   Assert for the response against the schema
    if(validate_json_draft4(get_schema_path("notification.json"), jsonresponse) == False):
        errno = 5
        handle_next_state()
    validate_notification(XMPPteststate, jsonresponse)
    handle_next_state()

def handle_next_state():
    global XMPPteststate, xmpp_server, xmpp_node, XMPPtestmode
    global xmpp,errno
    print "\n Current State ", XMPPteststate, "Mode", XMPPtestmode
    #signal_resp = signal.signal(signal.SIGALRM, handler)
    if (XMPPtestmode == "ONLYBOOKING" and XMPPteststate == "BOOKING"):
        planner_delEvent()
        XMPPteststate = "DELETING"
    elif (XMPPtestmode == "BOOKING_DELETING" and XMPPteststate == "BOOKING"):
        XMPPteststate = "UPDATED_STOP_REC"
    elif (XMPPtestmode == "BOOKING_TRANSITION_FLOW" and XMPPteststate == "UPDATED_START_REC"):
        XMPPteststate = "UPDATED_STOP_REC"
        sleep(5)
    elif (XMPPtestmode == "ALL_NOTIFICATION_FLOW" and XMPPteststate == "UPDATED_START_REC"):
        sleep(5)
        XMPPteststate = "STOP_ONGOING_REC"


    if XMPPteststate == "None":
        XMPPteststate = "BOOKING"
        planner_addEvent()
    elif XMPPteststate == "BOOKING":
        XMPPteststate = "UPDATED_START_REC"
    elif XMPPteststate == "UPDATED_START_REC":
        XMPPteststate = "UPDATED_STOP_REC"
    elif XMPPteststate == "UPDATED_STOP_REC":
        XMPPteststate = "DELETING"
        planner_delEvent()
    elif XMPPteststate == "STOP_ONGOING_REC":
        XMPPteststate = "UPDATED_STOP_REC"
        stop_ongoing_recording()
    elif XMPPteststate == "DELETING":
        exit_testcase(0)

    #print "\n Post Errno", errno
    if(errno != 0):
        exit_testcase(1)

@pytest.mark.xmpp
def test_planner_booked_notification():
    global XMPPtestmode, XMPPteststate, EventToBook, xmpp_jid, xmpp_pass, errno
    XMPPteststate = "None"
    XMPPtestmode = "ONLYBOOKING"
    EventToBook = 2 # Booking future event
    #logging.basicConfig(level=logging.DEBUG, format='%(levelname)-8s %(message)s')
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0, "Booking Failed"

@pytest.mark.xmpp
def test_planner_delete_notification():
    global XMPPtestmode, XMPPteststate, EventToBook, xmpp_jid, xmpp_pass, errno
    XMPPteststate = "None"
    XMPPtestmode = "BOOKING_DELETING"
    EventToBook = 3 # Booking random future event in the guide
    #logging.basicConfig(level=logging.DEBUG, format='%(levelname)-8s %(message)s')
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0, "Booking Failed"

@pytest.mark.xmpp
def test_planner_bookingtransitionflow_notification():
    global XMPPtestmode, XMPPteststate, EventToBook, xmpp_jid, xmpp_pass, errno
    XMPPteststate = "None"
    XMPPtestmode = "BOOKING_TRANSITION_FLOW"
    EventToBook = 0 # Booking current event
    #logging.basicConfig(level=logging.DEBUG, format='%(levelname)-8s %(message)s')
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0, "Booking Failed"

@pytest.mark.xmpp
@pytest.mark.sanity
def test_planner_allnotifications():
    global XMPPtestmode, XMPPteststate, EventToBook, xmpp_jid, xmpp_pass
    XMPPteststate = "None"
    XMPPtestmode = "ALL_NOTIFICATION_FLOW"
    EventToBook = 0 # Booking immediate next event
    #logging.basicConfig(level=logging.DEBUG, format='%(levelname)-8s %(message)s')
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
