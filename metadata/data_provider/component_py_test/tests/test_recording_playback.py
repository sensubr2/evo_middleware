import pytest
import json
import time
from utils import *
from device_utils import *
from playback_utils import *
from library_utils import *
from channel_utils import *
from conftest import elk_endpoint
import os


"""
    Test Scenarios for tuning to channel:
    1. Test to play to valid recording from recordings list
    2. Test to play to same valid recording twice
    3. Test to play to recording using wrong dvb triplet
    4. Test to play to recording using wrong payload
    5. Test to play to different recordings with 5 sec delay
    6. Test to switch to live service from recording playback
    7. Test to play to recording using wrong signature
    8. Test to playback of recording using wrong method
"""



def setup_module():
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global channels, url, payloads
    channels = ref_get_channels()
    device_Id = get_STB_deviceId()
    url = make_playout_url(device_Id)
    payloads = get_payload_recordings_with_duration("0:5:0")
    if len(payloads) == 0:
        return False
    response = ref_rcu_press_key("0xE002")
    assert response.status_code == 200
    time.sleep(0.5)
    response = ref_rcu_release_key("0xE002")
    assert response.status_code == 200
    time.sleep(0.5)
    
    epstruct = {}
    epstruct['endpoint'] = 'devices_device_Id_playout_displaysurface'
    epstruct['method'] = ['put']
    epstruct['queryParameters'] = ['id']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..."    

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
@pytest.mark.sanity
class Test_recording_playback:
    def test_pvr_playback_success(self):
        """
                Test to play to valid recording from recordings list
        """
        response = call_ref_url_without_json_dump("put", url, payloads[0])
        assert response.status_code == 200

    def test_pvr_playback_same_rec(self):
        """
                Test to play to same valid recording twice
        """
        for i in range(2):
            time.sleep(2)
            response = call_ref_url_without_json_dump("put", url, payloads[0])
            assert response.status_code == 200

    def test_pvr_playback_wrong_rec_id(self):
        """
                Test to play to recording using wrong dvb triplet
        """
        body = {'id': 'PEL:PVR://00', 'position': 1}
        response = call_ref_url('put', url, body)
        assert response.status_code == 400

    def test_pvr_playback_wrong_payload(self):
        """
                Test to play to recording using wrong payload
        """
        body = {'recording': payloads[0], 'post': 1}
        response = call_ref_url('put', url, body)
        assert response.status_code == 400

    def test_pvr_playback_to_live(self):
        """
                Test to switch to live service from recording playback
        """
        payload = []
        payload.append(payloads[0])
        payload.append(json.dumps(
            {'id': channels[0]}))
        for i in range(len(payload)):
            time.sleep(2)
            response = call_ref_url_without_json_dump("put", url, payload[i])
            assert response.status_code == 200

    def test_pvr_playback_wrong_signature(self):
        """
                Test to play to recording using wrong signature
        """
        wrong_signature = "/devices/123/playout/mainxxxxxxx"
        w_url = make_base_url() + wrong_signature
        response = call_ref_url_without_json_dump("put", w_url, payloads[0])
        assert response.status_code == 404

    def test_tune_wrong_method(self):
        """
                Test to playback of recording using wrong method
        """
        body = {'id': 'PEL:PVR://2', 'position': 1}
        response = call_ref_url('post', url, body)
        assert response.status_code == 405
