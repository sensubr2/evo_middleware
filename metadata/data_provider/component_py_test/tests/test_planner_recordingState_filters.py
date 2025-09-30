import pytest
from utils import call_ref_url, get_schema_path, validate_json_draft4
from content_utils import get_schedule_from_cmdc
from playback_utils import make_playout_url
from library_utils import make_booking_url, make_delete_url,\
    make_booking_filter_url, delete_ongoing_future_bookings
from time import sleep
from device_utils import get_STB_deviceId
from conftest import elk_endpoint
import os


__author__ = 'ssuansia'


def setup_module(module):
    print "\n\n< Planner filter > module level SETUP ..."
    global planner_ref_schema, data, booked_ids, device_Id
    planner_ref_schema = get_schema_path('libraryPlanner.json')
    booked_ids = []
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 2)
    device_Id = get_STB_deviceId()
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    # Tune to service "dvb://ac.1.1"
    body = {'id': str('dvb://ac.1.1')}
    response = call_ref_url('put',make_playout_url(device_Id),body)

    # Book for on going event
    body = {
        "contentInstanceId": str(data[data.keys()[0]][0]),
        "bookingType": "event"}
    booked_response = call_ref_url('post',make_booking_url(), body)
    sleep(5)

    booked_ids.append(booked_response.json()['id'])

    for service in data.keys():
        for content in data[service]:
            body = {
                "contentInstanceId": content,
                "bookingType": "event"}
            response = call_ref_url('post',make_booking_url(), body)
            if (response.status_code == 201):
                print "INFO: booking success: " + str(response.json()['id'])
                booked_ids.append(response.json()['id'])
            else:
                print "ERROR: unable to book id: " + str(content)
                print response.json()['errors']

    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = ['get']
    epstruct['queryParameters'] = ['recordingState', 'recordingContentState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

def teardown_module(module):
    "\n\n< Planner filter > module level TEARDOWN ..."
    for i in booked_ids:
        print "Delete id: " + str(i)
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

@pytest.mark.planner
class TestPlannerFilterExclusiveRecordingStateRecordingContentState:
    ### BOOKINGTYPE & EMBED & RECORDINGSTATE

    def test_bookingtype_embed_recordingState_notstrted(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] == 'notStarted' for i in
                   planner_response.json()['content'])

    def test_bookingtype_embed_recordingState_inprogress(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] == 'inProgress' for i in
                   planner_response.json()['content'])

    @pytest.mark.sanity
    def test_bookingtype_embed_recordingState_ended(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=ended'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] == 'ended' for i in
                   planner_response.json()['content'])

    def test_bookingtype_embed_recordingState_failed(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] == 'failed' for i in
                   planner_response.json()['content'])
    
    @pytest.mark.sanity
    def test_bookingtype_embed_recordingState_all(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,inProgress,ended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(
            i["booking"]["recordingState"] in [
                'notStarted',
                'inProgress',
                'ended',
                'failed'] for i in planner_response.json()['content'])

    ### BOOKINGTYPE & EMBED & RECORDINGCONTENTSTATE
    def test_bookingtype_embed_recordingContentState_empty(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingContentState=empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'empty' for i in
                   planner_response.json()['content'])

    def test_bookingtype_embed_recordingContentState_partial(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingContentState=partial'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'partial' for i in
                   planner_response.json()['content'])

    def test_bookingtype_embed_recordingContentState_complete(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingContentState=complete'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'complete' for i in
                   planner_response.json()['content'])
 
    @pytest.mark.sanity
    def test_bookingtype_embed_recordingContentState_all(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingContentState=complete,partial,empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        for obj in planner_response.json()['content']:
            assert (
                obj["booking"]["recordingContentState"] == 'empty') or (
                obj["booking"]["recordingContentState"] == 'partial') or (
                obj["booking"]["recordingContentState"] == 'complete')

@pytest.mark.planner
class TestPlannerFilterCombinedRecordingStateRecordingContentState:
    ### BOOKINGTYPE & EMBED &  RECORDINGSTATE & RECORDINGCONTENTSTATE

    @pytest.mark.sanity
    def test_recordingState_notStarted_inProgress_ended_recordingContentState_complete(
            self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,inProgress,ended&recordingContentState=complete'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(
            i["booking"]["recordingState"] in [
                'notStarted',
                'inProgress',
                'ended'] for i in planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'complete' for i in
                   planner_response.json()['content'])

    def test_recordingState_notStarted_inProgress_ended_recordingContentState_partial(
            self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,inProgress,ended&recordingContentState=partial'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(
            i["booking"]["recordingState"] in [
                'notStarted',
                'inProgress',
                'ended'] for i in planner_response.json()['content'])

        for obj in planner_response.json()['content']:
            assert obj["booking"]["recordingContentState"] == 'partial' and (
                obj["booking"]["recordingState"] == 'inProgress' or obj["booking"]["recordingState"] == 'ended')
        assert all(i["booking"]["recordingContentState"] == 'partial' for i in
                   planner_response.json()['content'])

    def test_recordingState_notStarted_inProgress_ended_recordingContentState_empty(
            self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,inProgress,ended&recordingContentState=empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(
            i["booking"]["recordingState"] in [
                'notStarted',
                'inProgress',
                'ended'] for i in planner_response.json()['content'])
        print("nagesh::::empty and notStarted")
        for obj in planner_response.json()['content']:
            assert obj["booking"]["recordingContentState"] == 'empty' and (
                obj["booking"]["recordingState"] == 'notStarted' or obj["booking"]["recordingState"] == 'failed')

    def test_recordingState_notStarted_inProgress_recordingContentState_empty(
            self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,inProgress&recordingContentState=empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(
            i["booking"]["recordingState"] in [
                'notStarted',
                'inProgress'] for i in planner_response.json()['content'])
        print("nagesh::::empty and notStarted")
        for obj in planner_response.json()['content']:
            assert obj["booking"]["recordingContentState"] == 'empty' and (
                obj["booking"]["recordingState"] == 'notStarted' or obj["booking"]["recordingState"] == 'failed')

    def notest_recordingState_notStarted_inProgress_recordingContentState_partial(
            self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,inProgress&recordingContentState=partial'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 204

    def test_recordingState_notStarted_ended_recordingContentState_empty(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,ended&recordingContentState=empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] == 'notStarted' for i in
                   planner_response.json()['content'])

        for obj in planner_response.json()['content']:
            assert obj["booking"]["recordingContentState"] == 'empty' and (
                obj["booking"]["recordingState"] == 'notStarted')

    def test_recordingState_notStarted_ended_recordingContentState_complete(
            self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,ended&recordingContentState=complete'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] in ['notStarted', 'ended']
                   for i in planner_response.json()['content'])

        for obj in planner_response.json()['content']:
            assert obj["booking"]["recordingContentState"] == 'complete' and obj[
                "booking"]["recordingState"] == 'ended'

    def test_recordingState_notStarted_failed_recordingContentState_empty(
            self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,failed&recordingContentState=empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] in ['notStarted', 'failed']
                   for i in planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'empty' for i in
                   planner_response.json()['content'])

    def test_recordingState_ended_failed_recordingContentState_empty(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=ended,failed&recordingContentState=empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] in ['failed', 'ended']
                   for i in planner_response.json()['content'])

        for obj in planner_response.json()['content']:
            assert obj["booking"]["recordingContentState"] == 'empty' and obj[
                "booking"]["recordingState"] == 'failed'

    def test_recordingState_inProgress_failed_recordingContentState_empty(
            self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress,failed&recordingContentState=empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] in ['inProgress', 'failed']
                   for i in planner_response.json()['content'])

        for obj in planner_response.json()['content']:
            assert obj["booking"]["recordingContentState"] == 'empty' and obj[
                "booking"]["recordingState"] == 'failed'
 
    @pytest.mark.sanity
    def test_recordingState_notStarted_inProgress_ended_failed_recordingContentState_complete_partial_empty(
            self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted,inProgress,ended,failed&recordingContentState=complete,partial,empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(
            i["booking"]["recordingState"] in [
                'notStarted',
                'inProgress',
                'ended',
                'failed'] for i in planner_response.json()['content'])

        assert all(
            i["booking"]["recordingContentState"] in [
                'complete',
                'partial',
                'empty'] for i in planner_response.json()['content'])

    def test_recordingState_ended_recordingContentState_complete(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=ended&recordingContentState=complete'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] == 'ended' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'complete' for i in
                   planner_response.json()['content'])

    def test_recordingState_ended_recordingContentState_partial(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=ended&recordingContentState=partial'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] == 'ended' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'partial' for i in
                   planner_response.json()['content'])

    def notest_recordingState_inProgress_recordingContentState_partial(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress&recordingContentState=partial'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 204

    def test_recordingState_notStarted_recordingContentState_empty(self):
        filter_query = 'bookingType=event&embed=eventBooking&recordingState=notStarted&recordingContentState=empty'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())

        assert all(i["booking"]["bookingType"] == 'event' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingState"] == 'notStarted' for i in
                   planner_response.json()['content'])

        assert all(i["booking"]["recordingContentState"] == 'empty' for i in
                   planner_response.json()['content'])

    def test_bookingType_vod_event_recordingState_inProgress_ended_downloadState_ended_downloadedContentState_complete(
            self):
        filter_query = 'embed=eventBooking&bookingType=vod,event&recordingState=inProgress,ended&downloadState=ended&downloadedContentState=complete'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())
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
            Description: Error code 400 for bookingType=event & downloadState=notStarted,inProgress,ended,suspended,failed
                                            bookingType=event & downloadedContentState=empty,partial,complete
                                            bookingType=event & downloadState & downloadedContentState
        """
    filter = 'embed=eventBooking&bookingType=event&downloadState=notStarted'
    vod_recordingState_url = make_booking_filter_url(filter)
    response = call_ref_url('get',vod_recordingState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=event&downloadState=inProgress'
    vod_recordingState_url = make_booking_filter_url(filter)
    response = call_ref_url('get',vod_recordingState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=event&downloadState=ended'
    vod_recordingState_url = make_booking_filter_url(filter)
    response = call_ref_url('get',vod_recordingState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=event&downloadState=suspended'
    vod_recordingState_url = make_booking_filter_url(filter)
    response = call_ref_url('get',vod_recordingState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=event&downloadState=failed'
    vod_recordingState_url = make_booking_filter_url(filter)
    response = call_ref_url('get',vod_recordingState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=event&downloadedContentState=empty'
    vod_recordingContentState_url = make_booking_filter_url(filter)
    response = call_ref_url('get',vod_recordingContentState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=event&downloadedContentState=partial'
    vod_recordingContentState_url = make_booking_filter_url(filter)
    response = call_ref_url('get',vod_recordingContentState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=event&downloadedContentState=complete'
    vod_recordingContentState_url = make_booking_filter_url(filter)
    response = call_ref_url('get',vod_recordingContentState_url)
    assert response.status_code == 400

    filter = 'embed=eventBooking&bookingType=event&downloadState=notStarted&downloadedContentState=empty'
    vod_recordingContentState_url = make_booking_filter_url(filter)
    response = call_ref_url('get',vod_recordingContentState_url)
    assert response.status_code == 400
