import requests
from utils import *
import pytest
import json
import time
import datetime
import re
from conftest import *
import urllib2
from content_utils import *
from library_utils import *
from conftest import elk_endpoint, series_serviceId
import os


def setup_module(module):
    print "\n< Season Booking & Planner > module level SETUP ..."
    global booked_ids, bookingSchema, data1, data2, planner_ref_schema, firstSeasonId, secondSeasonId, firstSeasonTitle, secondSeasonTitle, firstSeriesLink, secondSeriesLink
    planner_ref_schema = get_schema_path('libraryPlanner.json')
    booked_ids = []
    data = get_schedule_from_cmdc_season([series_serviceId], 1)

    # remove existing bookings
    delete_season_recordings()
    delete_season_bookings()
    
    # get content instance id for booking
    contentInstanceId1 = data[data.keys()[0]][1]

    # Generate the URL for season event booking and get the response
    body = {
        "contentInstanceId": contentInstanceId1,
        "bookingType": "season"}
    response = call_ref_url('post', make_booking_url(), body)

    # asset post response of season event booking
    assert response.status_code == 201

    firstSeasonId = response.json()['id']
    firstSeasonTitle = response.json()['title']
    firstSeriesLink = response.json()["_links"]["seasonBooking"]["href"]

    # capture id for teardown operation
    booked_ids.append(response.json()['id'])
    time.sleep(2)
    # get content instance id for booking
    contentInstanceId2 = data[data.keys()[0]][2]

    # Generate the URL for season event booking and get the response
    body = {
        "contentInstanceId": contentInstanceId2,
        "bookingType": "season"}
    response = call_ref_url('post', make_booking_url(), body)

    # asset post response of season event booking
    assert response.status_code == 201

    secondSeasonId = response.json()['id']
    secondSeasonTitle = response.json()['title']
    secondSeriesLink = response.json()["_links"]["seasonBooking"]["href"]

    # capture id for teardown operation
    booked_ids.append(response.json()['id'])

    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = ['get']
    epstruct['queryParameters'] = ['seasonId']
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

    season_filter_response = call_ref_url(
        "get", make_planner_filter_season_url())
    assert season_filter_response.status_code == 204
    seasonid = get_seriesid(firstSeasonId)
    param = "&seasonId=" + seasonid
    season_seasonid_filter_response = call_ref_url(
        "get", make_planner_filter_season_url() + param)
    assert season_seasonid_filter_response.status_code == 204


def make_planner_filter_season_without_embed_url():
    return make_planner_url() + "?" + "bookingType=season"


def get_seriesid(seriesstr):
    seriesid = re.search('seriesid://(.+?)~signupid', seriesstr)
    if seriesid:
        found = seriesid.group(1)
        return found
    else:
        return '0'

