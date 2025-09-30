import logging
import signal
import threading
import pytest
# import requests
import json
import time

from utils import *
from conftest import ref_version, file_dir
from xmpp_utils import *
from playback_utils import *
from device_utils import *
from content_utils import *
from library_utils import *



# Required for synchronize the event notificaiton and the python test
e = threading.Event()

errno = 0

def setup_module(module):
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global xmpp_jid, xmpp_pass, payloads_recordings, playerposition_url, playerspeed_url, url
    time.sleep(0.5)
    device_id = get_STB_deviceId()
    payloads_recordings = get_payload_recordings_with_duration("0:2:0")
    playerposition_url = make_playerposition_url(device_id)
    playerspeed_url = make_playerspeed_url(device_id)
    Usercredentials = get_xmpp_user_credentials()
    url= make_playout_url(device_id)
    xmpp_jid = Usercredentials[0]
    xmpp_pass = Usercredentials[1]



def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..."
    response = ref_rcu_press_key("0xE002")
    assert response.status_code == 200
    time.sleep(0.5)
    response = ref_rcu_release_key("0xE002")
    assert response.status_code == 200
    time.sleep(0.5)
    response = ref_rcu_press_key("0xE002")
    assert response.status_code == 200
    time.sleep(0.5)
    response = ref_rcu_release_key("0xE002")
    assert response.status_code == 200
    time.sleep(0.5)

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
    jsonresponse = parsingXML_toJson(msg)
    # Assert for the response against the schema
    if(validate_json_draft4(get_schema_path("playoutNotification.json"), jsonresponse) == False):
        errno = 5
        handle_next_state()
    validate_notification(jsonresponse)
    handle_next_state()

def validate_notification(jsonresp):
    global errno, playbackPos
    print "\n eventType ",jsonresp['eventType'], "playbackState ",jsonresp['playerState']['playbackState']
    if(jsonresp['eventType'] == "PlayerStateChanged" and jsonresp['playerState']['playbackState'] == "PAUSED"):
        print "\n Position ",jsonresp['playerState']['position']
        if(jsonresp['playerState']['position'] == 0):
            playbackPos = 2
            print "Playback position ", playbackPos
            try:
                print "\n beginOfFileReached", jsonresp['playerState']['beginOfFileReached']
                if(jsonresp['playerState']['beginOfFileReached']) != "true":
                    errno = 4 #Begininng of file reached is not marked as true
            except:
                #Don't do as No field in JSON response. Try next
                print ""
        else:
            playbackPos = 3
            try:
                print "\n endOfFileReached", jsonresp['playerState']['endOfFileReached']
                if(jsonresp['playerState']['endOfFileReached']) != "true":
                    errno = 4 #End of file reached is not marked as true
            except:
                #Don't do as No field in JSON response. Try next
                print ""


def handle_next_state():
    global playbackPos, errno
    print "\n Handle state ",playbackPos, "Error ", errno
    if playbackPos == 0:
        playback_rec()
        playback_BOF()
        playbackPos = 1
    elif playbackPos == 2:
        playback_EOF()
    elif (playbackPos == 3 or errno != 0):
        if(errno != 0):
            exit_testcase(1)
        else:
            exit_testcase(0)

def playback_rec():
    global payloads_recordings, playback_rec_duration_in_sec, url
    print "In playback_rec"
    response = call_ref_url_without_json_dump("put",url,payloads_recordings[0])
    if(response.status_code == 200):
        errno = 1 # There is no recording
    parsedJson = json.loads(payloads_recordings[0])
    playback_rec_duration_in_sec = parsedJson["duration"]
    time.sleep(1)

def playback_BOF():
    global playback_rec_duration_in_sec, playerposition_url, playerspeed_url, errno
    print "\n In playback_BOF"
    response = call_ref_url("get",playerposition_url)
    if(response.status_code != 200):
        errno = 2 # Getting player position failed
        return
    current_position = response.json()['position']
    body = {"playbackSpeed": '-30'}
    response = call_ref_url("put", playerspeed_url, body)
    
    if(response.status_code != 200):
        errno = 2 # Trick mode failed
        return
    time.sleep(4)
    time.sleep(current_position / 30)
   # print "\n Position ",jsonresp['playerState']['position']


def playback_EOF():
    global playback_rec_duration_in_sec, playerposition_url, playerspeed_url, errno
    body = {"playbackSpeed": '30'}
    response = call_ref_url("put",playerspeed_url,body)
    if(response.status_code != 200):
        errno = 3 # Playback failed
        return
    time.sleep(4)
    time.sleep(playback_rec_duration_in_sec/30 + 2)
    response = call_ref_url("get",playerspeed_url)
    if(response.status_code != 200):
        errno = 3 # Getting player speed failed
        print "\n Getting player speed failed"
        return
    if(response.json()['playbackSpeed'] != '0'):
        errno = 3 # Playback speed is not zero
        print "\n Getting player speed failed"

@pytest.mark.xmpp
@pytest.mark.sanity
def test_Recordplayback_BOF():
    """
      Test by setting the position to Beginning of file
    """
    global xmpp_jid, xmpp_pass, errno, playbackPos
    playbackPos = 0
	#logging.basicConfig(level=logging.DEBUG, format='%(levelname)-8s %(message)s')
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0, "Error Occured"

