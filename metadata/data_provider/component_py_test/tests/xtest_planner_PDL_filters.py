import pytest
import json
from utils import *
from conftest import ref_version, file_dir
import os
from pprint import pprint
import datetime
from device_utils import get_STB_deviceId
from library_utils import *

__author__ = 'vindani'


"""
    Start downloading 2 PDL assets and validate source, downloadState, downloadedContentState, _links
    Validate downloadState=notStarted and downloadedContentState=empty for bookingType=vod
    Validate downloadState=inProgress and downloadedContentState=partial for bookingType=vod
    Validate downloadState=inProgress and downloadedContentState=partial for bookingType=vod,event
    Validate downloadState=notStarted for bookingType=vod
    Validate downloadState=notStarted for bookingType=vod,event
    Validate downloadState=inProgress for bookingType=vod
    Validate downloadState=inProgress for bookingType=vod,event
    Validate downloadState=ended for bookingType=vod
    Validate downloadState=ended for bookingType=vod,event
    Validate downloadState=ended & downloadedContentState=complete for bookingType=vod
    Validate Error code 400 for bookingType=vod & recordingState=inProgress
                                        bookingType=vod & recordingContentState=partial
                                        bookingType=event & downloadState=inProgress
                                        bookingType=event & downloadedContentState=partial
    Validate empty response 204 for downloadedContentState=partial & downloadState=suspended
                                for embed=eventBooking & downloadState=failed
    Validate sorting with date & title
    Validate the count and links
"""

