import pytest
from conftest import file_dir as test_home
from conftest import ref_version, series_serviceId
from utils import get_schema_path
from library_utils import *
from content_utils import *
import time
import datetime


def setup_module(module):

    print "\n\n< Retain Season bookings > module level SETUP ..."
    global contentInstanceId1, contentInstanceId2, booked_event_id, booked_series_id, series_id
    delete_season_bookings()
    delete_season_recordings()
    
    duration_in_hr=1
    service_arr=[series_serviceId]
    series = get_series_id_schedule_from_cmdc_season(service_arr, duration_in_hr)

    contentInstanceId1 = series[1][series[1].keys()[0]][0]
    print "The 1st id ", contentInstanceId1
    contentInstanceId2 = series[1][series[1].keys()[0]][1]
    print "The 2nd id ", contentInstanceId2
    series_id = series[0][0]

    # Book an event of series1
    body = {
        "contentInstanceId": contentInstanceId1,
        "bookingType": "event"}
    response = call_ref_url("post", make_booking_url(), body)
    assert response.status_code == 201
    booked_event_id = response.json()['id']

    time.sleep(2)

    # Book the entire series belonging of above booked event
    body = {
        "contentInstanceId": contentInstanceId2,
        "bookingType": "season"}
    response = call_ref_url("post", make_booking_url(), body)
    assert response.status_code == 201
    booked_series_id = response.json()['id']

    time.sleep(2)


def teardown_module(module):
    print "\n\n< DeleteRecordings > module level TEARDOWN ..."
    # Delete all the episodes of series booking

    response = call_ref_url(
        'delete',
        make_delete_url(booked_series_id) +
        "/season?deleteSeasonOption=season")
    if (response.status_code != 200):
        print "WARNING: Delete failed for id: " + str(booked_series_id)



