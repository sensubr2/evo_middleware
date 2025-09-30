import logging
import signal
import threading
from utils import *
from xmpp_utils import *
from playback_utils import *
from device_utils import get_STB_deviceId
from content_utils import *
from library_utils import *
from channel_utils import *


import json
import time

"""
precondition - already tuned to AV service
"""
XMPPteststate = "None"
errno = 0
# Required for synchronize the event notificaiton and the python test
e = threading.Event()

def setup_module(module):
    print "\n\n This is module level setup ..."
    global url, volume_url, box_volume, box_mutestate, xmpp_jid, xmpp_pass, payloads_live, payloads_rec
    url= make_playout_url(device_id)
    volume_url = url + "/" + "volume"
    #get volume status of box
    response = call_ref_url('get',volume_url)
    assert response.status_code == 200
    box_volume = response.json()['volumeLevel']
    box_mutestate = response.json()['mute']
    #set setup volume level
    body = {'mute': False, 'volumeLevel': 48}
    response = call_ref_url('put',volume_url, body)
    assert response.status_code == 200
    # get channel info
    channels = ref_get_channels()
    payloads_live = get_payload_channels(len(channels), channels)
    # get recordings info
    payloads_rec = get_payload_recordings_with_duration("0:5:0")
    #get the credentials
    Usercredentials = get_xmpp_user_credentials()
    xmpp_jid = Usercredentials[0]
    xmpp_pass = Usercredentials[1]

def teardown_module(module):
    print "\n\n This is module level teardown ..."
    global url, volume_url, box_volume, box_mutestate, payloads_live
    body = {'mute': box_mutestate, 'volumeLevel': box_volume}
    response = call_ref_url('put',volume_url, body)
    assert response.status_code == 200
    response = call_ref_url_without_json_dump('put',url, payloads_live[0])
    assert response.status_code == 200

def handle_post_login():
    global xmpp_server, xmpp_node
    xmpp_server = get_pubsub_id()
    xmpp_node = get_xmpp_pubsub_node_name("playout")
    xmpp_subscribe(xmpp_server, xmpp_node)
    handle_next_state()

def handle_next_state():
    global XMPPteststate, errno, url, volume_url, payloads_live, payloads_rec, xmpp_server, xmpp_node, volumeLevel, mute
    print "\n Handle state ",XMPPteststate, "Error ", errno
    if XMPPteststate == "LiveVolumeChange":
        print "state - LiveVolumeChange"
        volumeLevel = 52
        mute = False
        body = {'mute': mute, 'volumeLevel': volumeLevel}
        response = call_ref_url('put',volume_url, body)
        if response.status_code != 200:
		    errno = 3
    elif XMPPteststate == "LiveMuteStateChange":
        print "state - LiveMuteStateChange"
        volumeLevel = 52
        mute = True
        body = {'mute': mute, 'volumeLevel': volumeLevel}
        response = call_ref_url('put',volume_url, body)
        if response.status_code != 200:
		    errno = 3
    elif XMPPteststate == "PlayBackVolumeChange":
        print "state - PlayBackVolumeChange"
        volumeLevel = 56
        mute = False
        body = {'mute': mute, 'volumeLevel': volumeLevel}
        response = call_ref_url('put',volume_url, body)
        if response.status_code != 200:
		    errno = 3
    elif XMPPteststate == "PlayBackMuteStateChange":
        print "state - PlayBackMuteStateChange"
        volumeLevel = 56
        mute = True
        body = {'mute': mute, 'volumeLevel': volumeLevel}
        response = call_ref_url('put',volume_url, body)
        if response.status_code != 200:
		    errno = 3

    if (errno != 0):
        print "State - clean up on ereor"
        exit_testcase(1)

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
    print "\n got msg .......\n"
    jsonresponse = parsingXML_toJson_withBoolProp(msg)
    print jsonresponse
    print "\n Type of ", type(jsonresponse['volumeState']['mute'])
    validate_notification(jsonresponse)

def validate_notification(jsonresponse):
    global errno, volumeLevel, mute
    if (jsonresponse["eventType"] !=  "VolumeChanged" and jsonresponse["volumeState"]["volumeLevel"] != volumeLevel and jsonresponse["volumeState"]["mute"] != mute):
        errno = 2
    print jsonresponse["volumeState"]
    if (validate_json_draft4(get_schema_path("volumeState.json"), jsonresponse["volumeState"]) == False):
        errno = 2
    if (errno != 0):
        print "Error"
        exit_testcase(1)
    else:
        exit_testcase(0)

@pytest.mark.xmpp
@pytest.mark.sanity
def test_live_volume_change_notification():
    global XMPPteststate, xmpp_jid, xmpp_pass, errno, payloads_live
    errno = 0
    response = call_ref_url_without_json_dump('put',url, payloads_live[1])
    assert response.status_code == 200
    sleep(5)
    print "\n Live volume change notification validation ..."
    XMPPteststate = "LiveVolumeChange"
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0

@pytest.mark.xmpp
@pytest.mark.sanity
def test_live_mute_state_change_notification():
    global XMPPteststate, xmpp_jid, xmpp_pass, errno
    errno = 0
    print "\n Live mute state change notification validation ..."
    XMPPteststate = "LiveMuteStateChange"
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0

@pytest.mark.xmpp
def test_playback_volume_change_notification():
    global XMPPteststate, xmpp_jid, xmpp_pass, errno, payloads_rec
    errno = 0
    print "\n Playback volume change notification validation ..."
    XMPPteststate = "PlayBackVolumeChange"
    response = call_ref_url_without_json_dump('put',url, payloads_rec[0])
    assert response.status_code == 200
    sleep(5)
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0

@pytest.mark.xmpp
def test_playback_mute_state_change_notification():
    global XMPPteststate, xmpp_jid, xmpp_pass, xmpp_server, xmpp_node, errno
    errno = 0
    print "\n Playback mute state change notification validation ..."
    XMPPteststate = "PlayBackMuteStateChange"
    initiate_xmpp_login(xmpp_jid, xmpp_pass, handle_post_login, handle_pubsub_msg)
    set_wait_time(30,'login',timer_callback)
    e.wait()
    assert errno == 0
    e.clear()
