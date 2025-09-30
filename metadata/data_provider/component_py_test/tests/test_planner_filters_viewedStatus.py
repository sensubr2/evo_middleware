import pytest
from utils import get_schema_path, make_base_url, call_ref_url,\
    validate_json_draft4
from content_utils import get_schedule_from_cmdc
from time import sleep
from library_utils import make_booking_filter_url, make_booking_url,\
    make_delete_url, delete_ongoing_future_bookings, delete_season_recordings, delete_season_bookings, delete_reminder_bookings, delete_transcode_bookings
from device_utils import get_STB_deviceId
from playback_utils import make_playout_url
from conftest import elk_endpoint
import os

"""
BOX state:
Fully downloaded vod content and in viewed status
Successfully recorded content and in viewed status
"""
def setup_module(module):
    print "\n\n< Planner filter > module level SETUP ..."
    global planner_ref_schema, data, booked_ids, planner_PDL_listing, pdl_body
    planner_ref_schema = get_schema_path('libraryPlanner.json')
    booked_ids = []
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    delete_season_recordings()
    delete_season_bookings()
    delete_reminder_bookings()
    delete_transcode_bookings()
    
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 2)

    # Download PDL content
#     pdl_body = {
#         "contentId": "programid://797946~programid://797946",
#         "contentInstanceDelivery": {
#             "uri": "http://10.225.86.166/content/newco/MOVIE/newco-NEWC0300000000007420-201503141024210000.nff",
#             "physicalContentId": "newco-NEWC0300000000007420-201503141024210000.nff",
#             "keyfileUrl": "http://10.225.86.166/content/newco/oecm//0005/newco-NEWC0300000000007420-201503141024210000.nff_000008005_05896.oecm",
#             "fileSize": 32416889},
#         "content": {
#             "title": "Alladin",
#             "duration": 6899999,
#             "synopsis": " A movie with a banal Disney plot."}}
#     PDL_download_url = make_base_url() + str("/pps/households/123/pdl")
# 
#     response = call_ref_url("post",PDL_download_url, pdl_body)
#     assert response.status_code == 201
#     print "PDL download Successful"
#     sleep(2)
# 
#     planner_PDL_listing = make_booking_filter_url("embed=eventBooking&bookingType=vod")
    
    # Book for ongoing event
    body = {
        "contentInstanceId": str(data[data.keys()[0]][0]),
        "bookingType": "event"}
    booked_response = call_ref_url("post",
        make_booking_url(), body)
    sleep(60)

    booked_ids.append(booked_response.json()['id'])

    # Schedule event bookings
    for service in data.keys():
        for content in data[service]:
            body = {
                "contentInstanceId": content,
                "bookingType": "event"}
            response = call_ref_url("post", make_booking_url(), body)
            if (response.status_code == 201):
                print "INFO: booking success: " + str(response.json()['id'])
                booked_ids.append(response.json()['id'])
            else:
                print "ERROR: unable to book id: " + str(content)
                print response.json()['errors']

    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = ['get']
    epstruct['queryParameters'] = ['viewedStatus']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    "\n\n< Planner filter > module level TEARDOWN ..."
    # record deletion
    for i in booked_ids:
        print "Delete id: " + str(i)
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)
 
    # PDL deletion
#     response = call_ref_url("get", planner_PDL_listing)
#     assert response.status_code == 200
#     for obj in response.json()['content']:
#         if obj["booking"]["title"] == pdl_body['content']['title']:
#             response = call_ref_url("delete",
#                 make_booking_url() + "/" + str(obj["booking"]["id"]))
#             assert response.status_code == 200
#             print "PDL content deleted"


@pytest.fixture(scope="function")
def record_playback():
    # PlayBack recorded content
    #data = {'id': booked_ids[0]}
    device_id = get_STB_deviceId();
    playback_response = call_ref_url("put", make_playout_url(device_id),\
        {'id': str(booked_ids[0])})

    assert playback_response.status_code == 200
    print "successfully played back ongoing event"
    
    response = call_ref_url("put", make_playout_url(device_id), \
        {"id": 'dvb://ac.2.38f'})
    assert response.status_code == 200
    sleep(2)
    print "successfully tuned"

