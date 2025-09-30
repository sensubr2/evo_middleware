import pytest
import json
import urllib
from library_utils import make_booking_filter_url
from content_utils import get_contentInstance_resource_url
from utils import call_ref_url
"""
Pre-condition:
STB should contain one xpush content
"""
def setup_module():
    print "This is xpush contentInstance module level setup"
    global planner_listing
    planner_listing = make_booking_filter_url("embed=eventBooking")
    
def teardown_module():
    print "This is xpush contentInstance module level teardown"
    
class Test_xpush_contentInstance:
    """
    This class is to validate
    1. Instance id is populated for xpush content in planner
    2. Instance id is populated for xpush content in contentInstance query
    3. All mandatory response parameters for xpush content
    """
    def test_to_check_instanceID_of_xpush_content_in_planner(self):
        response = call_ref_url("get", planner_listing)
        assert response.status_code == 200

        for obj in response.json()['content']:
            if "The Warriors Way" in obj['content']['title']:
                assert "dvb://" in obj['content']['id']
                assert "dvb://" in obj['booking']['contentInstanceId']
                
    def test_to_check_instanceID_of_xpush_content_in_PVR_contentInstance_query(self):
        response = call_ref_url("get", planner_listing)
        assert response.status_code == 200
        
        for obj in response.json()['content']:
            if "The Warriors Way" in obj['content']['title']:
                xPush_bookingId = obj["booking"]["id"]
                
        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(xPush_bookingId))
        
        assert "dvb://" in response.json()['content']['id']
        print 'Supriya'
        print response.json()['booking']
        assert "dvb://" in response.json()['booking']['contentInstanceId']
    
    def test_to_validate_mandatoryResponseParameters_PDL_content(self):
        response = call_ref_url("get", planner_listing)
        assert response.status_code == 200
        
        for obj in response.json()['content']:
            if "The Warriors Way" in obj['content']['title']:
                xPush_bookingId = obj["booking"]["id"]
                
        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(xPush_bookingId))
        
        # assert mandatory response parameters
        assert response.json()['id'] == xPush_bookingId
        assert response.json()['resource'] == "contentInstance"
        assert response.json()['source'] is not None
        assert response.json()['_links']['self']['href'] == "/contentInstances/" + urllib.quote_plus(xPush_bookingId)
        assert "dvb://" in  response.json()['content']['id']
        assert response.json()['content']['resource'] == "content"
        assert response.json()['content']['contentType'] == "standalone"
        assert response.json()['content']['title'] is not None
        assert response.json()['booking']['id'] == xPush_bookingId
        assert response.json()['booking']['targetDevices'] is not None
        assert response.json()['booking']['created'] is not None
        assert response.json()['booking']['lastModified'] is not None
        assert response.json()['booking']['_links']['plannerEvent']['href'] == "/contentInstances/" + urllib.quote_plus(response.json()['content']['id'])
        assert response.json()['booking']['_links']['eventBooking']['href'] == "/agg/library/bookings/" + urllib.quote_plus(xPush_bookingId)
        assert response.json()['booking']['bookingType'] is not None
        
    def test_to_check_instanceID_of_xpush_content_in_linear_contentInstance_query(self):
        response = call_ref_url("get", planner_listing)
        assert response.status_code == 200
        
        for obj in response.json()['content']:
            if "The Warriors Way" in obj['content']['title']:
                xPush_bookingId = obj["booking"]["id"]
                
        # Generate the PVR content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(xPush_bookingId))
        
        contentInstanceId = response.json()['content']['id']
        
        # Generate the PVR content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
        
        assert contentInstanceId == response.json()['id']