import requests
from utils import *
import pytest
import json
import time
import datetime
import re
from library_utils import *
from conftest import ref_version
from pprint import pprint
import urllib2
from conftest import elk_endpoint, series_serviceId
import os


"""
Pre-Condition:
No ongoing and scheduled series episodes should be present
"""


def setup_module(module):
    print "Season collapse setup module"
    global booked_event_id, booked_series_ids, series_count, series_ids, standalone_event_count, planner_count, vod_count
    delete_season_bookings()
    delete_season_recordings()
    duration_in_hr = 2
    service_arr = series_serviceId
    series_ids = []
    series1 = []
    series2 = []
    series3 = []
    series_count = 0
    standalone_event_count = 0
    planner_count = 0
    vod_count = 0

    booked_series_ids = []
    # get default planner count
    planner_response = call_ref_url(
        "get", make_booking_filter_url("limit=255&bookingType=event"))
    if planner_response.status_code == 200:
        standalone_event_count = planner_response.json()['total']

    planner_response = call_ref_url(
        "get", make_booking_filter_url("bookingType=vod&limit=255"))
    if planner_response.status_code == 200:
        vod_count = planner_response.json()['total']

    epoch_from_time = int(time.mktime(datetime.datetime.now().
                                      timetuple()) * 1000)

    epoch_to_time = int(time.mktime((datetime.datetime.now() +
                                     datetime.timedelta(hours=duration_in_hr)).
                                    timetuple()) * 1000)

    cmdc_url = make_base_url() + '/cmdc/services/schedule/' +\
        str(epoch_from_time) + '~' + str(epoch_to_time) +\
        '?region=123&serviceList=' + str(service_arr)

    # Capture all the seriesId.
    cmdc_response = call_ref_url("get", cmdc_url)
    if (cmdc_response.status_code == 200):
        for service in cmdc_response.json()['services']:
            for instance in service['contents']:
                if instance['groupType'] == 'series':
                    if instance['seriesId'] not in series_ids:
                        series_ids.append(instance['seriesId'])
    # Capture instance id's to respective series
    for service in cmdc_response.json()['services']:
        for instance in service['contents']:
            if (instance['groupType'] == 'series'):
                if (instance['seriesId'] == series_ids[0]):
                    series1.append(instance['instanceId'])
                elif instance['seriesId'] == series_ids[1]:
                    series2.append(instance['instanceId'])
                elif instance['seriesId'] == series_ids[2]:
                    series3.append(instance['instanceId'])

    contentInstanceId1 = series1[1]
    seriesContentId = [series1[2], series2[1], series3[1]]

    # Book an event of series1
    body = {
        "contentInstanceId": contentInstanceId1,
        "bookingType": "event"}
    response = call_ref_url("post", make_booking_url(), body)
    assert response.status_code == 201
    booked_event_id = response.json()['id']
    time.sleep(2)

    # Book the entire series belonging of above booked event
    for id in seriesContentId:
        body = {
            "contentInstanceId": id,
            "bookingType": "season"}
        response = call_ref_url("post", make_booking_url(), body)
        if ("assert response.status_code == 201"):
            series_count += 1
        booked_series_ids.append(response.json()['id'])
        time.sleep(2)

    sleep(10)
    planner_response = call_ref_url(
        "get", make_booking_filter_url("limit=255&bookingType=event"))
    assert planner_response.status_code == 200
    planner_count = planner_response.json()['total']

    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = ['get']
    epstruct['queryParameters'] = ['seasonId',
                           'collapse']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)



def teardown_module(module):
    print "\n< Season collapse module level TEARDOWN ..."
    # Delete all the episodes of series booking
    for i in booked_series_ids:
        response = call_ref_url(
            'delete',
            make_delete_url(i) +
            "/season?deleteSeasonOption=season")
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)
    # Delete individual episode of series event
    response = call_ref_url('delete', make_delete_url(booked_event_id))
    if (response.status_code != 200):
        print "WARNING: Delete failed for id: " + str(i)


def test_season_collapse_false_bookingtype_filter():
    # Check planner response with collapse = false and booking type event
    season_filter_response = call_ref_url(
        "get", make_collapse_filter_season_url(
            'false', 'event') + "&limit=255")
    assert season_filter_response.status_code == 200
    # number of response should be total number of contents in planner
    assert season_filter_response.json()['total'] == planner_count

    for obj in season_filter_response.json()['content']:
        assert obj['resource'] == "contentInstance"
        assert obj['content']['contentType'] in ["episode", "standalone"]
        assert obj['content']['contentType'] != ["season"]
        assert obj['booking']['bookingType'] == "event"

    # Check planner response with collapse = false and booking type season
    season_filter_response = call_ref_url(
        "get", make_collapse_filter_season_url(
            'false', 'season'))
    assert season_filter_response.status_code == 200
    # number of response should be total number of sign-up DB records
    assert season_filter_response.json()['total'] == series_count
    for obj in season_filter_response.json()['content']:
        assert obj['resource'] == "content"
        assert obj['contentType'] == "season"
        assert obj['id'] not in booked_event_id
        assert obj['id'] in booked_series_ids
        assert obj['booking']['bookingType'] == "season"

    season_filter_response = call_ref_url(
        "get", make_collapse_filter_season_url(
            'false', 'season,event'))
    assert season_filter_response.status_code == 200
    # number of response should be total number of contents in planner +
    # sign-up DB records
    assert season_filter_response.json(
    )['total'] == series_count + planner_count
    for obj in season_filter_response.json()['content']:
        if obj['resource'] == "contentInstance":
            assert obj['content']['contentType'] in ["episode", "standalone"]
            assert obj['content']['contentType'] != ["season"]
            assert obj['booking']['recordingState'] in [
                "inProgress", "notStarted"]
            assert obj['booking']['bookingType'] == "event"
        elif obj['resource'] == "content":
            assert obj['contentType'] == "season"
            assert obj['booking']['bookingType'] == "season"

