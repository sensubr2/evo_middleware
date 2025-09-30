import pytest
import json
from utils import *
from device_utils import *
from playback_utils import *
from library_utils import *
from channel_utils import *
from conftest import ref_version, file_dir
from pprint import pprint
import time
from random import randrange
from conftest import elk_endpoint
import os


__author__ = 'vindani'

"""
Precondition:
      This script requires recorded contents of more than 5 mins,
      PDL contents more than 5 mins duration (Control_word_30_11, COntrol_word_30),
      Channel with CA error
    Test to validate schema
    Test to validate default speed
    Set & get various trickmodes available for project (values from list speeds_supported)
    Set & get random value in range (-100 to 100)as speed
    Playback other recording while current playback is in 16 speed
    Check the volumelevel when playback is happening with trickmode
    playback other recording while current playback is in pause
    Tune to live channel when playback is happening with trickmode and set the speed as 4 after tuning to live.
    Test speed using wrong
    Test speed using wrong payload
    Test speed using the wrong method
"""


def setup_module():
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global device_Id, url, volume_url, playout_url, playerposition_url, playerspeed_url
    global payloads_recordings, channels, payloads_channels, PDLs, payloads_PDL, speeds_supported
    speeds_supported = [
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
            '0',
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
    #url = make_tune_services_url()
    playout_url = make_playout_url(device_Id)
    volume_url = playout_url + "/" + "volume"
    playerposition_url = make_playerposition_url(device_Id)
    playerspeed_url = make_playerspeed_url(device_Id)
    payloads_recordings = get_payload_recordings_with_duration("0:5:0")
    if len(payloads_recordings) == 0:
        return False
    channels = ref_get_channels()
    payloads_channels = get_payload_channels(len(channels), channels)
    if len(payloads_channels) == 0:
        return False
    #PDLs = get_PDLs_duration("0:5:0")
    #payloads_PDL = get_payload_PDLs_with_duration("0:5:0")
    goto_fullscreen()

    epstruct = {}
    epstruct['endpoint'] = 'devices_device_Id_playout_main_speed'
    epstruct['method'] = ['post', 'get']
    epstruct['queryParameters'] = []
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..."

###############################   Preconditions for test execution   #######################
@pytest.fixture(scope="class")
def playback_PDL():
    '''
        Description: Launches PDL playback
    '''
    response = call_ref_url_without_json_dump("put", playout_url, payloads_PDL[0])
    assert response.status_code == 200
    parsedJson = json.loads(payloads_PDL[0])
    global playback_PDL_duration_in_sec
    playback_PDL_duration_in_sec = parsedJson["duration"]
    time.sleep(1)


@pytest.fixture(scope="class")
def playback_rec():
    '''
        Description: Launches recording playback having content more than 4 minutes
    '''
    response = call_ref_url_without_json_dump("put", playout_url, payloads_recordings[0])
    assert response.status_code == 200
    parsedJson = json.loads(payloads_recordings[0])
    global playback_rec_duration_in_sec
    playback_rec_duration_in_sec = parsedJson["duration"]
    time.sleep(1)


@pytest.fixture(scope="class")
def playback_RB():
    '''
        Description: Launches RB playback
    '''
    response = call_ref_url_without_json_dump("put", playout_url, payloads_channels[0])
    assert response.status_code == 200
    time.sleep(60)

###########################################################################################

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
@pytest.mark.usefixtures('playback_rec')
class Test_Speed:

    @pytest.mark.sanity
    def test_playerspeed_schema(self):
        """
            Test to validate schema
        """
        time.sleep(1)
        response = call_ref_url("get", playerspeed_url)
        assert response.status_code == 200
        assert validate_json_draft4(get_schema_path('playerSpeed.json'),
                                    response.json())

    def test_playerspeed_default(self):
        """
            Test to validate default speed
        """
        global volume_normal
        response = call_ref_url("get", playerspeed_url)
        assert response.status_code == 200
        assert response.json()['playbackSpeed'] == '1'
        response = call_ref_url("get", volume_url)
        assert response.status_code == 200
        volume_normal = response.json()['volumeLevel']

    def test_playerspeed_BOF(self):
        """
            Test by setting the position to Beginning of file
        """
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        current_position = response.json()['position']
        body = {"playbackSpeed": '-30'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 200
        time.sleep(1)
        time.sleep(current_position / 30)
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] == 0

    def test_playerspeed_set_get(self):
        """
                Set & get various trickmodes available for project (values from list speeds_supported)
        """
        for i in range(len(speeds_supported)):
            set_get_speed(speeds_supported[i])
            

    @pytest.mark.sanity
    def test_playerspeed_play_rec(self):
        """
                Playback other recording while current playback is in 16 speed
        """
        set_get_speed('16')
        time.sleep(1)
        
        response = call_ref_url_without_json_dump("put", playout_url, payloads_recordings[0])   
        assert response.status_code == 200
        time.sleep(1)

    def test_playerspeed_volume(self):
        """
                Check the volumelevel when playback is happening with trickmode
        """
        set_get_speed('0')
        time.sleep(1)
        response = call_ref_url("get", volume_url)
        assert response.status_code == 200
        assert response.json()['volumeLevel'] == volume_normal
        time.sleep(1)

    def test_playerspeed_pause_play_rec(self):
        """
                playback other recording while current playback is in pause
        """
        set_get_speed('0')
        time.sleep(1)
        response = call_ref_url_without_json_dump("put", playout_url, payloads_recordings[0])
        assert response.status_code == 200
        time.sleep(1)

    def test_playerspeed_wrong_signature(self):
        """
                Test speed using wrong signature
        """
        w_url = playerspeed_url + "123"
        response = call_ref_url_without_json_dump("put", w_url, payloads_recordings[0])
        assert response.status_code == 404

    def test_playerspeed_wrong_payload(self):
        """
                Test speed using wrong payload
        """
        data = {"Speed": "4"}
        response = call_ref_url("put", playerspeed_url, data)
        assert response.status_code == 400
        body = {"playbackSpeed": '10'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 400
        body = {"playbackSpeed": '1/8'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 403

    def test_playerspeed_wrong_method(self):
        """
                Test speed using the wrong method
        """
        body = {"playbackSpeed": '4'}
        
        response = call_ref_url("post", playerspeed_url, body)
        assert response.status_code == 405

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
@pytest.mark.usefixtures('playback_RB')
class Test_speed_RB:

    def test_playerspeed_onlive_no_forward_playerspeeds(self):
        """
                Tune to live channel and set the forward speed on live, confirm error.
        """
        speeds_forward = [
            '1/10',
            '1/4',
            '1/2',
            '2',
            '4',
            '8',
            '16',
            '30']

        # Set the forward speeds on live and check for error 403
        for i in range(len(speeds_forward)):
            body = {"playbackSpeed": speeds_forward[i]}
            response = call_ref_url("put", playerspeed_url, body)
            assert response.status_code == 403

            # assert error ID is created
            assert response.json()[
                       'id'] is not None, "ERROR: Error ID is not created"
            assert response.json()['id'] == "FORBIDDEN_REASON_OPERATION_NOT_SUPPORTED"

            # assert error message is created
            assert response.json()[
                       'errors'] is not None, "ERROR: Error message is not available"
            expected_error = "The operation is not supported"
            assert expected_error in response.json()['errors']

    def test_playerspeed_RB(self):
        """
                During RB playback,check for trickmodes.
        """
        speeds = [
            '-8',
            '8',
            '-4',
            '4',
            '-8',
            '-2',
            '2',
            '2',
            '-1/2',
            '-1/4',
            '4',
            '-4',
            '-1/10',
            '0',
            '1/10',
            '1/4',
            '1/2'
            ]

        for i in range(len(speeds)):
            set_get_speed(speeds[i])

        time.sleep(1)  
 
        response = ref_rcu_press_key("0xE002")
        assert response.status_code == 200
        time.sleep(0.5)
        response = ref_rcu_release_key("0xE002")
        assert response.status_code == 200
        time.sleep(0.5)
         
        response = ref_rcu_press_key("0xE001")
        assert response.status_code == 200
        time.sleep(0.5)
        response = ref_rcu_release_key("0xE001")
        assert response.status_code == 200

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")       
@pytest.mark.playout
@pytest.mark.usefixtures('playback_rec')
class Test_Position:

    @pytest.mark.sanity
    def test_playerPosition_schema(self):
        """
            Test to validate schema
        """
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert validate_json_draft4(
            get_schema_path('playerPosition.json'),
            response.json())
       
    @pytest.mark.sanity
    def test_playerposition_set_get(self):
        """
                Test set & get position
        """
        body = {"position": 30}
        response = call_ref_url("put", playerposition_url, body)
        assert response.status_code == 200
        time.sleep(1)
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= 30

    def test_playerposition_pause_position(self):
        """
                Test position before & after pause, change the position after pause
        """

        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        current_position = response.json()['position']
        body = {"playbackSpeed": '0'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 200
        time.sleep(1)
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= current_position
        body = {"position": 50}
        response = call_ref_url("put", playerposition_url, body)
        assert response.status_code == 200
        time.sleep(1)
        body = {"playbackSpeed": '1'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 200
        time.sleep(1)

        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= 50


    def test_playerposition_wrong_signature(self):
        """
                Test position using wrong signature
    """
        w_url = playerposition_url + "123"
        response = call_ref_url_without_json_dump("put", w_url, payloads_recordings[0])
        assert response.status_code == 404

    def test_playerposition_wrong_payload(self):
        """
                Test position using wrong payload
        """
        body = {"pos": "10"}
        response = call_ref_url("put", playerposition_url, body)
        assert response.status_code == 400
        duration_rec = json.loads(payloads_recordings[0])["duration"]
        print "---duration_rec:", duration_rec
        body = {"position": duration_rec + 500}
        response = call_ref_url("put", playerposition_url, body)
        assert response.status_code == 400

        time.sleep(1)
        body = {"position": -5}
        response = call_ref_url("put", playerposition_url, body)
        assert response.status_code == 400

    def test_playerposition_wrong_method(self):
        """
                Test position using the wrong method
        """
        response = requests.post(
            playerposition_url, data=json.dumps({"position": 50}))
        assert response.status_code == 405

    def test_playerposition_EOF(self):
        """
            Test EOF of recording playback
        """
        body = {"playbackSpeed": '30'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 200
        time.sleep(1)
        time.sleep(playback_rec_duration_in_sec / 30 + 2)
        response = call_ref_url("get", playerspeed_url)
        assert response.status_code == 200
        assert response.json()['playbackSpeed'] == '0'
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] <= playback_rec_duration_in_sec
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
    
    def test_playerposition_Error(self):
        """
                Test position on live
        """
        print "channel:", payloads_channels[1]
        response = call_ref_url_without_json_dump("put", playout_url, payloads_channels[1])        
        assert response.status_code == 200
        time.sleep(1)
        body = {"position": 50}
        response = call_ref_url("put", playerposition_url, body)
        assert response.status_code == 403

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.PDL
class PDL_playback:

    def test_PDL_playback_success(self):
        """
                Test to play to valid PDL from list
        """
        response = call_ref_url_without_json_dump("put", playout_url, payloads_PDL[0])
        assert response.status_code == 200

    def test_PDL_same_playback(self):
        """
                Test to play to same valid PDL twice
        """
        for i in range(2):
            time.sleep(2)
            response = call_ref_url_without_json_dump("put", playout_url, payloads_PDL[0])
            assert response.status_code == 200

    def test_PDL_repeated_requests(self):
        """
                Test to play to different PDLs with 5 sec delay
        """
        # do http PUT request
        for i in range(len(payloads_PDL)):
            time.sleep(2)
            response = call_ref_url_without_json_dump("put", playout_url, payloads_PDL[i])
            assert response.status_code == 200

    def test_PDL_to_rec_playback(self):
        """
                Test to switch to recording playback from PDL playback
        """
        payload = []
        payload.append(payloads_PDL[0])
        payload.append(json.dumps(
            {'id': payloads_recordings[0], 'playerstate': {'position': 1}}))
        for i in range(len(payload)):
            time.sleep(2)
            response = call_ref_url_without_json_dump("put", playout_url, payload[i])
            assert response.status_code == 200
            time.sleep(2)

    def test_PDL_to_live(self):
        """
                Test to switch to live service from PDL playback
        """
        payload = []
        payload.append(payloads_PDL[0])
        payload.append(json.dumps(
            {'id': payloads_channels[0], 'playerstate': {'position': 1}}))
        for i in range(len(payload)):
            time.sleep(2)
            response = call_ref_url_without_json_dump("put", playout_url, payload[i])
            assert response.status_code == 200
            time.sleep(2)

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.PDL
@pytest.mark.usefixtures('playback_PDL')
class Test_Speed_PDL:

    def test_PDL_playerspeed_default(self):
        """
            Test to validate default speed
        """
        global volume_normal
        response = call_ref_url("get", playerspeed_url)
        assert response.status_code == 200
        assert response.json()['playbackSpeed'] == '1'
        response = call_ref_url("get", volume_url)
        assert response.status_code == 200
        volume_normal = response.json()['volumeLevel']

    def test_PDL_playerspeed_BOF(self):
        """
            Test the Beginning of File of PDL
        """
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        current_position = response.json()['position']
        body = {"playbackSpeed": '-30'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 200
        time.sleep(1)
        time.sleep(current_position / 30 + 2)
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] == 0

    def test_PDL_playerspeed_set_get(self):
        """
                Set & get various trickmodes available for project (values from list speeds_supported)
        """
        for i in range(len(speeds_supported)):
            set_get_speed(speeds_supported[i])
            #time.sleep(1)

    def test_PDL_playerspeed_play_PDL(self):
        """
                Playback other PDL while current playback is in 16 speed
        """
        set_get_speed('16')
        time.sleep(1)
        response = call_ref_url_without_json_dump("put", playout_url, payloads_PDL[1])
        assert response.status_code == 200
        time.sleep(1)

    def test_PDL_playerspeed_volume(self):
        """
                Check the volumelevel when playback is happening with trickmode
        """
        set_get_speed('0')
        time.sleep(1)
        response = requests.get(volume_url)
        assert response.status_code == 200
        assert response.json()['volumeLevel'] == volume_normal
        time.sleep(1)

    def test_PDL_playerspeed_pause_play_PDL(self):
        """
                playback other PDL while current playback is in pause
        """
        set_get_speed('0')
        time.sleep(2)
        response = call_ref_url_without_json_dump("put", playout_url, payloads_PDL[1])
        assert response.status_code == 200
        time.sleep(1)

    def test_PDL_playerspeed_tune_live(self):
        """
                Tune to live channel when playback is happening with trickmode and set the speed as 4.
        """
        time.sleep(1)
        set_get_speed('4')
        time.sleep(1)
        data = {'id': payloads_channels[0], 'playerstate': {'position': 1}}
        response = call_ref_url("put", playout_url, data)
        assert response.status_code == 200
        time.sleep(1)

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.PDL
@pytest.mark.usefixtures('playback_PDL')
class Test_Position_PDL:

    def test_PDL_playerposition_set_get(self):
        """
                Test set & get position
        """
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        current_position = response.json()['position']
        body = {"position": 30}
        response = call_ref_url("put", playerposition_url, body)
        assert response.status_code == 200
        time.sleep(1)
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= 30

    def test_PDL_playerposition_pause_position(self):
        """
                Test position before & after pause, change the position after pause
        """

        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        current_position = response.json()['position']
        body = {"playbackSpeed": '0'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] == current_position
        body = {"position": 50}
        response = call_ref_url("put", playerposition_url, body)
        assert response.status_code == 200
        time.sleep(1)
        body = {"playbackSpeed": '1'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 200
        time.sleep(1)

        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= 50

    def test_PDL_playerposition_EOF(self):
        """
            Test EOF of PDL
        """
        body = {"playbackSpeed": '30'}
        response = call_ref_url("put", playerspeed_url, body)
        assert response.status_code == 200
        time.sleep(1)
        time.sleep(playback_rec_duration_in_sec / 30 + 2)
        response = call_ref_url("get", playerspeed_url)
        assert response.status_code == 200
        assert response.json()['playbackSpeed'] == '0'
        response = call_ref_url("get", playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] == playback_PDL_duration_in_sec
       
