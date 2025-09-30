from utils import *
from content_utils import *
from library_utils import *
from conftest import elk_endpoint


def setup_module(module):
    global planner_reminder_schema, data, transcode_booked_id, reminder_booked_id, valid_url, error_schema, pvr_id_complete
    # Get JSON schema
    error_schema = get_schema_path("error.json")
    planner_reminder_schema = get_schema_path('libraryPlanner.json')
    # Defile urls
    valid_url = make_planner_url() + "?embed=reminderBooking"
    reminder_url = make_reminder_url()
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    delete_reminder_bookings()
    delete_transcode_bookings()
    
    # define variables
    transcode_booked_id = []
    reminder_booked_id = []
    pvr_id_complete = []
    # Get Schedules
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 5)
    # Transcode bokking
    record_complete_url = make_planner_url() + "?recordingContentState=complete,partial"
    response = call_ref_url("get", record_complete_url)
    length = len(response.json()['content'])
    for i in range(length):
        if response.json()["content"][i]["channel"]["id"] in ["dvb://ac.1.1", 'dvb://ac.2.104']:
            pvr_id_complete.append(response.json()["content"][i]["id"])

    body = {
        "bookingType": "event",
        "bookingId": pvr_id_complete[0],
        "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
        "audioLanguages": ["eng"]
    }
    response = call_ref_url("post", make_transcode_booking_url(), body)
    assert response.status_code == 201
    transcode_booked_id.append(response.json()['id'])
    # Book reminders
    for service in data.keys():
        for content in data[service][3:15]:
            print "reminderState: %s " % content
            body = {
                "contentInstanceId": content,
                "bookingType": "event"}
            response = call_ref_url("post", reminder_url, body)
            assert response.status_code == 201
            if (response.status_code == 201):
                reminder_booked_id.append(response.json()['id'])
    # elk end point data
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = 'get'
    epstruct['queryParameters'] = 'reminderBooking,reminderState,downloadState,recordingState'
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    for id in transcode_booked_id:
        response = call_ref_url(
            "delete", make_transcode_booking_url() + '/' + str(id))
    for id in reminder_booked_id:
        response = call_ref_url("delete", make_reminder_url() + '/' + str(id))


@pytest.mark.planner
class TestPlannerReminderBooking:

    @pytest.mark.sanity
    def test_embed_reminderbooking(self):
        response = call_ref_url("get", valid_url)
        assert response.status_code == 200
        assert len(response.json()["content"]) == response.json()["count"]
        for index, item in enumerate(response.json()["content"]):
            item_keys = item.keys()
            if "reminder" in item_keys:
                reminderBooking = item["reminder"]
                assert reminderBooking["id"] is not None
                assert reminderBooking["bookingType"] == "event"
                assert reminderBooking["contentInstanceId"] is not None
                assert reminderBooking["reminderState"] == "booked"
                assert reminderBooking["targetDevices"] is not None
                assert reminderBooking["created"] is not None
                assert reminderBooking["lastModified"] is not None
                assert reminderBooking["_links"][
                    "reminderEvent"]["href"] is not None
                assert reminderBooking["_links"]["self"]["href"] is not None
                expected_self_url = '/agg/library/reminders/' + \
                    urllib.quote_plus(str(reminderBooking["id"]))
                assert reminderBooking["_links"][
                    "self"]["href"] == expected_self_url
                expected_reminder_url = '/contentInstances/' + \
                    urllib.quote_plus(
                        str(reminderBooking["contentInstanceId"]))
                assert reminderBooking["_links"]["reminderEvent"][
                    "href"] == expected_reminder_url

    @pytest.mark.sanity
    def test_embed_reminder_schema(self):
        response = call_ref_url("get", valid_url)
        assert response.status_code == 200
        json_data = response.json()
        assert validate_json_draft4(planner_reminder_schema, json_data)

    def no_test_embed_reminder_validate_when_no_booking(self):
        for id in reminder_booked_id:
            response = call_ref_url("delete", make_delete_url(id))
        response = call_ref_url("get", valid_url)
        assert response.status_code == 200
        for index, item in enumerate(response.json()["content"]):
            item_keys = item.keys()
            if "reminder" in item_keys:
                reminderBooking = item["reminder"]


