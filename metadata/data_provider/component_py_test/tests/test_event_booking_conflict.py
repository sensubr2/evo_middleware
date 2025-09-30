from utils import *
import json
import time
import datetime
from conftest import opts as config
from content_utils import get_schedule_from_cmdc
from library_utils import make_delete_url, make_booking_url, make_booking_url_with_conflict, make_planner_url, get_contentObject_from_planner_list, ref_planner_total_count, delete_ongoing_future_bookings
from device_utils import get_STB_deviceId
from conftest import elk_endpoint
import os


def setup_module(module):
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is event booking module level setup ..."
    global booked_ids, data
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    booked_ids = []
    data = get_schedule_from_cmdc(['dvb://ac.1.1', 'dvb://ac.1.3', 'dvb://ac.2.c9'], 2)

    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = ['/agg/library/bookings']
    epstruct['method'] = ['post']
#     epstruct['queryParameters'] = ['reminderBooking',
#                            'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is event booking module level teardown ..."
    for i in booked_ids:
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

class TestBookingConflict:
    @pytest.mark.sanity
    def test_booking_conflict(self):
        # get content instance id for booking
        contentInstanceId1 = data[data.keys()[0]][2]
        contentInstanceId2 = data[data.keys()[1]][2]
        contentInstanceId3 = data[data.keys()[2]][2]

        # Generate the URL for event booking and get the response
        body1 = {
            "contentInstanceId": contentInstanceId1,
            "bookingType": "event",
            "conflictDetectOption":"manual",
            "targetDevices":["PVR"]
        }

        body2 = {
            "contentInstanceId": contentInstanceId2,
            "bookingType": "event",
            "conflictDetectOption":"manual",
            "targetDevices":["PVR"]
        }

        body3 = {
            "contentInstanceId": contentInstanceId3,
            "bookingType": "event",
            "conflictDetectOption": "manual",
            "targetDevices": ["PVR"]
        }

        response1 = call_ref_url('post', make_booking_url_with_conflict(), body1)
        time.sleep(1)

        # asset post response of event booking
        assert response1.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response1.json()['id'])

        # Validate the schema of the JSON response


        response2 = call_ref_url('post', make_booking_url_with_conflict(), body2)
        time.sleep(1)

        assert response2.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response2.json()['id'])

        # Validate the schema of the JSON response

        response3 = call_ref_url('post', make_booking_url_with_conflict(), body3)
        time.sleep(1)

        assert response3.status_code == 409
        assert validate_json_draft4(
            get_schema_path("bookingconflict.json"), response3.json())

        assert response3.json()["conflicts"][0]["booking"]["contentInstanceId"] == contentInstanceId1
        assert response3.json()["conflicts"][1]["booking"]["contentInstanceId"] == contentInstanceId2

        # Validate the schema of the JSON response


    def test_book_with_conflict_checkForError400(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[1]][3]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event",
            "conflictDetectOption": "manual",
            "targetDevices": ["PVR"]
            }
        response = call_ref_url('post', make_booking_url_with_conflict()+"a", body)

        # asset post response of event booking
        assert response.status_code == 400
