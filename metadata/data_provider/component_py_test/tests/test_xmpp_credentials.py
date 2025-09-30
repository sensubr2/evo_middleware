import pytest
import requests
import json
import time
from utils import *
from xmpp_utils import get_notification_credentials_url
from device_utils import get_STB_deviceId
from conftest import ref_version, file_dir
from conftest import elk_endpoint
import os

"""
	Test to validate credential schema
	Test to validate bad syntax
	Test to validate invalid uri
	Test to validate wrong method
	Test to validate exceed user limit

"""
credentials_url = get_notification_credentials_url()
device_Id = get_STB_deviceId()
# ONLY ERROR CODE IS VALIDATED ,JSON RESPONSE TEXT IS NOT VALIDATED AS
# TEXT IS NOT CONFIRMED
def setup_module(module):
    epstruct = {}
    epstruct['endpoint'] = 'household_householdId_notifications_credentials'
    epstruct['method'] = ['get']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

@pytest.mark.sanity
def test_credential_schema():
    """
            Test to validate credential schema
    """
    time.sleep(2)
    response = call_ref_url("get",credentials_url)
    assert response.status_code == 200
    print "response:", response.json()
    assert validate_json_draft4(
        get_schema_path('credentials.json'),
        response.json())


def test_bad_syntax():
    """
      Test to validate bad syntax
    """
    # do http without device id
    time.sleep(2)
    response = call_ref_url("get",
        make_base_url() +
        str("/household/") +
        str("/notifications/credentials"))
    assert response.status_code == 404


def test_invalid_uri():
    """
      Test to validate invalid uri
    """
    # do http with wrong text for notification
    time.sleep(2)
    response = call_ref_url("get",
        make_base_url() +
        str("/household/") +
        device_Id +
        str("/noti/credentials"))
    assert response.status_code == 404


def test_wrong_method():
    """
      Test to validate wrong method
    """
    # do http PUT request
    time.sleep(2)
    response = call_ref_url("put",
        make_base_url() +
        str("/household/") +
        device_Id +
        str("/notifications/credentials"))
    assert response.status_code == 405
    time.sleep(10)
    response = call_ref_url("get",credentials_url)
    assert response.status_code == 200
    # do http POST request
    time.sleep(10)
    response = call_ref_url("post",
        make_base_url() +
        str("/household/") +
        device_Id +
        str("/notifications/credentials"))
    assert response.status_code == 405


def no_test_exceeduser_limit():
    """
      Test to validate exceed user limit - Will be implemented when re-registration is supported by TMS
    """
    time.sleep(2)
    response = call_ref_url("get",credentials_url)
    assert response.status_code == 200
    time.sleep(10)
    response = call_ref_url("get",credentials_url)
    assert response.status_code == 200
    time.sleep(10)
    response = call_ref_url("get",credentials_url)
    assert response.status_code == 503