@pytest.mark.planner
class TestPlannerFilterNotViewedStatus:
    """
    This class is to validate the below scenarios
    1. Planner filter with only viewed status as not viewed
    2. Planner filter with invalid method PUT
    3. Planner filter with invalid method POST
    4. Planner filter with invalid viewedStatus (viewedStatus=true)
    5. Planner filter with invalid operator (viewedStatus==notViewed)
    6. Planner filter with invalid URL (viewedStatus=noVied)
    """
    @pytest.mark.sanity
    def test_plannerFilter_with_notViewedStatus(self):
        """
        Planner query with below filter
        filter_query = 'viewedStatus=notViewed'
        """
        filter_query = 'viewedStatus=notViewed&limit=255'
        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert response.status_code == 200

        assert all(i["isViewed"] == False for i in
                   response.json()['content'])

    def test_plannerFilter_with_invalidMethod_PUT(self):
        """
        Planner query with filter and invalid method PUT
        filter_query = 'viewedStatus=notViewed'
        """
        filter_query = 'viewedStatus=notViewed'
        response = call_ref_url(
            'put', make_booking_filter_url(filter_query))
        assert response.status_code == 405

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The request method is not supported"
        assert expected_error in response.json()['errors']

    def test_plannerFilter_with_invalidMethod_POST(self):
        """
        Planner query with filter and invalid method POST
        filter_query = 'viewedStatus=notViewed'
        """
        filter_query = 'viewedStatus=notViewed'
        response = call_ref_url(
            'post', make_booking_filter_url(filter_query))
        assert response.status_code == 405

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The request method is not supported"
        assert expected_error in response.json()['errors']

    def test_planerFilter_with_invalid_viewedStatus(self):
        """
        Planner query with filter and invalid viewedStatus value
        filter_query = 'viewedStatus=true'
        """
        filter_query = 'viewedStatus=true'
        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

    def test_plannerFilter_with_invalid_operator(self):
        """
        Planner query with filter and invalid operator
        filter_query = 'viewedStatus==notViewed'
        """
        filter_query = 'viewedStatus==notViewed'
        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

    def test_plannerFilter_with_invalid_URL(self):
        """
        Planner query with filter and invalid URL
        filter_query = 'viewedStatus=notVied'
        """
        filter_query = 'viewedStatus=notVied'
        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

