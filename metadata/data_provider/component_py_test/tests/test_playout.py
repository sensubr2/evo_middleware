import pytest
import requests
import json
from utils import *
from conftest import ref_version, file_dir
#from pprint import pprint
import time
#from random import randrange
import urllib
from device_utils import *
from playback_utils import *
from library_utils import *
from channel_utils import *
from content_utils import *
from conftest import elk_endpoint
import os


__author__ = 'vindani'

"""
    Precondition:
      This script requires recorded contents of more than 5 mins,
      PDL contents more than 5 mins duration (Control_word_30_11, COntrol_word_30),
      Channel with CA error,
      recorded content having multiple audiotracks & texttracks to be already present in the STB
      If channel with CA error is not available,  
    Test tune to live
    Test playback of recording
    Test playback of recording by setting various positions
    Test playback & position after pause state
    Test error code for wrong signature
    Test error code for wrong method
    Test error code for wrong payload
    Test to validate schema
    Validate the volumeState on live channel
    Validate playerState on live
    Validte playoutInstanstance on live
    Validate id and links on live
    Validate error code & message when tuned to blocked channel
    Validate playerState after starting recording playback
    Validate contentInstance after starting recording playback
    Validate playbackSpeed during trickmodes
    Validate playerState during pause state of recording playback
    Validate playerState during RB playback
    Validate contentInstance during RB playback
"""


def setup_module():
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global device_Id, url, volume_url, playerposition_url, playerspeed_url, playerposition_url, speed
    global payloads_recordings, channels, payloads_channels, recording, PDLs, payloads_PDL, recording_with_texttrack
    speed = [
            '30',
            '30',
            '-30',
            '16',
            '8',
            '4',
            '2',
            '1/4',
            '1/2',
            '1/10',
            '30',
            '-16',
            '-8',
            '-4',
            '-2',
            '-1/10',
            '-1/4',
            '-1/2'
            ]
    device_Id = get_STB_deviceId()
    if device_Id == None:
        return False
    url = make_playout_url(device_Id)
    volume_url = url + "/" + "volume"
    playerposition_url = make_playerposition_url(device_Id)
    playerspeed_url = make_playerspeed_url(device_Id)
    payloads_recordings = get_payload_recordings_with_duration("0:5:0")
    if len(payloads_recordings) == 0:
        return False
    recording_with_texttrack = get_recordings_with_texttrack(
        "0:5:0", "dvb://ac.1.1")
    if recording_with_texttrack == None:
        return False
    print "recording_with_texttrack:", recording_with_texttrack
    channels = ref_get_channels()
    payloads_channels = get_payload_channels(len(channels), channels)
    if len(payloads_channels) == 0:
        return False
    recording = payloads_recordings[0]
    #PDLs = get_PDLs_duration("0:5:0")
    #payloads_PDL = get_payload_PDLs_with_duration("0:5:0")

    response = ref_rcu_press_key("0xE002")
    assert response.status_code == 200
    time.sleep(0.5)
    response = ref_rcu_release_key("0xE002")
    assert response.status_code == 200
    time.sleep(0.5)

    epstruct = {}
    epstruct['endpoint'] = 'devices_deviceId_playout_displaysurface'
    epstruct['method'] = ['put', 'get']
    epstruct['queryParameters'] = []
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..."
    body = {"id": json.loads(payloads_channels[0])["id"]}
    
    response = call_ref_url('put', url, body)
    
    assert response.status_code == 200
    time.sleep(2)

###############################   Preconditions for test execution   #######################


@pytest.fixture(scope="class")
def live_CA_error():
    """
     Tune to service which has CA error
    """
    body = {"id": "dvb://ac.2.66"}
    response = call_ref_url('put',url, body)
    
    assert response.status_code == 200
    time.sleep(3)


@pytest.fixture(scope="class")
def live_valid_channel():
    """
        Tune to valid available service
    """
    body = {"id": 'dvb://ac.1.1'}
    
    response = call_ref_url('put', url, body)
    assert response.status_code == 200
    time.sleep(2)


