import threading
from utils import *
from xmpp_utils import *
from content_utils import get_schedule_from_cmdc
from library_utils import *

errno=0
counter = 0
# Required for synchronize the event notificaiton and the python test
e = threading.Event()

def setup_module(module):
    # Get the XMPP User credentials
    global xmpp_jid, xmpp_pass
    Usercredentials = get_xmpp_user_credentials()
    xmpp_jid = Usercredentials[0]
    xmpp_pass = Usercredentials[1]

def teardown_module(module):
    # Delete booked future recording
    delete_ongoing_future_bookings()

def handle_post_login():
    # Login to the XMPP server and subscribe to the planner node
    global xmpp_server, xmpp_node
    try:
        xmpp_server = get_pubsub_id()
        xmpp_node = get_xmpp_pubsub_node_name("planner")
        xmpp_subscribe(xmpp_server, xmpp_node)
        handle_next_state("None", "None") # Call for booking an Event
    except:
        print "\n Something went wrong while XMPP Login"
        errno = 100; # God save me here
        xmpp_stop(xmpp_server, xmpp_node)
        e.set()
        e.clear()

def planner_addEvent():
    global JsonLoad, errno
    event = get_schedule_from_cmdc(['dvb://ac.1.1'],2)
    contentInstanceId = event[event.keys()[0]][2]
    body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
    booking_response = call_ref_url("post", make_booking_url(), body)
    if(booking_response.status_code != 201):
        e.set()
        e.clear()
        errno = 1 #"Event booking Failed"
    JsonResponse = booking_response.json()
    JsonDump = json.dumps(JsonResponse)
    JsonLoad = json.loads(JsonDump)


def planner_delEvent(id):
    global errno
    delresponse = call_ref_url('delete',make_delete_url(JsonLoad['id']))
    if(response.status_code != 200):
        errno = 3

def validate_notification(jsonresp):
    global errno
    if jsonresp['notificationType'] == "added":
        if jsonresp['payload']['contentInstanceId'] != JsonLoad['contentInstanceId']:
            errno = 2 #"Wrong event booked in the Notification recieved"
    elif jsonresp['notificationType'] == "deleted":
        if jsonresp['payload']['id'] != JsonLoad['id']:
            errno = 2 #"Wrong event booked in the Notification recieved"

def handle_pubsub_msg(msg):
    jsonresponse = parsingXML_toJson(msg)
    assert_schema_planner_notification(jsonresponse)
    validate_notification(jsonresponse)
    if(jsonresponse['notificationType'] == "deleted"):
        handle_next_state(jsonresponse['notificationType'], jsonresponse['payload']['id'])
    else:
        handle_next_state(jsonresponse['notificationType'], jsonresponse['payload']['id'])

def handle_next_state(notifyType,id):
    global errno, counter, LOOP_TO_BE_RUN
    print "\n NotifyType ", notifyType, "Errno", errno, "Counter", counter
    if notifyType == "None" or notifyType == "deleted":
        planner_addEvent()
        sleep(1)
    elif notifyType == "added":
        planner_delEvent(id)
        sleep(1)

    if((errno != 0) or (counter >= LOOP_TO_BE_RUN)):
        xmpp_stop(xmpp_server, xmpp_node)
        e.set()
        e.clear()
    counter += 1

def test_infinite_planner_book_del_notification():
    global xmpp_jid, xmpp_pass, errno, LOOP_TO_BE_RUN
    LOOP_TO_BE_RUN = 5000
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    e.wait()
    assert errno == 0, "Booking Failed"