@pytest.mark.planner
class TestPlannerReminderErrorcode:

    def test_embed_reminder_invalid_method(self):
        response = call_ref_url("put", valid_url)
        assert response.status_code == 405
        json_data = response.json()
        assert validate_json_draft4(error_schema, json_data)

    def test_embed_reminder_wrong_url_missing_param(self):
        invalid_url = make_planner_url() + str("?embed=")
        response = call_ref_url("get", invalid_url)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema, json_data)

    def test_embed_reminder_wrong_url_incorrect_string(self):
        invalid_url = make_planner_url() + str("?embbbed=reminderBooking")
        response = call_ref_url("get", invalid_url)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema, json_data)

    def test_embed_reminder_wrong_url_character_missing(self):
        invalid_url = make_planner_url() + str("?embed==reminderbook")
        response = call_ref_url("get", invalid_url)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema, json_data)

    def test_embed_reminder_wrong_url_casesensitive(self):
        invalid_url = make_planner_url() + str("?embed==reminderbooking")
        response = call_ref_url("get", invalid_url)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema, json_data)

    def test_embed_reminder_wrong_url_casesensitive1(self):
        invalid_url = make_planner_url() + str("?embed=REMINDERBOOKING")
        response = call_ref_url("get", invalid_url)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema, json_data)

    def test_embed_reminder_wrong_url_extra_characters(self):
        invalid_url = make_planner_url() + str("?embed==reminderbooking123")
        response = call_ref_url("get", invalid_url)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema, json_data)

    def test_embed_reminder_wrong_url_with_filter(self):
        invalid_url = make_planner_url() + str("?sort==title&embed=reminderBooking")
        response = call_ref_url("get", invalid_url)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema, json_data)


class TestReminderStateFilters:
    # REMINDERSTATE WITH ('transcodeState','recordingState','downloadState')

    def test_embed_with_reminderBooking(self):
        filter_query = 'embed=reminderBooking&reminderState=booked,reminded'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_reminder_schema,
                                    planner_response.json())

        assert all(i["reminder"]["reminderState"] in ['booked', 'reminded'] for i in
                   planner_response.json()['content'])

    def test_embed_downloadState(self):
        filter_query = 'embed=reminderBooking,eventBooking&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
