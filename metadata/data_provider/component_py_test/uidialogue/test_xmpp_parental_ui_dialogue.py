import signal
import threading
from utils import *
from xmpp_utils import *
from device_utils import *
from playback_utils import *
from library_utils import *

# Required for synchronize the event notificaiton and the python test
e = threading.Event()

errno = 0

def setup_module(module):
	global xmpp_jid,xmpp_pass,clean_up,playout_url,valid_key_pin,channel_id
	global device_Id,Usercredentials,xmpp_server,xmpp_node,jsonresponse
	device_Id = get_STB_deviceId()
	playout_url = make_playout_url(device_Id)
	Usercredentials = get_xmpp_user_credentials()
	xmpp_jid = Usercredentials[0]
	xmpp_pass = Usercredentials[1]
	channel_id = ["dvb://002C.000C.0067", "dvb://002C.0017.0036","dvb://002C.000C.0066"]
	valid_key_pin = ["E300","E300","E300","E300"]
	clean_up=False

def teardown_module(module):
	payload = '{"id": "' + channel_id[2] + '"}'
	response = call_ref_url_without_json_dump("put", playout_url, payload)
	assert response.status_code == 200
	time.sleep(2)
	if(errno != 0):
		exit_testcase(1)
	else:
		exit_testcase(0)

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
        xmpp_node = get_xmpp_pubsub_node_name("playout")
        xmpp_subscribe(xmpp_server, xmpp_node)
        handle_next_state()
    except:
        print "\n Something went wrong while XMPP Login"
        exit_testcase(1)

def handle_pubsub_msg(msg):
	global errno
	if msg:
		jsonresponse = parsingXML_toJson(msg)
		# Assert for the response against the schema
		if(validate_json_draft4(get_schema_path("playoutNotification_uidialogue.json"), jsonresponse) == False):
			errno = 5
			handle_next_state()
		validate_notification(jsonresponse)
		handle_next_state()
		msg = ""
	else:
		print "message is empty."
		handle_next_state()

def validate_notification(jsonresp):
	global clean_up
	if (jsonresp['eventType'] == "DialogueDisplayed"):
		print jsonresp
		print "validating DialogueDisplayed json response"
	if (jsonresp["inputRequired"]["message"] == "This program is blocked by parental control (201) Please enter your PIN "):
		print "Validated message"
	if (jsonresp["inputRequired"]["type"] == "NUMBERENTRY"):
		print "Validated type"
		clean_up = True

def handle_next_state():
	global scenario, errno
	print "\n Handle state ",scenario, "Error ", errno
	if scenario == 0:
		tune_parental_service(channel_id[0])
		scenario = 1
	elif scenario == 1:
		tune_after_exiting_standby()
		scenario = 2
	elif scenario == 2:
		parental_ui_dialogue_on_playback()
		scenario = 3
	elif scenario == 3:
		tune_parental_service(channel_id[2])
		if (scenario == 3 or errno != 0):
			if(errno != 0):
				exit_testcase(1)
			else:
				exit_testcase(0)


def parental_ui_dialogue_on_playback():
	print "parental_ui_dialogue_on_playback"
	global valid_key_pin
	time.sleep(1)
	get_recordings = make_booking_filter_url("bookingType=event")
	response = call_ref_url("get",get_recordings)
	json_data = response.json()
	payload = '{"id": "'+ json_data["content"][0]["id"] +'"}'
	response = call_ref_url_without_json_dump("put", playout_url, payload)
	assert response.status_code == 200
	time.sleep(1)

def tune_after_exiting_standby():
	print "tune_after_exiting_standby "
	valid_key_standby = ["E000","E000"]
	for key in valid_key_standby:
		response = ref_rcu_press_key(key)
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key(key)
		assert response.status_code == 200
		time.sleep(0.5)
	payload = '{"id": "' + channel_id[1] + '"}'
	response = call_ref_url_without_json_dump("put", playout_url, payload)
	assert response.status_code == 200
	time.sleep(1)

def tune_parental_service(chan_id):
	print "tune_parental_service "
	time.sleep(0.5)
	payload = '{"id": "' + chan_id + '"}'
	response = call_ref_url_without_json_dump("put", playout_url, payload)
	assert response.status_code == 200
	time.sleep(2)

def test_parental_ui_dialogue():
    global xmpp_jid, xmpp_pass, errno, scenario
    scenario = 0
	#logging.basicConfig(level=logging.DEBUG, format='%(levelname)-8s %(message)s')
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0, "Error Occured"