@pytest.mark.planner
class TestPlannerSeasonFilterSuccess:

    def test_planner_schema(self):
        library_response = call_ref_url("get", make_planner_url())
        assert library_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    library_response.json())

    @pytest.mark.sanity
    def test_filter_seasonbooking_using_seriesid(self):
        seasonid = get_seriesid(booked_ids[0])
        param = "seasonId=" + seasonid
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 200
        for obj in filter_response.json()['content']:
            assert obj['content']['seasonId'] == int(
                seasonid), "Season IDs are not equal"

    @pytest.mark.sanity
    def test_filter_seriesid_for_multiple_seasonbooking(self):
        seasonid1 = get_seriesid(booked_ids[0])
        seasonid2 = get_seriesid(booked_ids[1])
        param = "seasonId=" + seasonid1 + "," + seasonid2 + "&limit=255"
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 200
        for obj in filter_response.json()['content']:
            assert((obj['content']['seasonId'] == int(seasonid1)) or (
                obj['content']['seasonId'] == int(seasonid2))), "Season IDs are not equal"

    def test_filter_seriesid_for_secondvalid_firstinvalid_seasonbooking(self):
        seasonid1 = '10'
        seasonid2 = get_seriesid(booked_ids[1])
        param = "seasonId=" + seasonid1 + "," + seasonid2
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 200
        for obj in filter_response.json()['content']:
            assert(obj['content']['seasonId'] == int(
                seasonid2)), "Season IDs are not equal"

    @pytest.mark.sanity
    def test_tocheck_seasonfilter_with_bookingtype(self):
        seasonid1 = get_seriesid(booked_ids[0])
        seasonid2 = get_seriesid(booked_ids[1])
        param = "seasonId=" + seasonid1 + "," + seasonid2 + "&bookingType=event"
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 200
        for obj in filter_response.json()['content']:
            assert((obj['content']['seasonId'] == int(seasonid1)) or (
                obj['content']['seasonId'] == int(seasonid2))), "Season IDs are not equal"

    def test_tocheck_eventbooking_notlisting_using_seriesidfilter(self):
        seasonid = get_seriesid(booked_ids[0])
        param = "seasonId=" + seasonid + "&embed=seasonBooking"
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 200
        for obj in filter_response.json()['content']:
            assert 'eventBooking' not in obj['_links'].keys(
            ), "ERROR: event booking href is listed"

    @pytest.mark.sanity
    def test_to_check_seasonBooking_href(self):
        seasonid = get_seriesid(booked_ids[0])
        param = "seasonId=" + seasonid + "&embed=seasonBooking"
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        # asset post response of season event booking
        assert filter_response.status_code == 200
        # assert seasonBooking href is created
        for obj in filter_response.json()['content']:
            assert obj['_links'][
                'seasonBooking'] is not None, "ERROR: season booking href is not available"

    def test_to_check_episodes_href(self):
        seasonid = get_seriesid(booked_ids[0])
        param = "seasonId=" + seasonid
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        # asset post response of season event booking
        assert filter_response.status_code == 200
        # assert seasonBooking href is created
        for obj in filter_response.json()['content']:
            assert obj['_links'][
                'episodes'] is not None, "ERROR: episodes href is not available"
    def test_to_check_episodes_extra_params_href(self):
        seasonid = get_seriesid(booked_ids[0])
        filter = "seasonId=" + str(seasonid) + "&embed=eventBooking&bookingType=event,vod&recordingState=notStarted,inProgress&sort=-date"
        filter_response = call_ref_url("get", make_booking_filter_url(filter))
        # asset post response of season event booking
        assert filter_response.status_code == 200
        # assert seasonBooking href is created
        exphref = "/agg/library/planner?seasonId=" + str(seasonid) + "&bookingType=event&recordingState=notStarted,inProgress&sort=-date"
        assert all(i["_links"]["episodes"]["href"] == exphref for i in
                   filter_response.json()['content'])
        assert all(i["booking"]["recordingState"] in ['notStarted','inProgress'] for i in
                   filter_response.json()['content'])

@pytest.mark.planner
class TestPlannerFilterErrorCode:

    def test_filter_seasonbooking_using_invalid_seriesid(self):
        seasonid = '10'
        param = "seasonId=" + seasonid
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 204

    def test_for_multiplebooking_filter_using_invalid_seriesid(self):
        seasonid1 = '10'
        seasonid2 = '20'
        param = "seasonId=" + seasonid1 + "," + seasonid2
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 204

    def test_for_seasonfilter_using_string_seriesid(self):
        seasonid1 = 'abc'
        param = "seasonId=" + seasonid1
        filter_response = call_ref_url("get", make_booking_filter_url(param))
        assert filter_response.status_code == 400

    def test_filter_seasonbooking_using_put_method(self):
        seasonid = get_seriesid(booked_ids[0])
        param = "seasonId=" + seasonid
        filter_response = call_ref_url("put", make_booking_filter_url(param))
        assert filter_response.status_code == 405

    def test_filter_seasonbooking_using_post_method(self):
        seasonid = get_seriesid(booked_ids[0])
        param = "seasonId=" + seasonid
        filter_response = call_ref_url("post", make_booking_filter_url(param))
        assert filter_response.status_code == 405

    def test_filter_seasonbooking_using_delete_method(self):
        seasonid = get_seriesid(booked_ids[0])
        param = "seasonId=" + seasonid
        filter_response = call_ref_url(
            "delete", make_booking_filter_url(param))
        assert filter_response.status_code == 405

