from time import sleep
import pytest
from utils import get_schema_path, call_ref_url, make_base_url
from conftest import file_dir as test_home
from conftest import ref_version
# import json
import datetime
from osn_utils import get_schedule_from_cmdc_OSN, convertCMDCtoDVB
from library_utils import make_booking_url, ref_planner_total_count, make_delete_url, delete_ongoing_future_bookings
from playback_utils import make_playout_url
from device_utils import get_STB_deviceId
from conftest import elk_endpoint
import os


__author__ = 'ssuansia'


def setup_module(module):
    print "\n\n< Booking & Delete > module level SETUP ..."
    global booked_ids, plannerSchema, data, filter_query, booking_object, device_Id
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    booked_ids = []
    plannerSchema = get_schema_path('libraryPlanner.json')
    data = get_schedule_from_cmdc_OSN(['103', '102'], 2)
    device_Id = get_STB_deviceId()

    filter_query = 'embed=eventBooking&sort=-date'

#     for service in data.keys():
    for content in data['102']:
        myFinalString = convertCMDCtoDVB(content)
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}

        response = call_ref_url('post', make_booking_url(), body)
        print response.json()

        if (response.status_code == 201):
            print "INFO: booking success: " + str(response.json()['id'])
            booked_ids.append(response.json()['id'])
        else:
            print "ERROR: unable to book id: " + str(content)
            print response.json()['errors']

    booking_object = ref_planner_total_count(filter_query)['item_list']

    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_bookings'
    epstruct['method'] = 'delete'
#     epstruct['queryParameters'] = ['reminderBooking',
#                            'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    print "\n\n< Booking & Delete > module level TEARDOWN ..."
    for i in booked_ids:
        print "Delete id: " + str(i)
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

class Test_Bookings_Delete_Success:
    @pytest.mark.sanity
    def test_delete_deleted_valid_id(self):
        delete_id = booked_ids[1]
        rs = call_ref_url("delete",
                          make_delete_url(str(delete_id)))
        assert rs.status_code == 200

    @pytest.mark.sanity
    def test_book_and_delete_future_valid_id(self):
        # book future event
        response = call_ref_url('put', make_playout_url(
            device_Id), {"id": "dvb://2c.c.67"})
        assert response.status_code == 200
        contentInstanceId = data['103'][3]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)
        # asset post response of event booking
        assert response.status_code == 201

        rs = call_ref_url("delete", make_delete_url(
            str(response.json()['id'])))
        assert rs.status_code == 200

    @pytest.mark.sanity
    def test_book_and_delete_ongoing_valid_id(self):
        # book future event
        contentInstanceId = data['103'][0]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)
        # asset post response of event booking
        assert response.status_code == 201

        rs = call_ref_url("delete", make_delete_url(
            str(response.json()['id'])))
        assert rs.status_code == 200

class Test_Bookings_Delete_Error_Code:

    def test_library_booking_delete_single_invalid_id(self):
        assert len(booked_ids) > 0
        delete_id = booked_ids[0] + str("_xyz")
        rs = call_ref_url("delete", make_delete_url(str(delete_id)))
        assert rs.status_code == 404

    def test_library_booking_delete_single_invalid_signature(self):
        url = make_base_url() + str("/agg/libraryzzz/bookings")
        assert len(booked_ids) > 0
        delete_id = booked_ids[3]
        delete_url = str(url) + "/" + str(delete_id)
        rs = call_ref_url("delete", delete_url)
        assert rs.status_code == 404

    def test_library_booking_delete_already_deleted_id(self):
        delete_id = booked_ids[1]
        rs = call_ref_url("delete",
                          make_delete_url(str(delete_id)))
        assert rs.status_code == 404

    def test_library_booking_delete_invalid_method(self):
        delete_id = booked_ids[2]
        rs = call_ref_url("options",
                          make_delete_url(str(delete_id)))
        assert rs.status_code == 405