@pytest.mark.planner
class TestPlannerFilterViewedStatusRecordingStateAndRecordingContentState:
    """
    This class is to validate the below scenarios
    1. Planner filter with partially viewed status and recording state ended and recording content state as complete for event
    2. Planner filter with not viewed status and recording state inProgress and recording content status as partial for event
    3. Planner filter with not viewed status and recording state notStarted and recording content state as empty for event
    4. Planner filter with not viewed status and recording state inProgress, ended and download state ended and downloaded content state as complete for vod and event
    5. Planner query with invalid filter queries
    """

    def test_viewedStatus_recordingState_ended_recordingContentState_complete(
            self):
        """
        filter_query = 'viewedStatus=partiallyViewed
                        bookingType=event
                        embed=eventBooking
                        recordingState=ended
                        recordingContentState=complete'
        """
        filter_query = 'viewedStatus=partiallyViewed&bookingType=event&embed=eventBooking&recordingState=ended&recordingContentState=complete&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == True for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] ==
                   'ended' for i in planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] ==
                   'complete' for i in planner_response.json()['content'])

    def test_viewedStatus_recordingState_inProgress_recordingContentState_partial(
            self):
        """
        filter_query = 'viewedStatus=partiallyViewed
                        bookingType=event
                        embed=eventBooking
                        recordingState=inProgress
                        recordingContentState=partial'
        """
        filter_query = 'viewedStatus=partiallyViewed&bookingType=event&embed=eventBooking&recordingState=inProgress&recordingContentState=partial'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 204

        filter_query = 'viewedStatus=notViewed&bookingType=event&embed=eventBooking&recordingState=inProgress&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200

    def test_viewedStatus_recordingState_notStarted_recordingContentState_empty(
            self):
        """
        filter_query = 'viewedStatus=notViewed
                        bookingType=event
                        embed=eventBooking
                        recordingState=notStarted
                        recordingContentState=empty'
        """
        filter_query = 'viewedStatus=notViewed&bookingType=event&embed=eventBooking&recordingState=notStarted&recordingContentState=empty&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == False for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] ==
                   'notStarted' for i in planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'empty' for i in
                   planner_response.json()['content'])

    def test_viewedStatus_bookingType_vod_event_recordingState_inProgress_ended_downloadState_ended_downloadedContentState_complete(
            self):
        """
        filter_query = 'viewedStatus=notViewed
                        bookingType=vod,event
                        embed=eventBooking
                        recordingState=inprogress,ended
                        downloadState=ended
                        downloadedContentState=complete'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=vod,event&recordingState=inProgress,ended&downloadState=ended&downloadedContentState=complete&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == False for i in
                   planner_response.json()['content'])

        for obj in planner_response.json()['content']:
            assert obj["booking"]["bookingType"] in ('vod', 'event')
            if obj["booking"]["bookingType"] == 'event':
                assert obj["booking"]["recordingState"] in (
                    'inProgress', 'ended')
            else:
                assert obj["booking"]["downloadState"] == 'ended'
                assert obj["booking"]["downloadedContentState"] == 'complete'

    def test_planner_filter_invalid(self):
        """
        Check for error code 400 for below invalid filter queries
        1. filter_query = 'viewedStatus=notViewed
                           bookingType=event
                           embed=eventBooking
                           downloadState=notStarted'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=event&downloadState=notStarted'
        response = call_ref_url("get", make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

        """
        2. filter_query = 'viewedStatus=notViewed
                           bookingType=event
                           embed=eventBooking
                           downloadState=inProgress'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=event&downloadState=inProgress'
        response = call_ref_url("get", make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

        """
        3. filter_query = 'viewedStatus=notViewed
                           bookingType=event
                           embed=eventBooking
                           downloadState=ended'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=event&downloadState=ended'
        response = call_ref_url("get", make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

        """
        4. filter_query = 'viewedStatus=notViewed
                           bookingType=event
                           embed=eventBooking
                           downloadState=suspended'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=event&downloadState=suspended'
        response = call_ref_url("get", make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

        """
        5. filter_query = 'viewedStatus=notViewed
                           bookingType=event
                           embed=eventBooking
                           downloadState=failed'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=event&downloadState=failed'
        response = call_ref_url("get", make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

        """
        6. filter_query = 'viewedStatus=notViewed
                           bookingType=event
                           embed=eventBooking
                           downloadedContentState=empty'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=event&downloadedContentState=empty'
        response = call_ref_url("get", make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

        """
        7. filter_query = 'viewedStatus=notViewed
                           bookingType=event
                           embed=eventBooking
                           downloadedContentState=partial'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=event&downloadedContentState=partial'
        response = call_ref_url("get", make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

        """
        8. filter_query = 'viewedStatus=notViewed
                           bookingType=event
                           embed=eventBooking
                           downloadedContentState=complete'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=event&downloadedContentState=complete'
        response = call_ref_url("get", make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

        """
        9. filter_query = 'viewedStatus=notViewed
                           bookingType=event
                           embed=eventBooking
                           downloadState=notStarted
                           downloadedContentState=empty'
        """
        filter_query = 'viewedStatus=notViewed&embed=eventBooking&bookingType=event&downloadState=notStarted&downloadedContentState=empty'
        response = call_ref_url("get", make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

@pytest.mark.planner
class TestPlannerFilterViewedStatusAndBookingType:
    """
    This class is to validate the below scenarios
    1. Planner filter with not viewed status and booking type as event and season, embed as eventBooking
    2. Planner filter with not viewed status and booking type as season
    2. Planner filter with not viewed status and booking type as vod and embed as eventBooking
    """

    def test_viewedStatus_bookingType_eventAndSeason(self):
        """
        filter_query = 'viewedStatus=notViewed
                        bookingType=event,Season
                        embed=eventBooking'
        """
        filter_query = 'viewedStatus=notViewed&bookingType=event,season&embed=eventBooking&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == False for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

    def test_viewedStatus_bookingType_Season(self):
        """
        filter_query = 'viewedStatus=notViewed
                        bookingType=season'
        """
        filter_query = 'viewedStatus=notViewed&bookingType=season'
        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "BAD_REQUEST"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"

        expected_error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert expected_error in response.json()['errors']

    def notest_viewedStatus_bookingType_vod(self):
        """
        filter_query = 'viewedStatus=notViewed
                        bookingType=vod
                        embed=eventBooking'
        """
        filter_query = 'viewedStatus=notViewed&bookingType=vod&embed=eventBooking&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == False for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["bookingType"] == 'vod' for i in
                   planner_response.json()['content'])


class noTestPlannerFilterViewedStatusDownloadStateAndDownloadedContentState:
    """
    This class is to validate the below scenarios
    1. Planner filter with not viewed status, booking type as vod, downloadState as notStarted, downloadedContentState as empty
    2. Planner filter with not viewed status, booking type as vod, downloadState as inProgress, downloadedContentState as partial
    """

    def test_viewedStatus_downloadState_notStarted_downloadedContentState_empty(
            self):
        """
        filter_query = 'viewedStatus=notViewed
                        bookingType=vod
                        downloadState=notStarted
                        downloadedContentState=empty'
        """
        filter_query = 'viewedStatus=partiallyViewed&bookingType=vod&&downloadState=notStarted&downloadedContentState=empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 204

    def test_viewedStatus_downloadState_inProgress_downloadedContentState_partial(
            self):
        """
        filter_query = 'viewedStatus=notViewed
                        bookingType=vod
                        downloadState=inProgress
                        downloadedContentState=partial'
        """
        filter_query = 'viewedStatus=notViewed&bookingType=vod&embed=eventBooking&downloadState=inProgress&downloadedContentState=partial&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200

        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == False for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["bookingType"] == 'vod' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["downloadState"] ==
                   'inProgress' for i in planner_response.json()['content'])

        assert all(i["booking"]["downloadedContentState"] ==
                   'partial' for i in planner_response.json()['content'])

    def test_viewedStatus_downloadState_ended_downloadedContentState_complete(
            self):
        """
        filter_query = 'viewedStatus=partiallyViewed
                        bookingType=vod
                        downloadState=ended
                        downloadedContentState=complete'
        """
        filter_query = 'viewedStatus=partiallyViewed&bookingType=vod&embed=eventBooking&downloadState=ended&downloadedContentState=complete&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200

        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == True for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["bookingType"] == 'vod' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["downloadState"] ==
                   'ended' for i in planner_response.json()['content'])

        assert all(i["booking"]["downloadedContentState"] ==
                   'complete' for i in planner_response.json()['content'])

@pytest.mark.planner
class TestPlannerFilterPartiallyViewedStatus:
    """
    This class is to validate the below scenarios
    1. Planner filter with not viewed status and recording state ended and recording content state as partial for event
    2. Planner filter with partially viewed status and recording state ended and recording content status as partial for event
    3. Planner filter with only viewed status as partially viewed
    """

    def setup_class(self):
        # Stop ongoing record
        stop_url = make_delete_url("recordingState/inProgress/" + str(booked_ids[0]))
        response = call_ref_url("delete", str(stop_url))
        assert response.status_code == 200
        print "stopped ongoing record"
        sleep(2)

    def test_notViewedStatus_recordingState_ended_recordingContentState_partial(
            self):
        """
        filter_query = 'viewedStatus=notViewed
                        bookingType=event
                        embed=eventBooking
                        recordingState=ended
                        recordingContentState=partial'
        """
        filter_query = 'viewedStatus=notViewed&bookingType=event&embed=eventBooking&recordingState=ended&recordingContentState=partial&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200

        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == False for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] ==
                   'ended' for i in planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'partial' for i in
                   planner_response.json()['content'])

    @pytest.mark.usefixtures('record_playback')
    def test_partiallyViewedStatus_recordingState_ended_recordingContentState_partial(
            self):
        """
        filter_query = 'viewedStatus=partiallyViewed
                        bookingType=event
                        embed=eventBooking
                        recordingState=ended
                        recordingContentState=partial'
        """
        filter_query = 'viewedStatus=partiallyViewed&bookingType=event&embed=eventBooking&recordingState=ended&recordingContentState=partial&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200

        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == True for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] ==
                   'ended' for i in planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'partial' for i in
                   planner_response.json()['content'])

    @pytest.mark.usefixtures('record_playback')
    @pytest.mark.sanity
    def test_plannerFilter_with_partiallyViewedStatus(self):
        """
        Planner query with below filter
        filter_query = 'viewedStatus=partiallyViewed'
        """
        filter_query = 'viewedStatus=partiallyViewed&limit=255'
        response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert response.status_code == 200

        assert all(i["isViewed"] == True for i in
                   response.json()['content'])

    def test_viewedStatus_bookingType_vod_event_recordingState_ended_downloadState_ended_downloadedContentState_complete(
            self):
        """
        filter_query = 'viewedStatus=partiallyViewed
                        bookingType=vod,event
                        embed=eventBooking
                        recordingState=ended
                        downloadState=ended
                        downloadedContentState=complete'
        """
        filter_query = 'viewedStatus=partiallyViewed&embed=eventBooking&bookingType=vod,event&recordingState=ended&downloadState=ended&downloadedContentState=complete&limit=255'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["isViewed"] == True for i in
                   planner_response.json()['content'])

        for obj in planner_response.json()['content']:
            assert obj["booking"]["bookingType"] in ('vod', 'event')
            if obj["booking"]["bookingType"] == 'event':
                assert obj["booking"]["recordingState"] == 'ended'
            else:
                assert obj["booking"]["downloadState"] == 'ended'
                assert obj["booking"]["downloadedContentState"] == 'complete'