@pytest.mark.planner
class Test_BookingType_Filter_Season:

    @pytest.mark.sanity
    def test_season_filter_content_schema_validation(self):
        """
            Description: Validate planner & content schema when season filter is applied
        """
        global season_filter_response
        season_filter_response = call_ref_url(
            "get", make_planner_filter_season_url())
        assert season_filter_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    season_filter_response.json())

    @pytest.mark.sanity
    def test_season_filter_data_validation(self):
        """
            Description: Validate links, bookingtype, id, resource, contentType, title, expirationDateTime with season filter
        """
        seasonid = get_seriesid(firstSeasonId)
        param = "seasonId=" + seasonid
        filter_response = call_ref_url(
            "get", make_booking_filter_url(param) + "&limit=255")
        season_self_link = make_planner_filter_season_url()
        firstcontent_self_link = "/content/" + firstSeasonId
        secondcontent_self_link = "/content/" + secondSeasonId
        firstseasonbooking = "/agg/library/bookings/" + \
            urllib.quote_plus(firstSeasonId)
        firstseasonbooking_link = '~'.join(firstseasonbooking.split('%7E'))
        secondseasonbooking = "/agg/library/bookings/" + \
            urllib.quote_plus(secondSeasonId)
        secondseasonbooking_link = '~'.join(secondseasonbooking.split('%7E'))

        for i in range(len(booked_ids)):
            assert season_filter_response.json()["content"][i]["booking"][
                "bookingType"] == "season"
        assert season_filter_response.json()["total"] == 2
        assert season_filter_response.json()["_links"]["self"][
            "href"] == "/agg/library/planner?embed=seasonBooking&bookingType=season"
        assert season_filter_response.json()["content"][0]["id"] in [
            firstSeasonId, secondSeasonId]
        assert season_filter_response.json()["content"][0][
            "resource"] == "content"
        assert season_filter_response.json()["content"][0][
            "contentType"] == "season"
        assert season_filter_response.json()["content"][0]["title"] in [
            firstSeasonTitle, secondSeasonTitle]
        assert season_filter_response.json()["content"][0][
            "expirationDateTime"] is not None
        assert season_filter_response.json()["content"][0]["booking"]["_links"][
            "seasonBooking"]["href"] in [firstseasonbooking_link, secondseasonbooking_link]
        assert urllib2.unquote(season_filter_response.json()["content"][0]["_links"][
                               "self"]["href"]) in [firstcontent_self_link, secondcontent_self_link]
        assert season_filter_response.json()["content"][0]["_links"][
            "episodes"]["href"] is not None
        assert season_filter_response.json()["content"][0]["_links"]["seasonBooking"][
            "href"] in [firstseasonbooking_link, secondseasonbooking_link]

    def test_season_seasonId_filter_validation(self):
        """
            Description: Validate total and id when season and seasonid filters are used
                         Check the filter response for invalid seasonid
        """
        seasonid = get_seriesid(secondSeasonId)
        param = "&seasonId=" + seasonid
        season_seasonid_filter_response = call_ref_url(
            "get", make_planner_filter_season_url() + param)
        assert season_seasonid_filter_response.status_code == 200
        assert season_seasonid_filter_response.json()["content"][0][
            "id"] == secondSeasonId
        assert season_seasonid_filter_response.json()["total"] == 1

        param = "&seasonId=" + "500"
        season_seasonid_filter_response = call_ref_url(
            "get", make_planner_filter_season_url() + param)
        assert season_seasonid_filter_response.status_code == 204

    def test_season_filter_wrongurl(self):
        """
            Description: Check for error code 400 for wrong url
        """
        season_filter_response = call_ref_url(
            "get", make_planner_filter_season_url() + "123")
        assert season_filter_response.status_code == 400
        invalid_filter_season_url = make_planner_url(
        ) + "?" + "embed=seasonsBooking&bookingType=seasons"
        season_filter_response = call_ref_url("get", invalid_filter_season_url)
        assert season_filter_response.status_code == 400

    def test_season_filter_wrongmethod(self):
        """
            Description: Check for invalid method
        """
        season_filter_response = call_ref_url(
            "put", make_planner_filter_season_url())
        assert season_filter_response.status_code == 405
