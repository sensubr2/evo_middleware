import pytest
import requests
import json
import time
import datetime
import re
from conftest import *
from utils import *
from playback_utils import *
from library_utils import *
from content_utils import *
import urllib
from device_utils import get_STB_deviceId
from conftest import elk_endpoint
import os

# setup and teardown fixtures

def setup_module(module):
    print "\n< Reminder Booking & Planner > module level SETUP ..."
    global booked_ids, reminderSchema, data, booking_response, booking_object, url
    
    # remove existing bookings
    delete_reminder_bookings()
    
    booked_ids = []
    reminderSchema = get_schema_path('reminder.json')
    plannerSchema = get_schema_path('libraryPlanner.json')
    data = get_schedule_from_cmdc(['dvb://ac.2.2'], 5)
    url = make_reminder_url() + "/"

    epstruct = {}
    epstruct['endpoint'] = 'agg_library_reminders_reminderId'
    epstruct['method'] = ['delete']
    epstruct['queryParameters'] = []
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

def teardown_module(module):
    print "\n< Reminder Booking & Planner > module level TEARDOWN ..."
    for i in booked_ids:
        print "Delete id: " + str(i)
        response = call_ref_url('delete', url + str(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

def book_reminder_event():
    # get content instance id for booking
    contentInstanceId = data[data.keys()[0]][3]

    # Generate the URL for event booking and get the response
    body = {
        "contentInstanceId": contentInstanceId,
        "bookingType": "event"}
    response = call_ref_url('post', make_reminder_url(), body)

    # asset post response of event booking
    assert response.status_code == 201

    # capture id to fetch booking id
    booked_ids.append(response.json()['id'])

@pytest.mark.sanity
class TestReminder_deletion:

    def test_reminder_event_delete_using_valid_id(self):
        # Booking an event for reminder
        book_reminder_event()
        # delete an reminder event using booking id
        for i in booked_ids:
            print "Delete id: " + str(i)
            response = call_ref_url('delete', url + str(i))
            if (response.status_code != 200):
                print "WARNING: Deletion of reminder failed for id: " + str(i)
        reminderid = booked_ids[0]
        filter_response = call_ref_url(
            "get", make_planner_url() + "?limit=255")
        if (filter_response.status_code == 200):
            for obj in filter_response.json()['content']:
                assert reminderid != obj["id"]

                # cleaning the list
        del booked_ids[:]

    def test_reminder_event_delete_using_invalid_id(self):
        # Booking an event for reminder
        book_reminder_event()
        # delete an reminder event using booking id
        for i in booked_ids:
            print "Delete id: " + str(i)
            response = call_ref_url('delete', url + str(i) + "abc")
            assert response.status_code == 404

    def test_reminder_event_already_deleted_valid_id(self):
        # delete an reminder event twice
        delete_id = booked_ids[0]
        print "Delete id: " + str(delete_id)
        response = call_ref_url('delete', url + str(delete_id))
        if (response.status_code != 200):
            print "WARNING: Deletion of reminder failed for id: " + str(delete_id)
        response = call_ref_url('delete', url + str(delete_id))
        assert response.status_code == 404

        reminderid = booked_ids[0]
        filter_response = call_ref_url(
            "get", make_planner_url() + "?limit=255")
        if (filter_response.status_code == 200):
            for obj in filter_response.json()['content']:
                assert reminderid != obj["id"]

        # cleaning the list
        del booked_ids[:]

    def test_record_event_delete_using_reminder_delete(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}

        response = call_ref_url('post', make_booking_url(), body)
        # asset post response of event booking
        assert response.status_code == 201

        # capture id to fetch booking id
        booked_ids.append(response.json()['id'])

        # delete an booked event using reminder delete
        for i in booked_ids:
            print "Delete id: " + str(i)
            response = call_ref_url('delete', url + str(i))
            assert response.status_code == 403

            rs = call_ref_url("delete", make_delete_url(str(i)))
            assert rs.status_code == 200

        # cleaning the list
        del booked_ids[:]

    def test_reminder_event_delete_using_invalid_signature(self):
        # Booking an event for reminder
        book_reminder_event()
        url = make_base_url() + str("/agg/libraryzzz/reminders")
        assert len(booked_ids) > 0
        delete_id = booked_ids[0]
        delete_url = str(url) + "/" + str(delete_id)
        rs = call_ref_url("delete", delete_url)
        assert rs.status_code == 404

    def test_reminder_event_delete_using_invalid_method(self):
        delete_id = booked_ids[0]
        rs = call_ref_url("options", url + str(delete_id))
        assert rs.status_code == 405
        rs = call_ref_url("put", url + str(delete_id))
        assert rs.status_code == 405

    def test_reminder_event_delete_using_bookingdelete(self):
        delete_id = booked_ids[0]
        rs = call_ref_url("delete",
                          make_delete_url(str(delete_id)))
        assert rs.status_code == 403