@pytest.fixture(scope="class")
def playback_rec():
    """
        Launches recording playback having content more than 5 minutes and contains texttracks, audiotracks. 
    """
    body = {"id": json.loads(recording_with_texttrack)["id"]}
    response = call_ref_url('put', url, body)
    assert response.status_code == 200
    time.sleep(1)

@pytest.mark.PDL
@pytest.fixture(scope="class")
def playback_PDL():
    """
        Launch PDL playback
    """
    response = call_ref_url('put', url, payloads_PDL[0])
    assert response.status_code == 200
    parsedJson = json.loads(payloads_PDL[0])
    global playback_rec_duration_in_sec
    playback_rec_duration_in_sec = parsedJson["duration"]
    time.sleep(1)


@pytest.fixture(scope="class")
def playback_rec_pause():
    """
       Pause during recording playback
    """
    body = {"id": json.loads(recording)["id"]}
    response = call_ref_url('put',url, body)
    
    assert response.status_code == 200
    time.sleep(1)
    body = {"playbackSpeed": '0'}
    response = call_ref_url('put', playerspeed_url,body)
    assert response.status_code == 200
    time.sleep(5)


@pytest.fixture(scope="class")
def playback_RB():
    """
       Tune to live channel & pause to start review buffer
    """
    body = {"id": json.loads(payloads_channels[0])["id"]}
    response = call_ref_url('put', url, body)
    assert response.status_code == 200
    
    time.sleep(15)
    body = {"playbackSpeed": '0'}
    response = call_ref_url('put',playerspeed_url,body)
    assert response.status_code == 200
    
    time.sleep(5)
    body = {"playbackSpeed": '1'}
    response = call_ref_url('put',playerspeed_url,body)
    assert response.status_code == 200
    time.sleep(2)

