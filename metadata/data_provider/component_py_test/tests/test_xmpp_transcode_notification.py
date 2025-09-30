import logging
import signal
import threading
import time
import urllib
from utils import *
from library_utils import *
from content_utils import *
from xmpp_utils import *

'''
    1. Service used in the script = dvb://ac.1.1
    2. This test requires 1 completely recorded events on service dvb://ac.1.1 to be already present in the STB

'''
XMPPteststate = "None"
XMPPtestmode = "None"
EventToBook = 0
errno = 0
pvr_id_complete = []
e = threading.Event()


def setup_module(module):
    global xmpp_jid, xmpp_pass
    record_complete_url = make_planner_url() + "?recordingContentState=complete"
    response = call_ref_url("get", record_complete_url)
    length = len(response.json()['content'])
    for i in range(length):
        if response.json()["content"][i]["channel"]["id"] == "dvb://ac.1.1":
            pvr_id_complete.append(response.json()["content"][i]["id"])
    Usercredentials = get_xmpp_user_credentials()
    xmpp_jid = Usercredentials[0]
    xmpp_pass = Usercredentials[1]


def teardown_module(module):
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

@pytest.mark.sanity
def planner_book_transcode():
    global JsonLoad, XMPPteststate, EventToBook, errno, transcode_id
    print pvr_id_complete
    body = {
        "bookingType": "event",
        "bookingId": pvr_id_complete[EventToBook],
        "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
        "audioLanguages": ["eng"]
    }
    booking_response = call_ref_url("post", make_transcode_booking_url(), body)
    if(booking_response.status_code == 201):
        transcode_id = booking_response.json()["id"]
    else:
        print "response:", booking_response.status_code
        print "ERROR: unable to book id: " + str(pvr_id_complete[EventToBook])
        print booking_response.json()['errors']
        exit_testcase(1)

    JsonResponse = booking_response.json()
    JsonDump = json.dumps(JsonResponse)
    JsonLoad = json.loads(JsonDump)


def planner_delete_transcode():
    transcode_delete_url = make_transcode_booking_url() + "/" + urllib.quote_plus(transcode_id)
    response = call_ref_url("delete", transcode_delete_url)
    assert response.status_code == 200

@pytest.mark.sanity
def validate_notification(teststate, jsonresp):
    if teststate == "BOOKING":
        assert jsonresp['notificationType'] == "added", "Wrong Notification"
    elif teststate == "TRANSCODING":
        assert jsonresp['notificationType'] == "updated", "Wrong Notification"
        assert jsonresp['payload']['transcodeState'] == "transcoding", "Wrong Recording state in the Notification recieved"
    elif teststate == "TRANSCODING_COMPLETE":
        assert jsonresp['notificationType'] == "updated", "Wrong Notification"
        assert jsonresp['payload']['transcodeState'] == "completed", "Wrong Recording state in the Notification recieved"
    elif teststate == "DELETING":
        assert jsonresp['notificationType'] == "deleted", "Wrong Notification"
        assert jsonresp['payload']['id'] == JsonLoad['id'], " Wrong Notification with ContentInstanceID"


def timer_callback():
    print "\n WAIT TIME OVER",time.time()
    exit_testcase(1)


def exit_testcase(stat):
    global xmpp_server, xmpp_node, e, errno

    print "\n EXIT TEST CASE"
    xmpp_stop(xmpp_server, xmpp_node)
    clear_wait_time()
    if stat > 0:
        errno = 2
        print "\n TEST CASE FAILURE"
    e.set()
    e.clear()


def handle_pubsub_msg(msg):
    global XMPPteststate, errno
    jsonresponse = parsingXML_toJson(msg)
    if (validate_json_draft4(get_schema_path("notification.json"), jsonresponse) == False):
        errno = 5
        handle_next_state()
    validate_notification(XMPPteststate, jsonresponse)
    handle_next_state()


def handle_next_state():
    global XMPPteststate, xmpp_server, xmpp_node, XMPPtestmode, errno
    print "\n Current State ", XMPPteststate, "Mode", XMPPtestmode
    if (XMPPtestmode == "ONLYBOOKING" and XMPPteststate == "BOOKING"):
        planner_delete_transcode()
        XMPPteststate = "DELETING"
    elif (XMPPtestmode == "BOOKING_DELETING" and XMPPteststate == "BOOKING"):
        XMPPteststate = "TRANSCODING_COMPLETE"
    elif (XMPPtestmode == "BOOKING_TRANSITION_FLOW" and XMPPteststate == "TRANSCODING"):
        XMPPteststate = "TRANSCODING_COMPLETE"
        sleep(5)

    if XMPPteststate == "None":
        XMPPteststate = "BOOKING"
        planner_book_transcode()
    elif XMPPteststate == "BOOKING":
        XMPPteststate = "TRANSCODING"
    elif XMPPteststate == "TRANSCODING":
        XMPPteststate = "TRANSCODING_COMPLETE"
    elif XMPPteststate == "TRANSCODING_COMPLETE":
        XMPPteststate = "DELETING"
        planner_delete_transcode()
    elif XMPPteststate == "DELETING":
        exit_testcase(0)

    if errno != 0:
        exit_testcase(1)

@pytest.mark.mgw
class Test_xmpp_trascode_notification:
    
    @pytest.mark.sanity
    def test_planner_booked_notification(self):
        global XMPPtestmode, XMPPteststate, EventToBook, xmpp_jid, xmpp_pass, errno
        XMPPteststate = "None"
        XMPPtestmode = "ONLYBOOKING"
        EventToBook = 0 # Booking future event
        initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
        set_wait_time(30, 'login', timer_callback)
        e.wait()
        assert errno == 0, "Booking Failed"
    
    @pytest.mark.sanity
    def test_planner_delete_notification(self):
        global XMPPtestmode, XMPPteststate, EventToBook, xmpp_jid, xmpp_pass, errno
        XMPPteststate = "None"
        XMPPtestmode = "BOOKING_DELETING"
        EventToBook = 0 # Booking random future event in the guide
        initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
        set_wait_time(30, 'login', timer_callback)
        e.wait()
        assert errno == 0, "Booking Failed"

    def test_planner_bookingtransitionflow_notification(self):
        global XMPPtestmode, XMPPteststate, EventToBook, xmpp_jid, xmpp_pass, errno
        XMPPteststate = "None"
        XMPPtestmode = "BOOKING_TRANSITION_FLOW"
        EventToBook = 0 # Booking current event
        initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
        set_wait_time(30, 'login', timer_callback)
        e.wait()
        assert errno == 0, "Booking Failed"

