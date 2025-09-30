import pytest
from utils import call_ref_url, get_schema_path, validate_json_draft4
from device_utils import make_smartcard_url, make_devices_peripherals_url

def setup_module(module):
    global smartcard_response, device_id, peripheral_id, smartcard_id
    print "Setup module of smartcard details test suite"
    device_id = 123
    
    response = call_ref_url("get", make_devices_peripherals_url(device_id))
    for i in response.json()["peripherals"]:
        if i["peripheralType"] == "smartcard" :
            peripheral_id = i["_links"]["self"]["href"].split("/")[-1]
            smartcard_id = i["_links"]["smartCard"]["href"].split("/")[-1]
    smartcard_response = call_ref_url("get",make_smartcard_url(device_id, peripheral_id)+ "/" + smartcard_id)

"""
This module is to test the below list of scenarios
1. Validate smartcard query status code and schema
2. Validate all required fields are available in response
3. Validate subscriber ID is present in response
4. Validate smartcard query with wrong method
5. validate smartcard query without smartcard id
6. validate smartcard query with wrong smartcard id
"""
class Test_subcriberId:
    def test_schema_and_response_validation_for_smartcard_query(self):
        assert smartcard_response.status_code == 200
        assert validate_json_draft4(get_schema_path("smartCard.json"), smartcard_response.json())
        
    def test_requiredFields_availability_in_response(self):
        assert smartcard_response.json()['id'] is not None
        assert smartcard_response.json()['cardStatus'] == "Ready"
        assert smartcard_response.json()["_links"]["self"]["href"] == "/devices/" + str(device_id) + "/peripherals/"+ str(peripheral_id) +"/smartCard/" + str(smartcard_id) 
        
    def test_subscriber_id_availability_in_response(self):
        assert smartcard_response.json()['subscriberId'] is not None
        
    def test_smartcard_query_with_wrongMethod(self):
        response = call_ref_url("post",make_smartcard_url(device_id, peripheral_id)+ "/" + smartcard_id)
        assert response.status_code == 405
        response = call_ref_url("put",make_smartcard_url(device_id, peripheral_id)+ "/" + smartcard_id)
        assert response.status_code == 405
        
    def test_smartcard_query_without_smartcard_id(self):
        response = call_ref_url("get",make_smartcard_url(device_id, peripheral_id))
        assert response.status_code == 400
        
    def test_smartcard_query_with_wrong_smartcard_id(self):
        response = call_ref_url("get",make_smartcard_url(device_id, peripheral_id)+ "/123")
        assert response.status_code == 404