@pytest.mark.sanity
def test_season_collapse_true_filter():
    season_filter_response = call_ref_url(
        "get", make_collapse_filter_season_url(
            'true', 'event'))
    assert season_filter_response.status_code == 200
    # number of response should be number of series count
    assert season_filter_response.json(
    )['total'] == standalone_event_count + series_count

    for obj in season_filter_response.json()['content']:
        if obj['resource'] == "contentInstance":
            assert obj['content']['contentType'] != ["episode"]
            assert obj['content']['contentType'] == "standalone"
            #assert obj['id'] in booked_event_id
            assert obj['booking']['bookingType'] == "event"
        elif obj['resource'] == "content":
            assert obj['contentType'] == "season"
            assert obj['id'] in booked_series_ids
            assert obj['booking']['bookingType'] == "season"

    season_filter_response = call_ref_url(
        "get", make_collapse_filter_season_url(
            'true', 'season'))
    assert season_filter_response.status_code == 400

    season_filter_response = call_ref_url(
        "get", make_collapse_filter_season_url(
            'true', 'season,event'))
    assert season_filter_response.status_code == 200
    # number of response should be number of standalone event + series count
    assert season_filter_response.json(
    )['total'] == standalone_event_count + series_count

    for obj in season_filter_response.json()['content']:
        if obj['resource'] == "contentInstance":
            assert obj['content']['contentType'] != ["episode"]
            assert obj['content']['contentType'] == "standalone"
            #assert obj['id'] in booked_event_id
            assert obj['booking']['bookingType'] == "event"
        elif obj['resource'] == "content":
            assert obj['contentType'] == "season"
            assert obj['id'] in booked_series_ids
            assert obj['booking']['bookingType'] == "season"

@pytest.mark.sanity
def test_season_collapse_false_seasonId_filter():

    seasonid_filter_response = call_ref_url("get", make_collapse_filter_season_url(
        'false', 'event') + "&seasonId=" + str(series_ids[0]))
    assert seasonid_filter_response.status_code == 200
    season_response = call_ref_url(
        "get", make_booking_filter_url("seasonId=" + str(series_ids[0])))
    # number of response should be number of series id[0] count
    assert seasonid_filter_response.json()['total'] == season_response.json()[
        'total']

    for obj in seasonid_filter_response.json()['content']:
        assert obj['resource'] == "contentInstance"
        assert obj['content']['contentType'] in ["episode", "standalone"]
        assert obj['content']['seasonId'] == series_ids[0]
        assert obj['booking']['bookingType'] == "event"

    seasonid_filter_response = call_ref_url("get", make_collapse_filter_season_url(
        'false', 'season') + "&seasonId=" + str(series_ids[0]))
    assert seasonid_filter_response.status_code == 200

    assert seasonid_filter_response.json()['total'] == 1

    for obj in seasonid_filter_response.json()['content']:
        assert obj['resource'] == "content"
        assert obj['contentType'] == "season"
        assert obj['id'] in booked_series_ids
        assert obj['booking']['bookingType'] == "season"

    seasonid_filter_response = call_ref_url("get", make_collapse_filter_season_url(
        'false', 'event,season') + "&seasonId=" + str(series_ids[0]))
    assert seasonid_filter_response.status_code == 200

    assert seasonid_filter_response.json()['total'] == season_response.json()[
        'total'] + 1

    for obj in seasonid_filter_response.json()['content']:
        if obj['resource'] == "contentInstance":
            assert obj['content']['contentType'] in ["episode", "standalone"]
            #assert obj['content']['contentType'] != ["standalone"]
            assert obj['content']['seasonId'] == series_ids[0]
            #assert obj['id'] not in booked_event_id
            assert obj['booking']['bookingType'] == "event"
        elif obj['resource'] == "content":
            assert obj['contentType'] == "season"
            assert obj['id'] in booked_series_ids
            assert obj['booking']['bookingType'] == "season"

    seasonid_filter_response = call_ref_url("get", make_collapse_filter_season_url(
        'false', 'event,season,vod') + "&seasonId=" + str(series_ids[0]))
    assert seasonid_filter_response.status_code == 200

    assert seasonid_filter_response.json()['total'] == season_response.json()[
        'total'] + vod_count + 1

    for obj in seasonid_filter_response.json()['content']:
        if obj['resource'] == "contentInstance":
            assert obj['content']['contentType'] in ["episode"]
            assert obj['content']['contentType'] != ["standalone"]
            assert obj['content']['seasonId'] == series_ids[0]
            assert obj['id'] not in booked_event_id
            assert obj['booking']['bookingType'] == "event"

        elif obj['resource'] == "content":
            assert obj['contentType'] == "season"
            assert obj['id'] in booked_series_ids
            assert obj['booking']['bookingType'] == "season"


