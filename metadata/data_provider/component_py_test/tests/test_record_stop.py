import pytest
import requests
import json
import datetime
from utils import *
from playback_utils import *
from device_utils import get_STB_deviceId
from content_utils import *
from library_utils import *
from channel_utils import *
from conftest import elk_endpoint
import os


"""
pre condition - service dvb://ac.1.1 is available, schedule available on this service
				No recording/schedule recording is there
				Non zero EGT
"""
def setup_module(module):
    print "\n< Recording stop > module level SETUP ..."
    global booked_ids, stop_url
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    booked_ids = []
    eventInstanceId = []
    device_Id = get_STB_deviceId()
    playout_url = make_playout_url(device_Id)
    body = {"id": "dvb://ac.1.1"}
    response = call_ref_url('put', playout_url, body)
    # response = requests.put(playout_url, json.dumps(
    #    {"id": "dvb://ac.1.1"}))
    assert response.status_code == 200
    stop_url = "recordingState/inProgress/"
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 1)
    # book current and future event
    eventInstanceId.append(data[data.keys()[0]][0])
    eventInstanceId.append(data[data.keys()[0]][2])
    for instanceId in eventInstanceId:
        body = {
            "contentInstanceId": instanceId,
            "bookingType": "event"
        }
        #response = ref_post_url_with_body(make_booking_url(), body)
        response = call_ref_url('post', make_booking_url(), body)
        if (response.status_code == 201):
            print "INFO: booking success: " + str(response.json()['id'])
            booked_ids.append(response.json()['id'])
        else:
            print "ERROR: unable to book id: " + str(instanceId)
            print response.json()['errors']

        epstruct = {}
        epstruct[
            'endpoint'] = 'agg_library_bookings_recordingState_inProgress_ongoingRecordId'
        epstruct['method'] = ['delete']
        epstruct['queryParameters'] = []
        elk_endpoint.update_report(os.path.basename(__file__), epstruct)

def teardown_module(module):
    print "\n< Recording stop > module level TEARDOWN ..."
    for bookingID in booked_ids:
        print "Delete id: " + str(bookingID)
        response = call_ref_url('delete', make_delete_url(bookingID))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(bookingID)

class TestRecording_stop:

    def test_stop_recording_method_put_invalid(self):
        print "\n Stop recording with invalid method"
        planner_response = call_ref_url(
            'put', make_delete_url(
                stop_url + booked_ids[0]))
        assert planner_response.status_code == 405
        # assert error ID is created
        assert planner_response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert planner_response.json()[
            'id'] == "METHOD_NOT_ALLOWED"

        # assert error ID message is created
        assert planner_response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The request method is not supported"
        assert error in planner_response.json()['errors']

    def test_stop_recording_method_get_invalid(self):
        print "\n Stop recording with invalid method"
        planner_response = call_ref_url(
            'get', make_delete_url(
                stop_url + booked_ids[0]))
        assert planner_response.status_code == 500

    def test_stop_recording_method_post_invalid(self):
        print "\n Stop recording with invalid method"
        planner_response = call_ref_url(
            'post', make_delete_url(
                stop_url + booked_ids[0]))
        assert planner_response.status_code == 405

    def test_stop_recording_request_invalid(self):
        print "\n Stop recording with invalid request"
        planner_response = call_ref_url(
            'delete', make_delete_url(
                stop_url + "xyz"))
        assert planner_response.status_code == 404
        # assert error ID is created
        assert planner_response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert planner_response.json()[
            'id'] == "RESOURCE_NOT_FOUND"

        # assert error ID message is created
        assert planner_response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The server has not found anything matching the Request-URI"
        assert error in planner_response.json()['errors']

    def test_stop_recording_with_no_booked_id(self):
        print "\n Stop recording with invalid request"
        planner_response = call_ref_url('delete', make_delete_url(stop_url))
        assert planner_response.status_code == 404
        # assert error ID is created
        assert planner_response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert planner_response.json()[
            'id'] == "RESOURCE_NOT_FOUND"

        # assert error ID message is created
        assert planner_response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The server has not found anything matching the Request-URI"
        assert error in planner_response.json()['errors']

    def test_stop_recording_with_badUrl(self):
        print "\n Stop recording with invalid request"
        planner_response = call_ref_url(
            'delete', make_delete_url(
                "recordingState/inProgrrrr/" + booked_ids[0]))
        assert planner_response.status_code == 404
        # assert error ID is created
        assert planner_response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert planner_response.json()[
            'id'] == "RESOURCE_NOT_FOUND"

        # assert error ID message is created
        assert planner_response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The server has not found anything matching the Request-URI"
        assert error in planner_response.json()['errors']
    
    @pytest.mark.sanity
    def test_stop_ongoing_recording(self):
        print "\n Stop ongoing recording"
        sleep(3)
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        planner_response = call_ref_url(
            'delete', make_delete_url(
                stop_url + booked_ids[0]))
        assert planner_response.status_code == 200
        sleep(3)
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 204
    
    @pytest.mark.sanity
    def test_stop_stopped_recording(self):
        print "\n Stop already stopped recording"
        planner_response = call_ref_url(
            'delete', make_delete_url(
                stop_url + booked_ids[0]))
        assert planner_response.status_code == 403
        # assert error ID is created
        assert planner_response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert planner_response.json()[
            'id'] == "FORBIDDEN_REASON_OPERATION_NOT_SUPPORTED"

        # assert error ID message is created
        assert planner_response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The operation is not supported"
        assert error in planner_response.json()['errors']
    
    @pytest.mark.sanity
    def test_stop_future_recording(self):
        print "\n Stop future recording"
        planner_response = call_ref_url(
            'delete', make_delete_url(
                stop_url + booked_ids[1]))
        assert planner_response.status_code == 403
        # assert error ID is created
        assert planner_response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert planner_response.json()[
            'id'] == "FORBIDDEN_REASON_OPERATION_NOT_SUPPORTED"

        # assert error ID message is created
        assert planner_response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The operation is not supported"
        assert error in planner_response.json()['errors']