class TestRetainSeasonBookings:
    """
    Class Name: test_retain_season_bookings
    Description:
        - Delete a standalone event
        - Delete a standalone event from season (booked as event)
        - Delete the seasonlinked in progress recording
        - Delete the seasonlinked completed recording
        - delete Recordings using booked_series_id
        - Check for deleteRecordings=false
        - Check with wrong booking id
        - Check deleteRecording with no true or false
        - Check deleteRecording with uppercase TRUE
        - Check deleteRecording with special characters
        - Check with wrong query
        - Check with wrong path
        - Check with wrong method
    """

    def test_retain_season_bookings_with_standalone(self):
        # Delete a standalone event.
        response = call_ref_url(
            "put",
            make_delete_url(booked_event_id) +
            "/season?deleteRecordings=true")
        assert response.status_code == 404

    @pytest.mark.sanity
    def test_retain_season_bookings_with_standalone_recording(self):
        # Delete standalone recording booked as event

        contentinstance_url = get_contentInstance_resource_url(booked_event_id)
        response = call_ref_url('get', contentinstance_url)
        assert response.status_code == 200
        assert response.json()['booking']['recordingState'] == 'inProgress'

        time.sleep(10)

        stop_url = "recordingState/inProgress/"
        response = call_ref_url(
            'delete', make_delete_url(
                stop_url + booked_event_id))
        assert response.status_code == 200

        time.sleep(2)

        contentinstance_url = get_contentInstance_resource_url(booked_event_id)
        response = call_ref_url('get', contentinstance_url)
        assert response.status_code == 200

        # standalone recording doesn't get deleted so expected response status
        # code 404
        response = call_ref_url(
            "put",
            make_delete_url(booked_event_id) +
            "/season?deleteRecordings=true")
        assert response.status_code == 404

        contentinstance_url = get_contentInstance_resource_url(booked_event_id)
        response = call_ref_url('get', contentinstance_url)
        assert response.status_code == 200

        response = call_ref_url('delete', make_delete_url(booked_event_id))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(booked_event_id)

    @pytest.mark.sanity
    def test_retain_season_bookings_with_seasonlinked_recording_inprogress(
            self):
        # Delete the seasonlinked in progress recording

        body = {
            "contentInstanceId": contentInstanceId1,
            "bookingType": "season"}
        response = call_ref_url('post', make_booking_url(), body)
        assert response.status_code == 201

        booked_seasonlinked_id = response.json()['id']

        time.sleep(5)

        filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress&seasonId=' + \
            str(series_id)
        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert response.status_code == 200

        booked_event_id = response.json()['content'][0]['id']
        # seasonlinked recording in progress gets deleted so expected response
        # status code 200
        response = call_ref_url(
            "put",
            make_delete_url(booked_seasonlinked_id) +
            "/season?deleteRecordings=true")
        assert response.status_code == 200

        time.sleep(4)

        filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress&seasonId=' + \
            str(series_id)

        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        if response.status_code == 200:
            for obj in response.json()['content']:
                assert booked_event_id != obj["id"]

        response = call_ref_url(
            "delete",
            make_delete_url(booked_seasonlinked_id) +
            "/season")
        assert response.status_code == 200

        time.sleep(2)

    @pytest.mark.sanity
    def test_retain_season_bookings_with_seasonlinked_recording_ended(self):
        # Delete the seasonlinked ended recording

        body = {
            "contentInstanceId": contentInstanceId1,
            "bookingType": "season"}
        response = call_ref_url('post', make_booking_url(), body)
        assert response.status_code == 201

        booked_seasonlinked_id = response.json()['id']

        time.sleep(10)

        filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress&seasonId=' + \
            str(series_id)
        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert response.status_code == 200

        booked_event_id = response.json()['content'][0]['id']
        time.sleep(5)
        stop_url = "recordingState/inProgress/"
        response = call_ref_url(
            'delete', make_delete_url(
                stop_url + booked_event_id))
        assert response.status_code == 200

        time.sleep(2)
        contentinstance_url = get_contentInstance_resource_url(booked_event_id)
        response = call_ref_url('get', contentinstance_url)
        assert response.status_code == 200

        assert response.json()['booking']['recordingState'] == 'ended'

        # seasonlinked recording completed gets deleted so expected response
        # status code 200
        response = call_ref_url(
            "put",
            make_delete_url(booked_seasonlinked_id) +
            "/season?deleteRecordings=true")
        assert response.status_code == 200

        time.sleep(5)

        filter_query = 'bookingType=event&embed=eventBooking&recordingState=ended&seasonId=' + \
            str(series_id)

        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        if response.status_code == 200:
            for obj in response.json()['content']:
                assert booked_event_id != obj["id"]

    def test_retain_season_bookings_with_false(self):
        # Check for deleteRecordings=false
        response = call_ref_url(
            "put",
            make_delete_url(booked_series_id) +
            "/season?deleteRecordings=false")
        assert response.status_code == 204

    def test_retain_season_bookings_with_wrong_booked_series_id(self):
        # Check with wrong booking id
        wrongbooked_series_id = 12345
        response = call_ref_url(
            "put",
            make_delete_url(wrongbooked_series_id) +
            "/season?deleteRecordings=true")
        assert response.status_code == 404

    def test_retain_season_bookings_with_no_value(self):
        # Check deleteRecording with no true or false.
        response = call_ref_url(
            "put",
            make_delete_url(booked_series_id) +
            "/season?deleteRecordings=")
        assert response.status_code == 400

    def test_retain_season_bookings_with_uppercase(self):
        # Check deleteRecording with uppercase TRUE
        response = call_ref_url(
            "put",
            make_delete_url(booked_series_id) +
            "/season?deleteRecordings=TRUE")
        assert response.status_code == 400

    def test_retain_season_bookings_with_specialchar(self):
        # Check deleteRecording with special characters
        response = call_ref_url(
            "put",
            make_delete_url(booked_series_id) +
            "/season?deleteRecordings=#$%@@")
        assert response.status_code == 400

    def test_retain_season_bookings_with_wrong_query(self):
        # Check with wrong query
        response = call_ref_url(
            "put",
            make_delete_url(booked_series_id) +
            "/season?delRecordings=true")
        assert response.status_code == 400

    def test_retain_season_bookings_with_wrong_path(self):
        # Check with wrong path
        response = call_ref_url(
            "put",
            make_delete_url(booked_series_id) +
            "/xyz?deleteRecordings=true")
        assert response.status_code == 404

    def test_retain_season_bookings_with_wrong_method(self):
        # Check with wrong method
        response = call_ref_url(
            "post",
            make_delete_url(booked_series_id) +
            "/season?deleteRecordings=true")
        assert response.status_code == 405