#         assert validate_json_draft4(error_schema, json_data)
        assert validate_json_draft4(planner_reminder_schema,
                                    planner_response.json())
        for i in planner_response.json()['content']:
            if (i.has_key('booking') and i['booking']['bookingType'] == 'vod'):
                assert i["booking"]["downloadState"] in [
                    'notStarted', 'inProgress', 'ended', 'suspended', 'failed']
            if (i.has_key('reminder')):
                assert i["reminder"]["reminderState"] in ['booked', 'reminded']

    def test_embed_recordingState_error_400(self):
        filter_query = 'embed=reminderBooking&reminderState=booked,reminded&recordingState=notStarted,inProgress,ended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_recordingState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&recordingState=notStarted,inProgress,ended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400

    def test_embed_transcodeState_error_400(self):
        filter_query = 'embed=reminderBooking&reminderState=booked,reminded&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_transcodeState_downloadState(self):
        filter_query = 'embed=reminderBooking,eventBooking,transcodeBooking&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        for i in planner_response.json()['content']:
            if (i.has_key('booking') and i['booking']['bookingType'] == 'vod'):
                assert i["booking"]["downloadState"] in [
                    'notStarted', 'inProgress', 'ended', 'suspended', 'failed']
            if (i.has_key('reminder')):
                assert i["reminder"]["reminderState"] in ['booked', 'reminded']

            if (i.has_key('transcodeBookings')):
                assert i["transcodeBookings"]["transcodeState"] in [
                    'booked', 'transcoding', 'suspended', 'completed', 'failed']

    def test_embed_transcodeState_recordingState_error_400(self):
        filter_query = 'embed=reminderBooking&reminderState=booked,reminded&recordingState=notStarted,inProgress,ended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_transcodeState_recordingState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&recordingState=notStarted,inProgress,ended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    # REMINDERSTATE WITH
    # ('bookingType=vod','transcodeState','recordingState','downloadState')

    def test_embed_reminderBooking_vod_error_400(self):
        filter_query = 'embed=reminderBooking&bookingType=vod&reminderState=booked,reminded'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_vod_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=vod&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_vod_recordingState_error_400(self):
        filter_query = 'embed=reminderBooking&bookingType=vod&reminderState=booked,reminded&recordingState=notStarted,inProgress,ended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_vod_recordingState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=vod&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&recordingState=notStarted,inProgress,ended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_vod_transcodeState_error_400(self):
        filter_query = 'embed=reminderBooking&bookingType=vod&reminderState=booked,reminded&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_vod_transcodeState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=vod&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_vod_transcodeState_recordingState_error_400(self):
        filter_query = 'embed=reminderBooking&bookingType=vod&reminderState=booked,reminded&recordingState=notStarted,inProgress,ended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_vod_transcodeState_recordingState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventbooking&bookingType=vod&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&recordingState=notStarted,inProgress,ended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    # REMINDERSTATE WITH
    # ('bookingType=event','transcodeState','recordingState','downloadState')

    def test_embed_reminderBooking_event(self):
        filter_query = 'embed=reminderBooking&bookingType=event&reminderState=booked,reminded'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_reminder_schema,
                                    planner_response.json())
        for i in planner_response.json()['content']:
            if (i.has_key('reminder')):
                assert i["reminder"]["reminderState"] in ['booked', 'reminded']
                assert i["reminder"]["bookingType"] == 'event'

    def test_embed_event_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=event&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_event_recordingState_error_400(self):
        filter_query = 'embed=reminderBooking&bookingType=event&reminderState=booked,reminded&recordingState=notStarted,inProgress,ended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_event_recordingState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=event&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&recordingState=notStarted,inProgress,ended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_event_transcodeState_error_400(self):
        filter_query = 'embed=reminderBooking&bookingType=event&reminderState=booked,reminded&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_event_transcodeState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=event&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_event_transcodeState_recordingState_error_400(self):
        filter_query = 'embed=reminderBooking&bookingType=event&reminderState=booked,reminded&recordingState=notStarted,inProgress,ended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_event_transcodeState_recordingState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=event&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&recordingState=notStarted,inProgress,ended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    # REMINDERSTATE WITH
    # ('bookingType=event,vod','transcodeState','recordingState','downloadState')

    def test_embed_reminderBooking_event_vod(self):
        filter_query = 'embed=reminderBooking&bookingType=vod,event&reminderState=booked,reminded'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_reminder_schema,
                                    planner_response.json())
        for i in planner_response.json()['content']:
            if (i.has_key('reminder')):
                assert i["reminder"]["reminderState"] in ['booked', 'reminded']
                assert i["reminder"]["bookingType"] in ['event', 'vod']

    def test_embed_event_vod_downloadState(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=vod,event&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_reminder_schema,
                                    planner_response.json())
        for i in planner_response.json()['content']:
            if (i.has_key('reminder')):
                assert i["reminder"]["reminderState"] in ['booked', 'reminded']
                assert i["reminder"]["bookingType"] in ['event', 'vod']
            if (i.has_key('booking') and i['booking']['bookingType'] == 'vod'):
                assert i["booking"]["downloadState"] in [
                    'notStarted', 'inProgress', 'ended', 'suspended', 'failed']

    def test_embed_event_vod_recordingState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=vod,event&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&recordingState=notStarted,inProgress,ended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_event_vod_recordingState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=vod,event&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&recordingState=notStarted,inProgress,ended,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_event_vod_transcodeState_error_400(self):
        filter_query = 'embed=reminderBooking&bookingType=vod,event&reminderState=booked,reminded&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400

    def test_embed_event_vod_transcodeState_downloadState(self):
        filter_query = 'embed=reminderBooking,eventBooking,transcodeBooking&bookingType=vod,event&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_reminder_schema,
                                    planner_response.json())
        for i in planner_response.json()['content']:
            if (i.has_key('reminder')):
                assert i["reminder"]["reminderState"] in ['booked', 'reminded']
                assert i["reminder"]["bookingType"] in ['event', 'vod']
            if (i.has_key('booking') and i['booking']['bookingType'] == 'vod'):
                assert i["booking"]["downloadState"] in [
                    'notStarted', 'inProgress', 'ended', 'suspended', 'failed']
            if (i.has_key('transcodeBookings')):
                assert i["transcodeBookings"]["transcodeState"] in [
                    'booked', 'transcoding', 'suspended', 'completed', 'failed']

    def test_embed_event_vod_transcodeState_recordingState_error_400(self):
        filter_query = 'embed=reminderBooking&bookingType=vod,event&reminderState=booked,reminded&recordingState=notStarted,inProgress,ended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())

    def test_embed_event_vod_transcodeState_recordingState_downloadState_error_400(self):
        filter_query = 'embed=reminderBooking,eventBooking&bookingType=vod,event&reminderState=booked,reminded&downloadState=notStarted,inProgress,ended,suspended,failed&recordingState=notStarted,inProgress,ended,failed&transcodeState=booked,transcoding,suspended,completed,failed'
        planner_response = call_ref_url(
            'get', make_booking_filter_url(filter_query))
        assert planner_response.status_code == 400
        assert validate_json_draft4(error_schema,
                                    planner_response.json())
