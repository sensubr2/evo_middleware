import requests
import json
import datetime
from time import sleep
import pytest
from conftest import file_dir as test_home
from conftest import ref_version
from utils import *
import urllib
from device_utils import make_devices_peripherals_url, make_devices_url
from conftest import elk_endpoint
import os

def setup_module(module):
    """ setup any state specific to the execution of the given module.
	    Precondition : Wifi DOngle and USB to be connected to STB
		               Network preference should be Wifi
	"""
    print "\n\nThis is module level setup ..."
    global peripherals_url,device_url
    peripherals_url = make_devices_peripherals_url(123)
    device_url = make_devices_url()

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is module level teardown ..."

class TestPeripherals_DeviceListing:

    def test_peripherals_schema(self):
        response = call_ref_url("get", peripherals_url)
        assert response.status_code == 200
        # Validate the schema of the JSON response
        assert validate_json_draft4(
           get_schema_path("peripherals.json"), response.json())

    def test_tocheck_peripherals_id_type_links(self):
        """
           Test to validate data
        """
        response = call_ref_url("get", peripherals_url)
        for obj in response.json()['peripherals']:
            if obj['id'] == "pUsb":
                assert obj['peripheralType'] == "usb"
                assert obj['peripheralType'] != "smartcard"
                assert obj['_links']['self']['href'] == "/devices/123/peripherals/pUsb"
            elif obj['id'] == "pSC":
                assert obj['peripheralType'] == "smartcard"
                assert obj['peripheralType'] != "usb"
                assert obj['_links']['self']['href'] == "/devices/123/peripherals/pSC"

    def test_tocheck_total(self):
        """
           Test to validate data
        """
        response = call_ref_url("get", peripherals_url)
        assert response.json()['total'] == len(response.json()['peripherals'])

    def test_peripherals_with_wrong_signature(self):
        """
            Test for wrong url GET
                Test the error code 404
        """
        peripherals_url_err404 = peripherals_url + str("xyz")
        response = call_ref_url('get', peripherals_url_err404)
        assert response.status_code == 404

    def test_peripherals_with_wrong_method(self):
        """
                Test the wrong method (PUT/POST request) with and without payload for error code 405
        """
        response = call_ref_url('put',  peripherals_url)
        assert response.status_code == 405
        response = call_ref_url('post',  peripherals_url)
        assert response.status_code == 405

    def test_peripherals_without_deviceid(self):
        """
                Test the without device id payload for error code 404
        """
        response = call_ref_url('get', device_url + str("peripherals"))
        assert response.status_code == 404

class TestPeripherals_UsbDevicesListing:

    def test_peripherals_usbDevices_schema(self):
        response = call_ref_url("get", peripherals_url + str("/pUsb/usbDevices"))
        assert response.status_code == 200
        # Validate the schema of the JSON response
        assert validate_json_draft4(
           get_schema_path("usbDevices.json"), response.json())

    def test_tocheck_usbdevices_peripherals_id_type_links(self):
        """
           Test to validate data
        """
        response = call_ref_url("get", peripherals_url + str("/pUsb/usbDevices"))
        for obj in response.json()['usbDevices']:
            if obj['usbDeviceType'] == "storage":
                assert obj['id'] is not None
                assert obj['deviceCapacity'] > 0
                assert obj['partitionType'] is not None
                assert obj['_links']['self']['href'] == "/devices/123/peripherals/pUsb/usbDevices/" + obj['id']
                assert obj['_links']['partitions']['href'] ==  "/devices/123/peripherals/pUsb/usbDevices/" +  obj['id'] + "/partitions"
                rs = call_ref_url("get", peripherals_url + str("/pUsb/usbDevices/" + obj['id']))
                id_response = rs.json()
                assert id_response['id'] is not None
                assert id_response['deviceCapacity'] > 0
                assert id_response['partitionType'] is not None
                assert id_response['_links']['self']['href'] == "/devices/123/peripherals/pUsb/usbDevices/" + id_response['id']
                assert id_response['_links']['partitions']['href'] ==  "/devices/123/peripherals/pUsb/usbDevices/" +  id_response['id'] + "/partitions"
            elif obj['usbDeviceType'] == "wifi":
                assert obj['id'] is not None
                assert obj['connectedAP'] is not None
                assert obj['signalStrength'] > 0
                assert obj['encryptionType'] is not None
                assert obj['_links']['self']['href'] == "/devices/123/peripherals/pUsb/usbDevices/" + obj['id']
                rs = call_ref_url("get", peripherals_url + str("/pUsb/usbDevices/" + obj['id']))
                id_response = rs.json()
                assert obj['id'] is not None
                assert obj['connectedAP'] is not None
                assert obj['signalStrength'] > 0
                assert obj['encryptionType'] is not None
                assert obj['_links']['self']['href'] == "/devices/123/peripherals/pUsb/usbDevices/" + obj['id']

    def test_usbdevices_peripherals_with_wrong_signature(self):
        """
            Test for wrong url GET
                Test the error code 404
        """
        peripherals_url_err404 = peripherals_url + str("/pUsb/usbDevicesxyz")
        response = call_ref_url('get', peripherals_url_err404)
        assert response.status_code == 404

    def test_peripherals_with_wrong_method(self):
        """
                Test the wrong method (PUT/POST request) with and without payload for error code 405
        """
        response = call_ref_url('put',  peripherals_url + str("/pUsb/usbDevices"))
        assert response.status_code == 405
        response = call_ref_url('post',  peripherals_url + str("/pUsb/usbDevices"))
        assert response.status_code == 405

    def test_peripherals_without_deviceid(self):
        """
                Test the without device id payload for error code 404
        """
        response = call_ref_url('get', device_url + str("peripherals")+ str("/pUsb/usbDevices"))
        assert response.status_code == 404

    def test_peripherals_without_deviceid(self):
        """
                Test the without device id payload for error code 404
        """
        response = call_ref_url('get', device_url + str("peripherals")+ str("/pUsb/usbDevices"))
        assert response.status_code == 404

    def test_peripherals_with_negativeid_USBdevice_id(self):
        """
                Test the without device id payload for error code 404
        """
        response = call_ref_url('get', device_url + str("peripherals")+ str("/pUsb/usbDevices/-5"))
        assert response.status_code == 404

