import pytest
from conftest import ref_version, file_dir
from pprint import pprint
from device_utils import make_devices_url
from utils import call_ref_url, validate_json_draft4, get_schema_path,\
    make_base_url
from conftest import elk_endpoint
import os

__author__ = 'vindani'

"""
    1.Test to validate schema
    2.Test to validate data
    3.Test for wrong url GET & PUT
    4.Test the wrong method (PUT request) with and without payload for error code 405
"""


def setup_module(module):
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global device_url
    device_url = make_devices_url()

    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'devices'
    epstruct['method'] = ['get']
#     epstruct['queryParameters'] = ['reminderBooking',
#                            'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..."


@pytest.mark.sanity
def test_device_schema():
    """
        Test to validate schema
    """
    response = call_ref_url('get', device_url)
    assert response.status_code == 200
    print response.json()
    assert validate_json_draft4(
        get_schema_path('device.json'), response.json())


def test_device_schema_data():
    """
       Test to validate data
    """
    response = call_ref_url('get', device_url)

    for obj in response.json()['devices']:
        assert obj['userProfileId'] is not None
        assert obj['_links']['self']['href'] is not None
        assert obj['id'] in obj['_links']['self']['href']
        assert obj['settings']['displayName'] is not None
        assert obj['settings']['audioLanguage'] is not None
        assert obj['settings']['manufacturer'] is not None
        assert obj['settings']['model'] is not None
        assert obj['settings']['operatingSystemName'] is not None
        assert obj['settings']['operatingSystemVersion'] is not None
        assert obj['settings']['applicationVersion'] is not None
        for address in obj['settings']['IPAddresses']:
            assert address['address'] is not None


def test_device_wrong_signature():
    """
        Test for wrong url GET & PUT
            Test the error code 404
    """
    device_url_err404 = make_base_url() + str("/device1234")
    response = call_ref_url('get', device_url_err404)
    assert response.status_code == 404
    device_url_err = make_base_url() + str("/device/1234")
    response = call_ref_url('get', device_url_err)
    assert response.status_code == 404
    device_url_err404 = make_base_url() + str("/device1234")
    response = call_ref_url('put', device_url_err404)
    assert response.status_code == 404


def test_device_wrong_method():
    """
            Test the wrong method (PUT request) with and without payload for error code 405
    """
    response = call_ref_url('put', device_url, {})
    assert response.status_code == 405
    response = call_ref_url('put', device_url)
    assert response.status_code == 405
