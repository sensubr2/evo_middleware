import requests
from utils import *
import pytest
import json
import time
import datetime
import re
from playback_utils import *
from conftest import opts as config
from conftest import file_dir as test_home
from conftest import ref_version
from device_utils import get_STB_deviceId
from content_utils import *
from library_utils import *
from conftest import elk_endpoint, series_serviceId
import os


def setup_module():
    print "\n< Season event deletion > module level SETUP ..."
    global booked_ids, bookingSchema, data, planner_ref_schema, device_id
    
    # remove existing bookings
    delete_season_recordings()
    delete_season_bookings()
    
    region = 123
    booked_ids = []
    device_id = get_STB_deviceId()
    data = get_schedule_from_cmdc_season([series_serviceId], 1)
    if len(data) == 0:
        return False
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_bookings_bookingId_season'
    epstruct['method'] = ['delete']
    epstruct['queryParameters'] = ['deleteSeasonOption']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    print "\n< Season Booking & Planner > module level TEARDOWN ..."

    for i in booked_ids:
        response = call_ref_url(
            'delete',
            make_delete_url(i) +
            "/season?deleteSeasonOption=season")
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)


def book_season_future_event(id):
    # get content instance id for booking
    contentInstanceId = id

    # Generate the URL for season event booking and get the response
    body = {
        "contentInstanceId": contentInstanceId,
        "bookingType": "season"}
    response = call_ref_url('post', make_booking_url(), body)

    # asset post response of season event booking
    assert response.status_code == 201

    return response.json()['id']

def book_season_current_event():
    global contentInstanceId
    # get content instance id for booking
    contentInstanceId = data[data.keys()[0]][0]

    # Generate the URL for season event booking and get the response
    body = {
        "contentInstanceId": contentInstanceId,
        "bookingType": "season"}
    response = call_ref_url('post', make_booking_url(), body)

    # asset post response of season event booking
    assert response.status_code == 201

    # capture id to fetch season id
    booked_ids.append(response.json()['id'])

def get_seriesid(seriesstr):
    id = re.search('seriesid://(.+?)~signupid', seriesstr)
    if id:
        seriesId = id.group(1)
        return seriesId
    else:
        return '0'

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
@pytest.mark.sanity
class TestPlannerSeason_deletion:

    def test_planner_book_delete_seasonevent_using_signupid(self):
        delete_id = book_season_future_event(data[data.keys()[0]][2])
        response = call_ref_url('delete', make_delete_url(delete_id) + "/season?deleteSeasonOption=season")
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)
            booked_ids.append(delete_id)

        seasonId = get_seriesid(delete_id)
        param = "seasonId=" + seasonId
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 204

    def test_planner_book_delete_seasonevent_using_progid(self):
        delete_id = book_season_future_event(data[data.keys()[0]][2])
        seasonid = get_seriesid(delete_id)
        param = "seasonId=" + seasonid
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 200

        # deletion using prog id
        for obj in filter_response.json()['content']:
            i = obj['id']
            response = call_ref_url(
                'delete',
                make_delete_url(i) +
                "/season?deleteSeasonOption=season")
            if (response.status_code != 200):
                print "WARNING: Delete failed for id: " + str(i)

        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 204

    def test_to_check_retain_episode_seasondelete_signupid(self):
        delete_id = book_season_future_event(data[data.keys()[0]][2])
        sleep(5)
        response = call_ref_url('delete', make_delete_url(delete_id) + "/season?deleteSeasonOption=seasonBookings")
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(delete_id)
        sleep(5)
        # test to check for retain episode
        filter_response = call_ref_url(
            "get", make_booking_filter_url("embed=eventBooking&sort=-date&limit=255"))
        if filter_response.status_code == 200:
            for obj in filter_response.json()['content']:
                if (obj['content']['id'] != data[data.keys()[0]][2]):
                    print "Episode is not retained does not match"
            
    def test_to_check_retain_episode_seasondelete_progid(self):
        global booked_ids
        book_season_current_event()
        sleep(10)
        # deletion using prog id
        for i in booked_ids:
            seasonid = get_seriesid(i)
            param = "seasonId=" + seasonid
            print "param ::::", param
            filter_response = call_ref_url(
                "get", make_booking_filter_url(param))
            assert filter_response.status_code == 200
            progid = filter_response.json()['content'][0]['id']
            print "i value :::::", progid
            response = call_ref_url(
                'delete',
                make_delete_url(progid) +
                "/season?deleteSeasonOption=seasonBookings")
            if (response.status_code != 200):
                print "WARNING: Delete failed for id: " + str(i)

        sleep(5)
        # test to check for retain episode
        filter_response = call_ref_url(
            "get", make_booking_filter_url("embed=eventBooking&sort=date&limit=255"))
        assert filter_response.status_code == 200
        for obj in filter_response.json()['content']:
            if (obj['content']['id'] != contentInstanceId):
                print "Episode is not retained does not match"

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
class Test_Bookings_Delete_Error_Code:

    def test_library_booking_delete_already_deleted_id(self):
        #global booked_ids
        delete_id = book_season_future_event(data[data.keys()[0]][2])
        rs = call_ref_url("delete",
                          make_delete_url(str(delete_id)) + "/season?deleteSeasonOption=season")
        assert rs.status_code == 200
        rs = call_ref_url("delete",
                          make_delete_url(str(delete_id)) + "/season?deleteSeasonOption=season")
        assert rs.status_code == 404

    def test_library_booking_delete_single_invalid_signature(self):
        delete_id = book_season_future_event(data[data.keys()[0]][2])
        booked_ids.append(delete_id)
        url = make_base_url() + str("/agg/libraryzzz/bookings")
        delete_url = str(url) + "/" + str(delete_id) + \
            "/season?deleteSeasonOption=season"
        rs = call_ref_url("delete", delete_url)
        assert rs.status_code == 404

    def test_library_booking_delete_invalid_method(self):
        delete_id = book_season_future_event(data[data.keys()[0]][3])
        booked_ids.append(delete_id)
        rs = call_ref_url("options",
                          make_delete_url(str(delete_id)) + "/season?deleteSeasonOption=season")
        assert rs.status_code == 405
        rs = call_ref_url("put",
                          make_delete_url(str(delete_id)) + "/season?deleteSeasonOption=season")
        # validating as 400, because now we have PUT request for this endpoint
        assert rs.status_code == 400