#################################################################################################

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
class Test_playout_put:
    
    def test_playout_live(self):
        """
            test tune to live
        """
        body = {"id": json.loads(payloads_channels[0])["id"]}
        response = call_ref_url('put',url, body)
        
        assert response.status_code == 200
        time.sleep(2)
   
    def test_playout_rec_playback(self):
        """
            Test playback of recording
        """
        body = {"id": json.loads(recording)["id"], "position": 30}
        print "body:", body
        response = call_ref_url('put',url, body)
        
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url('get',playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] > 30
        body = {"id": json.loads(recording)["id"]}
        response = call_ref_url('put',url, body)
        assert response.status_code == 200
        
        time.sleep(2)
        response = call_ref_url('get',playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] > 0
        
    def test_playout_rec_playback_position(self):
        """
            Test playback of recording by setting position to
            1.positive value
            2.negative value
            3.position beyond end of file(beyondduration of recording)
        """
        body = {"id": json.loads(recording)["id"], "position": 15}
        response = call_ref_url('put',url, body)
        
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url('get',playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= 15
        body = {"id": json.loads(recording)["id"], "position": 0}
        response = call_ref_url('put',url, body)
        assert response.status_code == 200
        time.sleep(1)
        response = call_ref_url('get',playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= 0
        
        time.sleep(1)
        
    def test_playout_rec_playback_pause_position(self):
        """
            Test playback & position after pause state
        """
        body = {"playbackSpeed": '0'}
        response = call_ref_url('put', playerspeed_url,body)
        
        assert response.status_code == 200
        time.sleep(2)
        
        body = {"id": json.loads(recording)["id"], "position": 40}
        
        response = call_ref_url('put',url, body)
        assert response.status_code == 200
        time.sleep(2)
        
        body = {"playbackSpeed": '1'}
        response = call_ref_url('put',playerspeed_url,body)
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url('get',playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= 40

    def test_playout_wrong_signature(self):
        """
            Test error code for wrong signature
        """
        wrong_url = url + "123"
        body = {"id": json.loads(recording)["id"]}
        response = call_ref_url('put',wrong_url, body)
        assert response.status_code == 404
        time.sleep(1)
        response = call_ref_url('get',wrong_url)
        assert response.status_code == 404
        time.sleep(1)
        wrong_url1 = make_devices_url() + "/" + str(device_Id) + "/playout/XYZ"
        body = {"id": json.loads(recording)["id"], "position": 15}
        response = call_ref_url('put',wrong_url1, body)
        assert response.status_code == 404
        time.sleep(1)
        response = call_ref_url('get',wrong_url1)
        assert response.status_code == 404
        time.sleep(1)
        wrong_url2 = make_devices_url() + "/" + "123" + "/playout/XYZ"
        body = {"id": json.loads(recording)["id"], "position": 15}
        response = call_ref_url('put',wrong_url2, body )
        assert response.status_code == 404
        time.sleep(1)
        response = call_ref_url('get',wrong_url2)
        assert response.status_code == 404
        time.sleep(1)
        wrong_url3 = make_devices_url() + "/" + "/playout/XYZ"
        body = {"id": json.loads(recording)["id"], "position": 15}
        response = call_ref_url('put', wrong_url3, body)
        assert response.status_code == 400
        time.sleep(1)
        response = call_ref_url('get',wrong_url3)
        assert response.status_code == 400
        time.sleep(1)

    def test_playout_wrong_method(self):
        """
            Test error code for wrong method
        """
        body = {"id": json.loads(payloads_channels[2])["id"]}
        response = call_ref_url('post', url, body)
        assert response.status_code == 405
        time.sleep(1)
        response = call_ref_url('delete', url)
        assert response.status_code == 405
        time.sleep(1)

    def test_playout_wrong_payload(self):
        """
            Test error code for wrong payload
        """
        body = {"id": json.loads(payloads_channels[0])["id"], "position": 15}
        response = call_ref_url('put',url, body)
        assert response.status_code == 403
        time.sleep(1)
        body = {"id": json.loads(recording)["id"], "positionXYZ": 15}
        response = call_ref_url('put',url, body)
        assert response.status_code == 200
        time.sleep(1)
        body = {"id": 20, "position": 15}
        response = call_ref_url('put', url,body)
        assert response.status_code == 400
        time.sleep(1)
        body = {"id": "PEL:PVR://0", "position": 15}
        response = call_ref_url('put',url,body)
        assert response.status_code == 400
        time.sleep(1)
        body = {"id": "dvb://xyz"}
        response = call_ref_url('put', url, body)
        assert response.status_code == 400
        time.sleep(1)
        duration_rec = json.loads(recording)["duration"]
        print "duration_rec_2:", duration_rec
        
        body = {"id": json.loads(recording)["id"], "position": duration_rec + 500}
        response = call_ref_url('put',url, body)
        assert response.status_code == 400
        time.sleep(1)

        body = {"id": json.loads(recording)["id"], "position": -5}
        response = call_ref_url('put',url, body)
        assert response.status_code == 400
        time.sleep(1)

        data = get_schedule_from_cmdc(['dvb://ac.1.1'], 12)
        contentInstanceId = data[data.keys()[0]][15]
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        booking_response = call_ref_url('post',make_booking_url(), body)
        assert booking_response.status_code == 201
        booking_id = booking_response.json()['id']
        response = call_ref_url('put',url, booking_response.json()['id'])
        assert response.status_code == 400
        time.sleep(1)
        response = call_ref_url('delete', make_delete_url(booking_id))
        assert response.status_code == 200

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
@pytest.mark.usefixtures('live_valid_channel')
class Test_playout_live:

    @pytest.mark.sanity
    def test_playout_schema(self):
        """
            Test to validate schema
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert validate_json_draft4(
            get_schema_path("playout.json"), response.json())

    @pytest.mark.sanity
    def test_playout_live_volume(self):
        """
           Validate the volumeState on live channel
        """
        volume = [{'mute': False, 'volumeLevel': 100}, {'mute': False, 'volumeLevel': 0}, {
            'mute': True, 'volumeLevel': 40}, {'mute': False, 'volumeLevel': 40}]
        response = call_ref_url('get',url)
        assert response.status_code == 200
        response_volume = call_ref_url('get',volume_url)
        assert response_volume.status_code == 200
        assert response.json()['volumeState'][
            'mute'] == response_volume.json()['mute']
        assert response.json()['volumeState'][
            'volumeLevel'] == response_volume.json()['volumeLevel']
        for i in range(len(volume)):
            response_volume = call_ref_url('put',volume_url, volume[i])
            assert response_volume.status_code == 200
            time.sleep(1)
            response = call_ref_url('get',url)
            assert response.status_code == 200
            assert response.json()['volumeState'][
                'volumeLevel'] == volume[i]['volumeLevel']
            assert response.json()['volumeState'][
                'mute'] == volume[i]['mute']

    def test_playout_live_playerState(self):
        """
            Validate playerState on live
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert response.json()['playerState']['itemType'] == "LINEARTV"
        assert response.json()['playerState']['position'] == 0
        assert response.json()['playerState']['playbackSpeed'] == '1'
        assert response.json()['playerState']['playbackState'] == "PLAYING"
        for obj in response.json()['playerState']['audioTracks']:
            assert obj['id'] is not None
            kind_audio = ["main", "alternative"]
            assert obj['kind'] in kind_audio
            assert obj['label'] is not None
            assert obj['language'] is not None
            assert isinstance(obj['enabled'], int)
            audiotype = ["dolby", "dolby-plus", "mpeg", "aac", "he-aac"]
            assert obj['audioType'] in audiotype

        for obj in response.json()['playerState']['textTracks']:
            assert obj['id'] is not None
            kind_text = [
                "subtitles",
                "captions",
                "descriptions",
                "chapters",
                "metadata"]
            assert obj['kind'] in kind_text
            assert obj['label'] is not None
            assert obj['language'] is not None
            readinessState = [
                "NOT LOADED",
                "LOADING",
                "LOADED",
                "FAILED TO LOAD"]
            assert obj['readinessState'] in readinessState
            mode = ["DISABLED", "HIDDEN", "SHOWING"]
            assert obj['mode'] in mode

    def test_playout_live_instance(self):
        """
            Validte playoutInstanstance on live
        """
        channel = json.loads(payloads_channels[0])["id"]
        data = get_schedule_from_cmdc([channel], 0)
        contentInstanceId = data[channel][0]
        response_contentinstance = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
        assert response_contentinstance.status_code == 200
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert response.json()['playoutInstance'][
            'contentInstance'] == response_contentinstance.json()

    @pytest.mark.sanity
    def test_playout_live_id(self):
        """
           Validate id on live
        """
        channel = json.loads(payloads_channels[0])["id"]
        data = get_schedule_from_cmdc([channel], 0)
        contentInstanceId = data[channel][0]
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert response.json()['id'] == contentInstanceId

    def test_playout_live_links(self):
        """
           Validate links on live
        """
        channel = json.loads(payloads_channels[0])["id"]
        data = get_schedule_from_cmdc([channel], 0)
        contentInstanceId = data[channel][0]
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert response.json()['_links']['contentInstance'][
            'href'] == "/contentInstances/" + urllib.quote_plus(contentInstanceId)

    def test_playout_live_channelObject(self):
        """
                Test to validate schema
        """

        response = call_ref_url('get',url)
        assert response.status_code == 200

        # assert mandatory channel object parameters against service DB
        assert response.json()['playoutInstance']['contentInstance']['channel'][
            'id'] is not None, "ERROR: channel id is not available"
        channel_object = get_channel_info(response.json()['playoutInstance'][
            'contentInstance']["channel"]["id"])
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['id'] == channel_object['id']
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['name'] is not None
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['name'] == channel_object['name']
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['logicalChannelNumber'] is not None
        assert response.json()['playoutInstance']['contentInstance']['channel'][
            'logicalChannelNumber'] == channel_object['logicalChannelNumber']
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['_links']['self'] is not None
        assert response.json()['playoutInstance']['contentInstance']['channel']['_links'][
            'self']['href'] == '/channels/' + urllib.quote_plus(response.json()['playoutInstance']['contentInstance']['channel']['id'])
        # assert response.json()["channel"]["_links"]["self"]["href"] == channel_object["_links"]["self"]["href"]
        assert response.json()['playoutInstance']['contentInstance']['channel']['_links'][
            "self"]["method"] == channel_object["_links"]["self"]["method"] == "GET"

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
@pytest.mark.usefixtures('live_CA_error')
class Test_playout_live_error_playerState:

    def no_test_playout_live_error(self):
        """
            Validate error code & message when tuned to blocked channel
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert response.json()['playerState']['error']['code'] is not None
        assert response.json()['playerState']['error']['message'] is not None
        
        body = {"id": json.loads(payloads_channels[0])["id"]}
        response = call_ref_url('put', url, body)
        assert response.status_code == 200
        time.sleep(1)

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
@pytest.mark.usefixtures('playback_rec')
class Test_playout_playback_rec:

    @pytest.mark.sanity
    def test_playout_rec_playback_playerState(self):
        """
            This test needs recorded content of more than 5 mins duration with texttracks and audiotracks to be already present in the STB
            Validate playerState after starting recording playback
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200
        response_position = call_ref_url('get',playerposition_url)
        assert response_position.status_code == 200
        assert response.json()['playerState']['itemType'] == "RECORDING"
        assert response.json()['playerState'][
            'position'] <= response_position.json()['position']
        assert response.json()['playerState']['playbackSpeed'] == '1'
        assert response.json()['playerState']['playbackState'] == "PLAYING"
        for obj in response.json()['playerState']['audioTracks']:
            assert obj['id'] is not None
            kind_audio = ["main", "alternative"]
            assert obj['kind'] in kind_audio
            assert obj['label'] is not None
            assert obj['language'] is not None
            assert isinstance(obj['enabled'], int)
            audiotype = ["dolby", "dolby-plus", "mpeg", "aac", "he-aac"]
            assert obj['audioType'] in audiotype

        for obj in response.json()['playerState']['textTracks']:
            assert obj['id'] is not None
            kind_text = [
                "subtitles",
                "captions",
                "descriptions",
                "chapters",
                "metadata"]
            assert obj['kind'] in kind_text
            assert obj['label'] is not None
            assert obj['language'] is not None
            readinessState = [
                "NOT LOADED",
                "LOADING",
                "LOADED",
                "FAILED TO LOAD"]
            assert obj['readinessState'] in readinessState
            mode = ["DISABLED", "HIDDEN", "SHOWING"]
            assert obj['mode'] in mode

    def test_playout_rec_playback_instance(self):
        """
            Validate contentInstance after starting recording playback
        """
        contentInstanceId = json.loads(recording_with_texttrack)["id"]
        response_contentinstance = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
        assert response_contentinstance.status_code == 200
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert response.json()['playoutInstance'][
            'contentInstance'] == response_contentinstance.json()

    def test_playout_rec_playback_trickmode_playing(self):
        """
            Validate playbackSpeed during trickmodes
        """
        
        for i in range(len(speed)):
            body = {"playbackSpeed": speed[i]}
            response_speed = call_ref_url('put',playerspeed_url, body)
            assert response_speed.status_code == 200
            time.sleep(1)
            response = call_ref_url('get',url)
            assert response.status_code == 200
            assert response.json()['playerState']['itemType'] == "RECORDING"
            response_position = call_ref_url('get',playerposition_url)
            assert response.status_code == 200
            assert response.json()['playerState']['playbackSpeed'] == speed[i]
            assert response.json()['playerState']['playbackState'] == "PLAYING"
        time.sleep(1)

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
@pytest.mark.usefixtures('playback_rec_pause')
class Test_playout_playback_rec_pause:

    def test_playout_rec_playback_playerState_pause(self):
        """
            Validate playerState during pause state of recording playback
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert response.json()['playerState']['itemType'] == "RECORDING"
        response_position = call_ref_url('get',playerposition_url)
        assert response.status_code == 200
        assert response.json()['playerState'][
            'position'] == response_position.json()['position']
        assert response.json()['playerState']['playbackSpeed'] == '0'
        assert response.json()['playerState']['playbackState'] == "PAUSED"
        body = {"playbackSpeed": '1'}
        response = call_ref_url('put',playerspeed_url,body)
        assert response.status_code == 200
        time.sleep(1)

@pytest.mark.PDL
@pytest.mark.usefixtures('playback_PDL')
class Test_playout_playback_pdl:

    def test_playout_pdl_playback_playerState(self):
        """
            This test needs downloaded PDL content of more than 5 mins duration with texttracks and audiotracks to be already present in the STB
            Validate playerState after starting recording playback
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200
        response_position = call_ref_url('get',playerposition_url)
        assert response_position.status_code == 200
        assert response.json()['playerState']['itemType'] == "DOWNLOADEDVOD"
        assert response.json()['playerState'][
            'position'] <= response_position.json()['position']
        assert response.json()['playerState']['playbackSpeed'] == '1'
        assert response.json()['playerState']['playbackState'] == "PLAYING"
        for obj in response.json()['playerState']['audioTracks']:
            assert obj['id'] is not None
            kind_audio = ["main", "alternative"]
            assert obj['kind'] in kind_audio
            assert obj['label'] is not None
            assert obj['language'] is not None
            assert isinstance(obj['enabled'], int)
            audiotype = ["dolby", "dolby-plus", "mpeg", "aac", "he-aac"]
            assert obj['audioType'] in audiotype

        for obj in response.json()['playerState']['textTracks']:
            assert obj['id'] is not None
            kind_text = [
                "subtitles",
                "captions",
                "descriptions",
                "chapters",
                "metadata"]
            assert obj['kind'] in kind_text
            assert obj['label'] is not None
            assert obj['language'] is not None
            readinessState = [
                "NOT LOADED",
                "LOADING",
                "LOADED",
                "FAILED TO LOAD"]
            assert obj['readinessState'] in readinessState
            mode = ["DISABLED", "HIDDEN", "SHOWING"]
            assert obj['mode'] in mode

    def test_playout_pdl_playback_instance(self):
        """
            Validate contentInstance after starting recording playback
        """
        contentInstanceId = json.loads(payloads_PDL[0])["id"]
        response_contentinstance = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
        assert response_contentinstance.status_code == 200
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert response.json()['playoutInstance'][
            'contentInstance'] == response_contentinstance.json()

    def test_playout_pdl_playback_trickmode_playing(self):
        """
            Validate playbackSpeed during trickmodes
        """
        for i in range(len(speed)):
            body = {"playbackSpeed": speed[i]}
            response_speed = call_ref_url('put',playerspeed_url, body)
            assert response_speed.status_code == 200
            time.sleep(1)
            response = call_ref_url('get',url)
            assert response.status_code == 200
            assert response.json()['playerState'][
                'itemType'] == "DOWNLOADEDVOD"
            response_position = call_ref_url('get',playerposition_url)
            assert response.status_code == 200
            assert response.json()['playerState']['playbackSpeed'] == speed[i]
            assert response.json()['playerState']['playbackState'] == "PLAYING"
        time.sleep(1)

    def test_playout_pdl_playback_channelObject(self):
        """
            Validate playerState after starting recording playback
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert "channel" not in response.json()['playoutInstance'][
            'contentInstance']

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
@pytest.mark.usefixtures('playback_RB')
class Test_playout_playback_RB:

    @pytest.mark.sanity
    def test_playout_playerState_RB(self):
        """
           This test needs RB depth to be enabled in PVR settings (Settings -> System Settings -> PVR -> Review Buffer Depth) in the STB
           Validate playerState during RB playback
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200
        response_position = call_ref_url('get',playerposition_url)
        assert response_position.status_code == 200
        assert response.json()['playerState']['itemType'] == "REVIEWBUFFER"
        assert response.json()['playerState'][
            'position'] <= response_position.json()['position']
        assert response.json()['playerState']['playbackSpeed'] == '1'
        assert response.json()['playerState']['playbackState'] == "PLAYING"
        for obj in response.json()['playerState']['audioTracks']:
            assert obj['id'] is not None
            kind_audio = ["main", "alternative"]
            assert obj['kind'] in kind_audio
            assert obj['label'] is not None
            assert obj['language'] is not None
            assert isinstance(obj['enabled'], int)
            audiotype = ["dolby", "dolby-plus", "mpeg", "aac", "he-aac"]
            assert obj['audioType'] in audiotype

    def test_playout_RB_instance(self):
        """
            Validate contentInstance during RB playback
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200
        contentInstanceId = response.json()['playoutInstance'][
            'contentInstance']['id']
        response_contentinstance = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
        assert response_contentinstance.status_code == 200
        response = call_ref_url('get',url)
        assert response.status_code == 200
        assert response.json()['playoutInstance'][
            'contentInstance'] == response_contentinstance.json()

    def test_playout_playerState_RB_channelObject(self):
        """
        Validate playerState during RB playback
        """
        response = call_ref_url('get',url)
        assert response.status_code == 200

        # assert mandatory channel object parameters against service DB
        assert response.json()['playoutInstance']['contentInstance']['channel'][
            'id'] is not None, "ERROR: channel id is not available"
        channel_object = get_channel_info(response.json()['playoutInstance'][
            'contentInstance']["channel"]["id"])
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['id'] == channel_object['id']
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['name'] is not None
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['name'] == channel_object['name']
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['logicalChannelNumber'] is not None
        assert response.json()['playoutInstance']['contentInstance']['channel'][
            'logicalChannelNumber'] == channel_object['logicalChannelNumber']
        assert response.json()['playoutInstance']['contentInstance'][
            'channel']['_links']['self'] is not None
        assert response.json()['playoutInstance']['contentInstance']['channel']['_links'][
            'self']['href'] == '/channels/' + urllib.quote_plus(response.json()['playoutInstance']['contentInstance']['channel']['id'])
        assert response.json()['playoutInstance']['contentInstance']['channel']['_links'][
            "self"]["method"] == channel_object["_links"]["self"]["method"] == "GET"

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
class Test_playout_live_onNoEventInfoService:
    """
    1. To validate schema for playout in live on service without event info
    2. To validate channel object mandatory parameters in live on service without event info
    3. To validate no content instance info on service without event info in live
    """
    def setup_class(self):
        body = {"id": 'dvb://ac.2.38f'}
        response = call_ref_url('put', url, body)
        assert response.status_code == 200
        sleep(2)
        
    def test_playout_live_noEventInfo_schemaValidation(self):
        """
        Test to validate playout schema when no event info is available
        """
        #get playout main
        response = call_ref_url('get',url)
        assert response.status_code == 200
        
        assert validate_json_draft4(
            get_schema_path("playout.json"), response.json())
               
    def test_playout_live_noEventInfo_channelObject_mandatoryParameters(self):
        """
        Test to validate channel object mandatory parameters
        """
        #get playout main
        response = call_ref_url('get',url)
        assert response.status_code == 200
            
        assert response.json()['playoutInstance']['channel'] is not None
        
        # assert mandatory parameters against service DB
        assert response.json()['playoutInstance']['channel']['id'] is not None

        channel_object = get_channel_info(response.json()['playoutInstance']['channel']['id'])
        assert response.json()['playoutInstance']['channel']['id'] == channel_object['id']
        assert response.json()['playoutInstance']['channel']['name'] is not None
        assert response.json()['playoutInstance']['channel']['name'] == channel_object['name']
        assert response.json()['playoutInstance']['channel']['logicalChannelNumber'] is not None
        assert response.json()['playoutInstance']['channel']['logicalChannelNumber'] == channel_object[
            'logicalChannelNumber']
        assert response.json()['playoutInstance']['channel']['_links']['self'] is not None
        assert response.json()['playoutInstance']['channel']['_links']['self'][
            'href'] == '/channels/' + urllib.quote_plus(response.json()['id'])
        assert response.json()['playoutInstance']['channel']['_links']["self"]["method"] == channel_object[
            "_links"]["self"]["method"] == "GET"
        
    def test_playout_live_noContentInstance_whenNoEventInfo(self):
        """
        Test to check playout response should not contain content instance for service without event info
        """    
        #get playout main
        response = call_ref_url('get',url)
        assert response.status_code == 200
        
        #assert contentInstance is not present in response
        assert 'contentInstance' not in response.json()['playoutInstance']
    
    def test_playout_live_id_channelLink_whenNoEventInfo(self):
        """
        Test to check playout response should contain channel id and channel links for service without event info
        """
        # get playout main
        response = call_ref_url('get',url)
        assert response.status_code == 200

        assert response.json()['id'] == response.json()[
        'playoutInstance']['channel']['id']
        assert response.json()['_links']['channel'][
        'href'] == '/channels/' + urllib.quote_plus(response.json()['id'])
        assert response.json()['_links']["channel"]["method"] == "GET"    
        
@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
class Test_playout_RB_onNoEventInfoService:
    """
    1. To validate schema for playout in RB on service without event info
    2. To validate channel object mandatory parameters in RB on service without event info
    3. To validate no content instance info on service without event info in RB
    """
    def setup_class(self):
        body = {"id": 'dvb://ac.2.38f'} 
        response = call_ref_url('put',url, body)
        
        assert response.status_code == 200
        #Enabling RB    
        time.sleep(15)
        body = {"playbackSpeed": '0'}
        response = call_ref_url('put', playerspeed_url, body)

        assert response.status_code == 200
        time.sleep(5)
        
        body = {"playbackSpeed": '1'}
        response = call_ref_url('put', playerspeed_url,body)

        assert response.status_code == 200
        time.sleep(2)

    def test_playout_RB_noEventInfo_schemaValidation(self):
        """
        Test to validate playout schema when no event info is available
        """
        #get playout main
        response = call_ref_url('get',url)
        assert response.status_code == 200
        
        assert validate_json_draft4(
            get_schema_path("playout.json"), response.json())
        
    def test_playout_RB_noEventInfo_channelObject_mandatoryParameters(self):
        """
        Test to validate channel object mandatory parameters
        """
        #get playout main
        response = call_ref_url('get',url)
        assert response.status_code == 200
        
        assert response.json()['playoutInstance']['channel'] is not None
        
        # assert mandatory parameters against service DB
        assert response.json()['playoutInstance']['channel']['id'] is not None

        channel_object = get_channel_info(response.json()['playoutInstance']['channel']['id'])
        assert response.json()['playoutInstance']['channel']['id'] == channel_object['id']
        assert response.json()['playoutInstance']['channel']['name'] is not None
        assert response.json()['playoutInstance']['channel']['name'] == channel_object['name']
        assert response.json()['playoutInstance']['channel']['logicalChannelNumber'] is not None
        assert response.json()['playoutInstance']['channel']['logicalChannelNumber'] == channel_object[
            'logicalChannelNumber']
        assert response.json()['playoutInstance']['channel']['_links']['self'] is not None
        assert response.json()['playoutInstance']['channel']['_links']['self'][
            'href'] == '/channels/' + urllib.quote_plus(response.json()['id'])
        assert response.json()['playoutInstance']['channel']['_links']["self"]["method"] == channel_object[
            "_links"]["self"]["method"] == "GET"
    
    def test_playout_RB_noContentInstance_whenNoEventInfo(self):
        """
        Test to check playout response should not contain content instance for service without event info
        """
        #get playout main
        response = call_ref_url('get',url)
        assert response.status_code == 200
        
        #assert contentInstance is not present in response
        assert 'contentInstance' not in response.json()['playoutInstance']

    def test_playout_RB_id_channelLink_whenNoEventInfo(self):
        """
        Test to check playout response should contain channel id and channel links for service without event info
        """
        # get playout main
        response = call_ref_url('get',url)
        assert response.status_code == 200

        assert response.json()['id'] == response.json()[
        'playoutInstance']['channel']['id']
        assert response.json()['_links']['channel'][
        'href'] == '/channels/' + urllib.quote_plus(response.json()['id'])
        assert response.json()['_links']["channel"]["method"] == "GET"   

           
