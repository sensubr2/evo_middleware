import signal
import threading
from utils import *
from xmpp_utils import *
from device_utils import *
from playback_utils import *
from library_utils import *

e = threading.Event()
errno = 0

"""
	Tune to any service. Initiate rb playback.Try to enter into standby.
	Validate the ui dialogue data displayed as part of JSON response.
	Validate the playout notification schema.
"""

def setup_module(module):
	global xmpp_jid,xmpp_pass,playerspeed_url,clean_up
	global device_Id,Usercredentials,xmpp_server,xmpp_node,jsonresponse
	device_Id = get_STB_deviceId()
	playerspeed_url = make_playerspeed_url(device_Id)
	Usercredentials = get_xmpp_user_credentials()
	xmpp_jid = Usercredentials[0]
	xmpp_pass = Usercredentials[1]
	clean_up=False

def teardown_module(module):
	pass
	
def test_xmpp_standby_rb_playback():
	initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
	e.wait()
	assert errno == 0, "Error Occured"
	
def handle_post_login():
	try:
		xmpp_server = get_pubsub_id()
		xmpp_node = get_xmpp_pubsub_node_name("playout")
		xmpp_subscribe(xmpp_server, xmpp_node)
		handle_next_state()
	except:
		#Something went wrong while XMPP Login
		errno = 100; # God save me here
		xmpp_stop(xmpp_server, xmpp_node)
		e.set()
		e.clear()
		
def handle_pubsub_msg(msg):
	signal.alarm(0)
	jsonresponse = parsingXML_toJson(msg)
	print jsonresponse
	if (jsonresponse['eventType'] == "DialogueDisplayed"):
		validate_notification(jsonresponse)

	else:
		print "No inputRequired"
		errno = 1,"inputRequired field is missing"
		handle_next_state()
	if (jsonresponse['eventType'] == "DialogueDisplayed"):
		if(validate_json_draft4(get_schema_path("playoutNotification_uidialogue.json"), jsonresponse) == True):
			print "Schema validation is success"
			handle_next_state()
		else:
			print "Schema validation failed"
	
def handle_next_state():
	global xmpp_server,xmpp_node
	signal.alarm(40)
	if(clean_up == False):
		standby_rb_playback()
	else:
		response = ref_rcu_press_key("0xE001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("0xE001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_press_key("0xE000")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("0xE000")
		assert response.status_code == 200
		time.sleep(0.5)
		xmpp_stop(xmpp_server, xmpp_node)
		e.set()
		e.clear()

def standby_rb_playback():
	print "entered into standby_rb_playback"
	global channel_id,playout_url,playerspeed_url,tune_url,play_url
	time.sleep(0.5)
	channel_id = ["dvb://002C.000C.0066"]
	playout_url = make_playout_url(device_Id)
	playerspeed_url = make_playerspeed_url(device_Id)
	tune_url = make_playout_url(device_Id)
	payload = '{"id": "' + channel_id[0] + '"}'
	response = call_ref_url_without_json_dump("put", playout_url, payload)
	assert response.status_code == 200
	time.sleep(2)
	play_url = json.dumps({"playbackSpeed": '0'})
	response = call_ref_url_without_json_dump("put", playerspeed_url, play_url)
	assert response.status_code == 200
	time.sleep(5)
	speed_url = json.dumps({"playbackSpeed": '1'})
	response = call_ref_url_without_json_dump("put", playerspeed_url, speed_url)
	assert response.status_code == 200
	time.sleep(2)
	response = call_ref_url("get", tune_url)
	assert response.status_code == 200
	assert response.json()['playerState']['itemType'] == "REVIEWBUFFER"
	assert response.json()['playerState']['playbackState'] == "PLAYING"
	response = ref_rcu_press_key("E000")
	assert response.status_code == 200
	time.sleep(0.5)
	response = ref_rcu_release_key("E000")
	assert response.status_code == 200
	time.sleep(0.5)

def validate_notification(jsonresp):
	global clean_up
	if (jsonresp['eventType'] == "DialogueDisplayed"):
		print "validating DialogueDisplayed json response"
	if (jsonresp["inputRequired"]["message"] == "Do you want to go to standby ?"):
		print "Validated message"
	if (jsonresp["inputRequired"]["type"] == "ACTION"):
		print "Validated type"
	options = jsonresp["inputRequired"]["options"]
	if(options[0]["typeOfAction"] == "ACTION.CANCEL"):
		print "Cancel actiontype validated"
	if(options[0]["message"] == "Cancel"):
		print "Cancel message validated"
	if(options[1]["typeOfAction"] == "ACTION.STANDBY"):
		print "Standby action type validated"
	if(options[1]["message"] == "Standby"):
		print "Standby message validated"
	clean_up = True
