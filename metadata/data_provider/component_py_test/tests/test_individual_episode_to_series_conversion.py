from library_utils import make_booking_filter_url, make_booking_url, make_delete_url, make_reminder_url, delete_season_bookings, delete_season_recordings, delete_ongoing_future_bookings
from content_utils import get_schedule_from_cmdc_season, get_contentInstance_resource_url
from device_utils import get_STB_deviceId
from utils import call_ref_url, get_schema_path, validate_json_draft4
import pytest
import json
import time
import urllib
from time import sleep
from conftest import series_serviceId

"""
PreCondition:
No schedule events available in planner
"""


def setup_module():
    print "Module level setup for individual episode to series conversion\n"
    global booked_ids, ongoing_contentInstanceId, schedule_contentInstanceId, ongoing_series_response, schedule_series_response, standalone_id, schedule_contentInstanceId, contentInstanceId, schedule_series_id, ongoing_series_id
    booked_ids = []

    # remove existing bookings
    delete_ongoing_future_bookings()
    delete_season_recordings()
    delete_season_bookings()
    
    response = call_ref_url(
        "get", make_booking_filter_url("bookingType=event"))
    if (response.status_code == 200):
        standalone_id = str(response.json()['content'][0]['content']['id'])

    data = get_schedule_from_cmdc_season([series_serviceId], 12)
    contentInstanceId = data[data.keys()[0]][2]

    # Book an ongoing series individual episode
    ongoing_contentInstanceId = data[data.keys()[0]][0]

    response = call_ref_url(
        "get", get_contentInstance_resource_url(ongoing_contentInstanceId))
    ongoing_series_id = response.json()['content']['seasonId']

    # Generate the URL for season event booking and get the response
    body = {
        "contentInstanceId": ongoing_contentInstanceId,
        "bookingType": "event"}
    response = call_ref_url('post', make_booking_url(), body)

    # asset status code of episode booking
    assert response.status_code == 201
    booked_ids.append(response.json()['id'])
    time.sleep(2)

    body = {
        "contentInstanceId": ongoing_contentInstanceId,
        "bookingType": "season"}
    ongoing_series_response = call_ref_url('post', make_booking_url(), body)

    # Book an schedule series individual episode
    schedule_contentInstanceId = data[data.keys()[0]][1]

    # Generate the URL for season event booking and get the response
    body = {
        "contentInstanceId": schedule_contentInstanceId,
        "bookingType": "event"}
    response = call_ref_url('post', make_booking_url(), body)

    # asset status code of episode booking
    assert response.status_code == 201
    booked_ids.append(response.json()['id'])
    time.sleep(2)

    body = {
        "contentInstanceId": schedule_contentInstanceId,
        "bookingType": "season"}
    schedule_series_response = call_ref_url('post', make_booking_url(), body)

    response = call_ref_url(
        "get", get_contentInstance_resource_url(schedule_contentInstanceId))
    schedule_series_id = response.json()['content']['seasonId']


def teardown_module():
    print "Module level teardown for individual episode to series conversion\n"
    for i in booked_ids:
        response = call_ref_url(
            'delete',
            make_delete_url(i) +
            "/season?deleteSeasonOption=season")
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)


class Test_series_conversion:
    """
    To validate the following scenarios
    1. Response status code of ongoing episode to series conversion
    2. Response status code of schedule episode to series conversion
    3. Schema validation of series conversion
    4. Mandatory fields in response
    """
    @pytest.mark.sanity
    def test_conversion_of_ongoing_episode_to_series(self):
        # asset status code of episode booking
        assert ongoing_series_response.status_code == 201

    @pytest.mark.sanity
    def test_conversion_of_schedule_episode_to_series(self):
        # asset status code of episode booking
        assert schedule_series_response.status_code == 201

    @pytest.mark.sanity
    def test_validate_response_scheme_after_conversion(self):
        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("booking.json"), ongoing_series_response.json())

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("booking.json"), schedule_series_response.json())

    def test_validate_mandatory_fields_in_response(self):
        # assert mandatory fields in ongoing series response
        assert urllib.quote_plus(
            "seriesid") in ongoing_series_response.json()['id']
        assert ongoing_series_response.json()['bookingType'] == "season"
        assert get_STB_deviceId() in ongoing_series_response.json()[
            'targetDevices']
        assert ongoing_series_response.json(
        )['created'] is not None, "ERROR: Created datetime is not available"
        assert ongoing_series_response.json(
        )['lastModified'] is not None, "ERROR: Last modified datetime is not available"
        assert ongoing_series_response.json()['_links']['seasonBooking'][
            'href'] is not None
#         assert ongoing_series_response.json()['_links']['seasonBooking']['href'] == "/agg/library/bookings/" + urllib.quote_plus(ongoing_series_response.json()['id'])

        # assert mandatory fields in schedule series response
        assert urllib.quote_plus(
            "seriesid") in schedule_series_response.json()['id']
        assert schedule_series_response.json()['bookingType'] == "season"
        assert get_STB_deviceId() in schedule_series_response.json()[
            'targetDevices']
        assert schedule_series_response.json(
        )['created'] is not None, "ERROR: Created datetime is not available"
        assert schedule_series_response.json(
        )['lastModified'] is not None, "ERROR: Last modified datetime is not available"
        assert schedule_series_response.json()['_links'][
            'seasonBooking'] is not None
#         assert schedule_series_response.json()['_links']['seasonBooking']['href'] == "/agg/library/bookings/" + urllib.quote_plus(schedule_series_response.json()['id'])

    def test_season_availablility_in_planner(self):
        response = call_ref_url(
            "get", make_booking_filter_url(
                "seasonId=" + ongoing_series_id))
        assert response.status_code == 200

        response = call_ref_url(
            "get", make_booking_filter_url(
                "seasonId=" + schedule_series_id))
        assert response.status_code == 200


class Test_series_conversion_with_invalid_data:
    """
    To validate the following scenarios
    1. Conversion of standalone event
    2. Conversion of series event
    3. Conversion with invalid method
    """

    def test_conversion_with_invalid_booking_id(self):
        body = {
            "contentInstanceId": standalone_id,
            "bookingType": "season"}
        response = call_ref_url('post', make_booking_url(), body)

        assert response.status_code == 400

    def test_conversion_with_series_booking_id(self):
        body = {
            "contentInstanceId": schedule_contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('post', make_booking_url(), body)

        assert response.status_code == 403

    def test_conversion_with_invalid_method(self):
        body = {
            "contentInstanceId": schedule_contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url('put', make_booking_url(), body)

        assert response.status_code == 405
