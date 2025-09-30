import pytest
#import requests
import json
import time
from utils import *
from conftest import ref_version, file_dir
from device_utils import *
from playback_utils import *
from channel_utils import *
from library_utils import *
from conftest import elk_endpoint
import os


"""
    Test to validate volume schema
    Test to set minimum volume
    Test to set maximum volume
    Test to set volume to mute
    Test to set volume to unmute
    Test to set volume,change channel & get volume
    Test to set volume,playback recording & get volume
    Test to increase volume step by step
    Test to decrease volume step by step
    Test the response for invalid method
    Test to put & get volume with wrong signature
    Test to put & get volume with wrong payload
"""


def setup_module():
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global channels, recordings, url, volume_url, payloads, payloads_rec
    channels = ref_get_channels()
    if len(channels) == 0:
        return False
    recordings = get_recordings_duration("0:5:0")
    if len(recordings) == 0:
        return False
    device_Id = get_STB_deviceId()
    if device_Id == None:
        return False
    url = make_playout_url(device_Id)
    volume_url = url + "/" + "volume"
    payloads = get_payload_channels(len(channels), channels)
    if len(payloads) == 0:
        return False
    payloads_rec = get_payload_recordings_with_duration("0:5:0")
    if len(payloads_rec) == 0:
        return False
    epstruct = {}
    epstruct['endpoint'] = 'devices_deviceId_playout_displaySurface_volume'
    epstruct['method'] = ['put','get']
    epstruct['queryParameters'] = ['volumeLevel','mute']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..." 

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.playout
class Test_volume:
    @pytest.mark.sanity 
    def test_volume_schema(self):
        """
                Test to validate volume schema
        """
        time.sleep(2)
        response = call_ref_url_without_json_dump("put", url, payloads[0])
        assert response.status_code == 200
        response = call_ref_url('get',volume_url)
        assert response.status_code == 200
        assert validate_json_draft4(get_schema_path('volumeState.json'),
                                    response.json())


    @pytest.mark.sanity
    def test_volume_max(self):
        """
          Test to set maximum volume
        """
        time.sleep(2)
        body = {'mute': False, 'volumeLevel': 100}
        response = call_ref_url('put',volume_url, body)
        assert response.status_code == 200
        time.sleep(1)
        response = call_ref_url('get',volume_url)
        assert response.status_code == 200
        assert response.json()['volumeLevel'] == 100
        assert response.json()['mute'] == False
        body = {'mute': False, 'volumeLevel': 101}
        response = call_ref_url('put',volume_url, body)
        assert response.status_code == 400


    @pytest.mark.sanity
    def test_volume_min(self):
        """
          Test to set minimum volume
        """
        time.sleep(5)
        payload_volume = {'mute': False, 'volumeLevel': 0}
        response = call_ref_url('put',volume_url, payload_volume)
        assert response.status_code == 200
        time.sleep(1)
        response = call_ref_url('get',volume_url)
        assert response.status_code == 200
        vol_Lvl = response.json()['volumeLevel']
        assert vol_Lvl == 0
        assert response.json()['mute'] == False
        body = {'mute': False, 'volumeLevel': -1}
        response = call_ref_url('put',volume_url, body)
        assert response.status_code == 400


    def test_volume_channel_change(self):
        """
          Test to set volume,change channel & get volume
        """
        time.sleep(2)
        body = {'mute': False, 'volumeLevel': 40}
        response = call_ref_url('put',volume_url, body)
        assert response.status_code == 200
        time.sleep(10)
        response = call_ref_url_without_json_dump("put", url, payloads[1])
        assert response.status_code == 200
        response = call_ref_url('get',volume_url)
        assert response.status_code == 200
        assert response.json()['volumeLevel'] == 40


    def test_volume_playback_rec(self):
        """
          Test to set volume,playback recording & get volume
        """
        time.sleep(2)
        body = {'mute': False, 'volumeLevel': 40}
        response = call_ref_url('put',volume_url, body) 
        assert response.status_code == 200
        time.sleep(10)
        response = call_ref_url_without_json_dump("put", url, payloads_rec[0])
        assert response.status_code == 200
        response = call_ref_url('get',volume_url)
        assert response.status_code == 200
        assert response.json()['volumeLevel'] == 40


    @pytest.mark.sanity
    def test_volume_mute(self):
        """
          Test to set volume to mute
        """
        time.sleep(2)
        body = {'mute': True, 'volumeLevel': 0} 
        response = call_ref_url('put',volume_url, body) 
        assert response.status_code == 200
        time.sleep(1)
        response = call_ref_url('get',volume_url)
        assert response.status_code == 200
        assert response.json()['volumeLevel'] == 0
        assert response.json()['mute']

    @pytest.mark.sanity
    def test_volume_unmute(self):
        """
          Test to set volume to unmute
        """
        time.sleep(5)
        body = {'mute': False, 'volumeLevel': 40}
        response = call_ref_url('put',volume_url, body)
        assert response.status_code == 200
        time.sleep(1)
        response = call_ref_url('get',volume_url)
        assert response.status_code == 200
        assert response.json()['volumeLevel'] == 40
        assert response.json()['mute'] == False


    def test_volume_increase(self):
        """
          Test to increase volume step by step
        """
        for count in range(4):
            time.sleep(2)
            volume = 40 + count
            set_volume = volume
            body = {'mute': False, 'volumeLevel': set_volume}
            response = call_ref_url('put',volume_url, body)
            assert response.status_code == 200
            response = call_ref_url('get',volume_url)
            assert response.status_code == 200
            assert response.json()['volumeLevel'] == set_volume
            assert response.json()['mute'] == False


    def test_volume_decrease(self):
        """
          Test to decrease volume step by step
        """
        for count in range(4):
            time.sleep(2)
            volume = 40 - count
            body = {'mute': False, 'volumeLevel': volume}
            response = call_ref_url('put',volume_url, body)
            assert response.status_code == 200
            response = call_ref_url('get',volume_url)
            assert response.status_code == 200
            assert response.json()['volumeLevel'] == volume
            assert response.json()['mute'] == False
            time.sleep(2)


    def test_invalid_method(self):
        """
          Test the response for invalid method
        """
        body = {'mute': False, 'volumeLevel': 30}
        response = call_ref_url('post',volume_url, body)
        assert response.status_code == 405


    def test_volume_wrong_signature(self):
        """
                Test to put & get volume with wrong signature
        """
        volume_wrong_url1 = url + "/" + "volum"
        volume_wrong_url2 = volume_url + "/123"
        body = {'mute': False, 'volumeLevel': 30}
        response = call_ref_url('put',volume_wrong_url1, body)
        assert response.status_code == 404
        time.sleep(2)
        response = call_ref_url('get', volume_wrong_url1)
        assert response.status_code == 404
        body = {'mute': False, 'volumeLevel': 30}
        response = call_ref_url('put', volume_wrong_url2, body)
        assert response.status_code == 404
        time.sleep(2)
        response = call_ref_url('get', volume_wrong_url2)
        assert response.status_code == 404

    def test_volume_wrong_payload(self):
        """
                Test to put volume with wrong payload
        """
        body = {'mut': False, 'volumeLvl': 40}
        response = call_ref_url('put', volume_url, body)
        assert response.status_code == 400
        body = "{ \"mute\": False \"volumeLevel\": 40}"
        response = call_ref_url('put', volume_url, body)
        assert response.status_code == 400
        body = {'mute': 'Fail', 'volumeLevle': 'abcd'}
        response = call_ref_url('put', volume_url, body)
        assert response.status_code == 400
