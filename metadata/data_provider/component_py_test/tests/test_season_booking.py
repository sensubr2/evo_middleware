import requests
from utils import *
import pytest
import json
import time
import datetime
from playback_utils import *
from conftest import opts as config
from conftest import file_dir as test_home
from conftest import ref_version
# from conftest import device_id
from device_utils import get_STB_deviceId
from content_utils import *
from library_utils import *
from conftest import elk_endpoint, series_serviceId
import os


def setup_module():
    print "\n< Season Booking & Planner > module level SETUP ..."
    global booked_ids, bookingSchema, data, EventToBook
    region = 123
    booked_ids = []
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    delete_season_recordings()
    delete_season_bookings()
    
    bookingSchema = get_schema_path('booking.json')
    plannerSchema = get_schema_path('libraryPlanner.json')
    device_Id = get_STB_deviceId()
    playout_url = make_playout_url(device_Id)
    body={"id": series_serviceId}
    response = call_ref_url('put',playout_url,body)
    assert response.status_code == 200
    data = get_schedule_from_cmdc_season([series_serviceId],1)
    if len(data) == 0:
        return False
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_bookings'
    epstruct['method'] = ['post']
    epstruct['queryParameters'] = ['bookingType','id']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)
    

def teardown_module(module):
    print "\n< Season Booking & Planner > module level TEARDOWN ..."
    delete_seriesid(booked_ids[0])

def delete_seriesid(seriesstr):
    print "\n< Season Booking & Planner > module level TEARDOWN ..."
    for i in booked_ids:
        response = call_ref_url('delete', make_delete_url(i) + "/season?deleteSeasonOption=season")
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

@pytest.mark.skipif(setup_module()==False, reason="setup module failed")			
@pytest.mark.sanity
class TestSeasonBooking:

    def test_seasonbooking_success_schemaValidation(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        #response = call_ref_url('post',make_booking_url(),body)
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of season event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("booking.json"), response.json())

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_seasonbooking_failure_schemaValidation(self):
        global JsonLoad, data, EventToBook
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for season event booking and get the response
        body = {
                "contentInstanceId": contentInstanceId,
                "bookingType": "season"}
        #response = call_ref_url('post',make_booking_url(),body)
        response = call_ref_url('post',make_booking_url(),body)
        
        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # book an already existing record
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of season event booking failure
        assert response.status_code == 403

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("error.json"), response.json())

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_seasonbookingType(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        #response = call_ref_url('post',make_booking_url(),body)
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of season event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert booking type is same as posted
        assert response.json()['bookingType'] == "season"

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_seasonbookRecordTwice_checkForError403(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        #response = call_ref_url('post',make_booking_url(),body)
        response = call_ref_url('post',make_booking_url(),body)
        
        # asset post response of season event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # book an already existing record
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking failure
        assert response.status_code == 403

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()[
            'id'] == "FORBIDDEN_REASON_RESOURCE_ALREADY_EXIST"

        # assert error ID message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The event is already booked"
        assert error in response.json()['errors']

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_seasonbook_prefixXtoContentID_checkForError400(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": "S" + contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 400

        # assert error Message ID
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert error in response.json()['errors']

    def test_to_check_seasonbookingID_isCreated(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of season event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert booking ID is created
        assert response.json()[
         'id'] is not None, "ERROR: Booking ID is not created"

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_eventBooking_href(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of season event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert seasonBooking href is created
        assert response.json()['_links'][
            'seasonBooking'] is not None, "ERROR: Event booking href is not available"

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_recordingContentState(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert record content state is available
        assert response.json()[
            'recordingContentState'] is not None, "ERROR: recordingContentState is not available"
        assert response.json()["recordingContentState"] == 'empty'

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_recordingState_futureEvent(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert recordingState in planner
        assert response.json()['recordingState'] == "notStarted"

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_recordingState_ongoingseasonEvent(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][0]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201
        sleep(5)

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert recordingState in planner
        assert response.json()['recordingState'] == "inProgress"

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def no_test_to_check_targetDevices_isAvailable(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert targetDevices is available
        assert response.json()[
            'targetDevices'] is not None, "ERROR: targetDevices is not available"
        targetDevicesId = get_STB_deviceId()

        #assert response.json()['targetDevices'] == targetDevicesId
        assert targetDevicesId in response.json()['targetDevices']

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_createdDate_isAvailable(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for seasonevent booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert created datetime is not null
        assert response.json()[
            'created'] is not None, "ERROR: Created datetime is not available"

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_lastModifiedDate_isAvailable(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for seasonevent booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert modified datetime is not null
        assert response.json()[
            'lastModified'] is not None, "ERROR: Last modified datetime is not available"

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])


    def test_to_check_seasonbooking_is_done_for_same_contentInstanceID(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for seasonevent booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert modified datetime is not null
        assert response.json()[
            'contentInstanceId'] is not None, "ERROR: ContentInstanceId is not available"
        resContentInstanceId = response.json()['contentInstanceId']

        assert resContentInstanceId == contentInstanceId

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_contentInstanceId_isMandatory_fields_for_seasonbooking(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for seasonevent booking and get the response
        body = {
            "contentInstanceId": contentInstanceId}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 400

    def test_to_check_bookingType_isMandatory_fields_for_seasonbooking(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for seasonevent booking and get the response
        body = {
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 400

    def test_to_check_put_request_on_bookingURL(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for seasonevent booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('put', make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 405

    def test_to_check_bookingTypeIsPresentInPlanner(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for seasonevent booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])
        # assert booking type is same as posted
        assert response.json()[
            'bookingType'] == "season", "ERROR: Booking type is not same as posted"

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_title_isAvailableInPlanner(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for seasonevent booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert booking is available in planner
        res = call_ref_url('get',make_planner_url())
        count = res.json()['count']
        assert res.json()['content'][
            count - 1]['content']['title'] is not None, "ERROR: Title is not available"

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_durationIsPresentInPlanner(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert booking is available in planner
        res = call_ref_url('get',make_planner_url())
        count = res.json()['count']
        assert res.json()['content'][
            count - 1]['content']['duration'] is not None, "ERROR: Duration is not available"
        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])

    def test_to_check_invalidpayloadSyntax(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the URL for seasonevent booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season" + ","}
        response = call_ref_url('post',make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 400

    def test_to_check_seasonbookingWithOptionalParameters(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]
        target = []
        target.insert(0, get_STB_deviceId())
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season",
            "targetDevices": target,
            "conflictDetectOption": "none"}

        response = call_ref_url('post',make_booking_url(),body)
        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # Cleaning up the series booking
        delete_seriesid(booked_ids[0])