def test_season_collapse_true_seasonId_filter():
    seasonid_filter_response = call_ref_url("get", make_collapse_filter_season_url(
        'true', 'event') + "&seasonId=" + str(series_ids[0]))
    assert seasonid_filter_response.status_code == 200

    assert seasonid_filter_response.json()['total'] == 1

    for obj in seasonid_filter_response.json()['content']:
        assert obj['resource'] == "content"
        assert obj['contentType'] == "season"
        assert obj['id'] in booked_series_ids
        assert obj['booking']['bookingType'] == "season"

    seasonid_filter_response = call_ref_url("get", make_collapse_filter_season_url(
        'true', 'season') + "&seasonId=" + str(series_ids[0]))
    assert seasonid_filter_response.status_code == 400

    seasonid_filter_response = call_ref_url("get", make_collapse_filter_season_url(
        'true', 'event,season') + "&seasonId=" + str(series_ids[0]))
    assert seasonid_filter_response.status_code == 200

    assert seasonid_filter_response.json()['total'] == 1

    for obj in seasonid_filter_response.json()['content']:
        assert obj['resource'] == "content"
        assert obj['contentType'] == "season"
        assert obj['id'] in booked_series_ids
        assert obj['booking']['bookingType'] == "season"


def test_season_collapse_no_bookingtype():

    season_filter_response = call_ref_url(
        "get", make_planner_url() + "?" + "collapse=false")
    assert season_filter_response.status_code == 200

    assert season_filter_response.json()['total'] == planner_count + vod_count

    for obj in season_filter_response.json()['content']:
        assert obj['resource'] == "contentInstance"
        assert obj['content']['contentType'] in ["episode", "standalone"]
        assert obj['content']['contentType'] != ["season"]

    season_filter_response = call_ref_url(
        "get",
        make_planner_url() +
        "?" +
        "collapse=true" +
        "&embed=seasonBooking,eventBooking")
    assert season_filter_response.status_code == 200

    assert season_filter_response.json(
    )['total'] == standalone_event_count + series_count + vod_count

    for obj in season_filter_response.json()['content']:
        if obj['resource'] == "contentInstance":
            assert obj['content']['contentType'] != ["episode"]
            assert obj['content']['contentType'] == "standalone"
            assert obj['booking']['bookingType'] in ["event", 'vod']
        elif obj['resource'] == "content":
            assert obj['contentType'] == "season"
            assert obj['id'] in booked_series_ids
            assert obj['booking']['bookingType'] == "season"


def test_season_collapse_seasonId_no_bookingtype():

    seasonid_filter_response = call_ref_url("get", make_planner_url(
    ) + "?" + "collapse=false" + "&seasonId=" + str(series_ids[0]))
    assert seasonid_filter_response.status_code == 200

    season_response = call_ref_url(
        "get", make_booking_filter_url("seasonId=" + str(series_ids[0])))
    # number of response should be number of series id[0] count
    assert seasonid_filter_response.json()['total'] == season_response.json()[
        'total']

    for obj in seasonid_filter_response.json()['content']:
        assert obj['resource'] == "contentInstance"
        assert obj['content']['contentType'] in ["standalone", "episode"]
        assert obj['content']['seasonId'] == series_ids[0]
        #assert obj['id'] not in booked_event_id

    seasonid_filter_response = call_ref_url(
        "get",
        make_planner_url() +
        "?" +
        "collapse=true" +
        "&embed=seasonBooking,eventBooking" +
        "&seasonId=" +
        str(
            series_ids[0]))
    assert seasonid_filter_response.status_code == 200

    assert seasonid_filter_response.json()['total'] == 1

    for obj in seasonid_filter_response.json()['content']:
        assert obj['resource'] == "content"
        assert obj['contentType'] == "season"
        assert obj['id'] in booked_series_ids
        assert obj['booking']['bookingType'] == "season"


class TestSeasonCollapse_wrongMethodAndUrl:

    def test_season_collapse_wrongmethod(self):
        """
            Description: Check for invalid method
        """
        for option in ['TRUE', 'FALSE']:
            for bookingtype in ['season', 'event']:
                season_filter_response = call_ref_url(
                    "put", make_collapse_filter_season_url(
                        option, bookingtype))
                assert season_filter_response.status_code == 405

    def test_season_collapse_wrongurl(self):
        """
            Description: Check for error code 400 for wrong url
        """
        for option in ['TRUE', 'FALSE']:
            for bookingtype in ['season', 'event']:
                season_filter_response = call_ref_url(
                    "get", make_collapse_filter_season_url(
                        option, bookingtype) + "#")
                assert season_filter_response.status_code == 400