def setup_module(module):
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global device_Id, PDL_download_url, PDL_url, data, recordingStates, recordingContentStates, downloadState, downloadedContentStates
    downloadState = ["notStarted",
            "inProgress",
            "ended",
            "suspended",
            "failed"
    ]
    recordingStates = ["notStarted",
            "inProgress",
            "ended",
            "failed"]
    recordingContentStates = [
            "empty",
            "partial",
            "complete"
    ]
    downloadedContentStates = [
            "empty",
            "partial",
            "complete"
    ]       
    
    with open("../db/PDL_payloads_data.json") as data_file:
        data = json.load(data_file)
    PDL_download_url = make_base_url() + str("/pps/households/123/pdl")
    PDL_url = make_booking_filter_url("embed=eventBooking&bookingType=vod")
    body = data["pdl"][0]
    response = call_ref_url("post", PDL_download_url, body)
    assert response.status_code == 201
    time.sleep(1)
    body = data["pdl"][1]
    response = call_ref_url("post", PDL_download_url, body)
    assert response.status_code == 201
    time.sleep(1)

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    Deleting downloaded PDLs
    """
    print "\n\nThis is module level teardown ..."
    response = call_ref_url("get", PDL_url)

    assert response.status_code == 200
    for obj in response.json()['content']:
        if obj["booking"]["title"] == data["pdl"][0]["content"]["title"]:
            url_delete = make_booking_url() + "/" + str(obj["booking"]["id"])
            response = call_ref_url("delete", url_delete)
            assert response.status_code == 200
        elif obj["booking"]["title"] == data["pdl"][1]["content"]["title"]:
            url_delete = make_booking_url() + "/" + str(obj["booking"]["id"])
            response = call_ref_url("delete", url_delete)
            assert response.status_code == 200


def test_PDL_filter_vod():
    """
       Description: Start downloading 2 PDL assets
    """
    response = call_ref_url("get", PDL_url)

    assert response.status_code == 200
    for obj in response.json()['content']:
        assert obj['source'] == "vod"
        assert obj['booking']['downloadState'] in downloadState
        assert obj['booking']['downloadedContentState'] in downloadedContentStates
        assert obj['_links']['self']['href'] == "/contentInstances/" + urllib.quote_plus(obj['id'])


def test_PDL_filter_notStarted_empty():
    """
       Description: Validate downloadState=notStarted and downloadedContentState=empty for bookingType=vod
    """
    filter = 'embed=eventBooking&bookingType=vod&downloadState=notStarted&downloadedContentState=empty'
    notStarted_url =  make_booking_filter_url(filter)
    response = call_ref_url("get", notStarted_url)

    assert response.status_code == 200
    for obj in response.json()['content']:
        assert obj['source'] == "vod"
        assert obj['booking']['downloadState'] == "notStarted"
        assert obj['booking']['downloadedContentState'] == "empty"
    time.sleep(1)

def test_PDL_filter_inProgress_partial():
    """
       Description: Validate downloadState=inProgress and downloadedContentState=partial for bookingType=vod
    """
    filter = 'embed=eventBooking&bookingType=vod&downloadState=inProgress&downloadedContentState=partial'
    inProgress_url =  make_booking_filter_url(filter)
    response = call_ref_url("get", inProgress_url)
    assert response.status_code == 200
    for obj in response.json()['content']:
        assert obj['source'] == "vod"
        assert obj['booking']['downloadState'] == "inProgress"
        assert obj['booking']['downloadedContentState'] == "partial"
    time.sleep(2)
    filter = 'embed=eventBooking&bookingType=vod,event&downloadState=inProgress&downloadedContentState=partial'
    inProgress_url =  make_booking_filter_url(filter)
    response = call_ref_url("get", inProgress_url)
    assert response.status_code == 200
    for obj in response.json()['content']:
        assert obj['source'] in ["vod","pvr"]
        if obj['source'] == "vod":
            assert obj['booking']['downloadState'] == "inProgress"
            assert obj['booking']['downloadedContentState'] == "partial"
        elif obj['source'] == "pvr":
            assert obj['booking']['recordingState'] in recordingStates
            assert obj['booking']['recordingContentState'] in recordingContentStates     
    time.sleep(2)

def test_PDL_filter_downloadState_notstarted():
    """
       Description: Validate downloadState=notStarted for bookingType=vod
                    Validate downloadState=notStarted for bookingType=vod,event
    """
    filter = 'embed=eventBooking&bookingType=vod&downloadState=notStarted'
    notStarted_url = make_booking_filter_url(filter)
    response = call_ref_url("get", notStarted_url)
    assert response.status_code == 200
    for obj in response.json()['content']:
        assert obj['source'] == "vod"
        assert obj['booking']['downloadState'] == "notStarted"
        assert obj['booking']['downloadedContentState'] in downloadedContentStates 
        

    filter = 'embed=eventBooking&bookingType=vod,event&downloadState=notStarted'
    notStarted_url = make_booking_filter_url(filter)
    response = call_ref_url("get", notStarted_url)
    assert response.status_code == 200
    for obj in response.json()['content']:
        if obj['source'] == "vod":
            assert obj['booking']['downloadState'] == "notStarted"
            assert obj['booking']['downloadedContentState'] in downloadedContentStates 
        elif obj['source'] == "pvr":
            assert obj['booking']['recordingState'] in recordingStates
            assert obj['booking']['recordingContentState'] in recordingContentStates
                
    time.sleep(1)  

def test_PDL_filter_downloadState_inProgress():
    """
       Description: Validate downloadState=inProgress for bookingType=vod
                    Validate downloadState=inProgress for bookingType=vod,event
    """
    filter = 'embed=eventBooking&bookingType=vod&downloadState=inProgress'
    inProgress_url = make_booking_filter_url(filter)
    response = call_ref_url("get", inProgress_url)
    assert response.status_code == 200
    for obj in response.json()['content']:
        assert obj['source'] == "vod"
        assert obj['booking']['downloadState'] == "inProgress"
        assert obj['booking']['downloadedContentState'] in downloadedContentStates

    filter = 'embed=eventBooking&bookingType=vod,event&downloadState=inProgress'
    inProgress_url = make_booking_filter_url(filter)
    response = call_ref_url("get", inProgress_url)
    assert response.status_code == 200
    for obj in response.json()['content']:
        if obj['source'] == "vod":
            assert obj['booking']['downloadState'] == "inProgress"
            assert obj['booking']['downloadedContentState'] in downloadedContentStates 
        elif obj['source'] == "pvr":
            assert obj['booking']['recordingState'] in recordingStates
            assert obj['booking']['recordingContentState'] in recordingContentStates 

    time.sleep(3)

def test_PDL_filter_downloadState_ended():
    """
        Description: Validate downloadState=ended for bookingType=vod
                     Validate downloadState=ended for bookingType=vod,event   

    """
    filter = 'embed=eventBooking&bookingType=vod&downloadState=ended'
    ended_url = make_booking_filter_url(filter)
    response = call_ref_url("get", ended_url)

    assert response.status_code == 200
    for obj in response.json()['content']:
        assert obj['source'] == "vod"
        assert obj['booking']['downloadState'] == "ended"
        assert obj['booking']['downloadedContentState'] in downloadedContentStates

    filter = 'embed=eventBooking&bookingType=vod,event&downloadState=ended'
    ended_url = make_booking_filter_url(filter)
    response = call_ref_url("get", ended_url)
    assert response.status_code == 200
    for obj in response.json()['content']:
        if obj['source'] == "vod":
            assert obj['booking']['downloadState'] == "ended"
            assert obj['booking']['downloadedContentState'] in downloadedContentStates 
        elif obj['source'] == "pvr":
            assert obj['booking']['recordingState'] in recordingStates
            assert obj['booking']['recordingContentState'] in recordingContentStates 

def test_PDL_filter_ended_complete():
    """
        Description: Validate downloadState=ended & downloadedContentState=complete for bookingType=vod
    """
    global sorted_pdl_list
    pdl_downloaded_list = []
    filter = 'embed=eventBooking&bookingType=vod&downloadState=ended&downloadedContentState=complete'
    ended_url = make_booking_filter_url(filter)
    response = call_ref_url("get", ended_url)
    assert response.status_code == 200
    for obj in response.json()['content']:
        pdl_downloaded_list.append(obj['content']['title'])
        assert obj['source'] == "vod"
        assert obj['booking']['downloadState'] == "ended"
        assert obj['booking']['downloadedContentState'] == "complete"
    sorted_pdl_list = sorted(pdl_downloaded_list)


def test_PDL_filter_invalid():
    """
        Description: Error code 400 for bookingType=vod & recordingState=inProgress
                                        bookingType=vod & recordingContentState=partial
                                        bookingType=event & downloadState=inProgress
                                        bookingType=event & downloadedContentState=partial

    """
    filter = 'embed=eventBooking&bookingType=vod&recordingState=inProgress'
    vod_recordingState_url = make_booking_filter_url(filter)
    response = call_ref_url("get", vod_recordingState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=vod&recordingContentState=partial'
    vod_recordingContentState_url = make_booking_filter_url(filter)
    response = call_ref_url("get", vod_recordingContentState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=event&downloadState=inProgress'
    vod_recordingContentState_url = make_booking_filter_url(filter)
    response = call_ref_url("get", vod_recordingContentState_url)
    assert response.status_code == 400
    
    filter = 'embed=eventBooking&bookingType=event&downloadedContentState=partial'
    vod_recordingContentState_url = make_booking_filter_url(filter)
    response = call_ref_url("get", vod_recordingContentState_url)
    assert response.status_code == 400
    
def test_PDL_filter_empty_response():
    """
    Description: Validate empty response 204 for downloadedContentState=partial & downloadState=suspended
                                            for embed=eventBooking & downloadState=failed   
    """
    
    filter = 'downloadedContentState=partial&downloadState=suspended'
    vod_downloadState_url = make_booking_filter_url(filter)
    response = call_ref_url("get", vod_downloadState_url)
    assert response.status_code == 204
    
    filter = 'embed=eventBooking&downloadState=failed'
    vod_downloadState_url = make_booking_filter_url(filter)
    response = call_ref_url("get", vod_downloadState_url)
    assert response.status_code == 204
    
    
def test_PDL_filter_sort_downloadState():  
    """
    Desscription : Sort with Title or date 
    """
    filter = 'sort=title&downloadState=ended'
    sort_title_downloadState_url = make_booking_filter_url(filter)
    response = call_ref_url("get", sort_title_downloadState_url)
    assert response.status_code == 200
    content = response.json()['content']
    for i in range(len(content)):
        assert content[i]['content']['title'] == sorted_pdl_list[i]
    time.sleep(1)  

    filter = 'sort=date&downloadedContentState=complete'
    sort_date_downloadState_url = make_booking_filter_url(filter)
    response = call_ref_url("get", sort_date_downloadState_url)
    assert response.status_code == 200
    content = response.json()['content']
    dateTimeData = []
    for i in range(len(content)):
        d1 = datetime.datetime.strptime(
                content[i]['startDateTime'], "%Y-%m-%dT%H:%M:%SZ")
        dateTimeData.append(d1)    
    past = None

    for x in range(len(dateTimeData)):
        if(past):
            assert dateTimeData[x] >= past
        past = dateTimeData[x]
    

def test_PDL_filter_count_links():
    """
    Description: Validate the count and links
    """
    response = call_ref_url("get", PDL_url)

    assert response.status_code == 200
    assert response.json()["count"] == len(response.json()["content"])
    assert response.json()["_links"]["self"]["href"] in PDL_url




