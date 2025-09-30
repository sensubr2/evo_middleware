import pytest
import requests
import json
import time
from epgads_utils import make_get_adZones_url,make_adAssets_id_url
from utils import *
from device_utils import *
from playback_utils import *
from library_utils import *
from channel_utils import *
import os


"""
    Precondition:
      This script requires EPG ads running in the carousal for the particular zone defined.
    Test Scenarios for validating the epgads displayed in the particular zone:
    1. Test to validate the epgAds schemas.
    2. Test to validate the Ads displayed in the predefined Zone.
"""



def setup_module():
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global adZones_url, adAssets_id_url
    adZones_url= make_get_adZones_url()
    print adZones_url
    adAssets_id_url=make_adAssets_id_url()
    print adAssets_id_url

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..."

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.epgads
class Test_epgads:
    @pytest.mark.sanity
    def test_adassets_schema(self):
        """
                Test to validate epgads schema
        """
        time.sleep(2)
        response = call_ref_url_without_json_dump("get", adAssets_id_url)
        assert response.status_code == 200
        response = call_ref_url('get',adAssets_id_url)
        assert response.status_code == 200
        assert validate_json_draft4(get_schema_path('adAssets.json'),response.json())


    @pytest.mark.sanity
    def test_epgads_zones(self):
        """
          Test to check EpgAds displayed in the particular zone defined.
        """
        time.sleep(2)
        response = call_ref_url('get',adAssets_id_url)
        assert response.status_code == 200
        time.sleep(1)
        assert response.json()['count'] is not None
        assert response.json()['total'] is not None
        for obj in response.json()['adAssets']:
            assert obj['id'] is not None
            assert obj['assetType'] in ['image', 'video', 'text']
            assert obj['campaignId'] is not None
            assert obj['duration'] is not None
            for obj1 in obj['media']:
                assert obj1['mimeType'] is not None
                assert obj1['url'] is not None
            assert obj['_links']['self']['href'] is not None
            assert obj['_links']['self']['templated'] is not None
            assert obj['_links']['zone']['href'] is not None
            assert obj['_links']['zone']['templated'] is not None

    @pytest.mark.sanity
    def test_wrong_adzone_id_url(self):
        """
          Test to check error handling with wrong adzone id.
        """
        time.sleep(2)
        wrong_adzone_id_url = make_get_adZones_url() + "/" + "1" + "/" + "adAssets"
        response = call_ref_url('get',wrong_adzone_id_url)
        assert response.status_code == 204


    @pytest.mark.sanity
    def test_wrong_adAssets_id_url(self):
        """
          Test to check error handling with wrong url.
        """
        time.sleep(2)
        wrong_adAssets_id_url = make_get_adZones_url() + "/" + "1" + "/" + "aDAssets"
        response = call_ref_url('get',wrong_adAssets_id_url)
        assert response.status_code == 400
        assert response.json()['id'] == "BAD_REQUEST"


