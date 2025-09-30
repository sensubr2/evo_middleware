import pytest
import requests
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
    Precondition:
      This script requires recorded content of more than 5 mins to be already present in the STB
    Test Scenarios for tuning to channel:
    1. Test to tune to valid service from service list
    2. Test to tune to same valid channel twice
    3. Test to tune to service using wrong dvb triplet
    4. Test to tune to service using wrong payload
    5. Test to tune to different services with 5 sec delay
    6. Test to switch to recording playback from live service
    7. Test to tune to service using wrong signature
    8. Test to tune to service using wrong method
"""



def setup_module():
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global channels, recordings, url, payloads, payloads_rec
    channels = ref_get_channels()
    if len(channels) == 0:
        return False
    device_Id = get_STB_deviceId()
    if device_Id == None:
        return False
    url = make_playout_url(device_Id)
    recordings = get_recordings_duration("0:5:0")
    if len(recordings) == 0:
        return False
    payloads = get_payload_channels(len(channels), channels)
    if len(payloads) == 0:
        return False
    payloads_rec = get_payload_recordings_with_duration("0:5:0")
    if len(payloads_rec) == 0:
        return False
    epstruct = {}
    epstruct['endpoint'] = 'devices_deviceId_playout_displaySurface'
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
class Test_tune_channel:
    @pytest.mark.sanity
    def test_tune_success(self):
        """
          Test to tune to valid service from service list
          This test will tune to first channel in the service list
        """
        response = call_ref_url_without_json_dump("put", url, payloads[0])
        assert response.status_code == 200


    def test_tune_same_channel(self):
        """
            Test to tune to same valid channel twice
        """
        for i in range(2):
            time.sleep(2)
            response = call_ref_url_without_json_dump("put", url, payloads[1])
            assert response.status_code == 200

    def test_tune_repeated_tuning_requests(self):
        """
           Test to tune to different services with 5 sec delay
        """

        for i in range(4):
            time.sleep(2)
            response = call_ref_url_without_json_dump("put", url, payloads[i])
            assert response.status_code == 200


    def test_tune_live_to_rec(self):
        """
            Test to switch to recording playback from live service
        """
        payload = []
        payload.append(payloads[0])
        payload.append(payloads_rec[0])

        for i in range(len(payload)):
            time.sleep(2)
            response = call_ref_url_without_json_dump("put", url, payload[i])
        assert response.status_code == 200

    def test_tune_wrong_signature(self):
        """
            Test to tune to service using wrong signature
        """
        wrong_signature = "/devices/123/playoutxxxxxxx"
        w_url = make_base_url() + wrong_signature
        response = call_ref_url_without_json_dump("put", w_url, payloads[6])
        assert response.status_code == 404


    def test_tune_wrong_method(self):
        """
            Test to tune to service using wrong method
        """
        body = {'id': 'dvb://ac.1.1', 'position': 1}
        response = call_ref_url('post', url, body)
        assert response.status_code == 405


    def test_tune_wrong_dvb_triplet(self):
        """
            Test to tune to service using wrong dvb triplet
        """
        body = {'id': 'dvb://ac.1.a', 'position': 1}
        response = call_ref_url('put', url, body)
        assert response.status_code == 403

    def test_tune_wrong_payload(self):
        """
            Test to tune to service using wrong payload
        """
        body = {'channel': channels[2], 'post': 1}
        response = call_ref_url('put', url, body)
        assert response.status_code == 400
