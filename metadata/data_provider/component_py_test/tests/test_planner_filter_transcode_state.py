from utils import *
from library_utils import *
from content_utils import get_schedule_from_cmdc, get_schedule_from_cmdc_season
from device_utils import get_STB_deviceId
from playback_utils import *
import urllib
from time import sleep
from conftest import elk_endpoint
import os

'''
    1. Service used in the script = dvb://ac.1.1
    2. This test requires 3 completely recorded events on service dvb://ac.1.1 to be already present in the STB
    3. This test requires 3 partially recorded events on service dvb://ac.1.1 to be already present in the STB
    4. Transcoding can only be done on events recorded on dvb://ac.1.1
'''

pvr_id_complete = []
pvr_id_partial = []
pvr_id_future = []
booked_ids = []


def setup_module(module):
    # Delete existing transcode bookings
    delete_transcode_bookings()

    sleep(2)

    # Delete existing ongoing/future recordings
    delete_ongoing_future_bookings()
    
    # Retrieve ID of first complete recording
    record_complete_url = make_planner_url() + "?recordingContentState=complete"
    response = call_ref_url("get", record_complete_url)
    length = len(response.json()['content'])
    for i in range(length):
        if response.json()["content"][i]["channel"]["id"] == "dvb://ac.1.1":
            pvr_id_complete.append(response.json()["content"][i]["id"])

    # Retrieve ID of first partial recording
    record_partial_url = make_planner_url() + "?recordingContentState=partial"
    response = call_ref_url("get", record_partial_url)
    length = len(response.json()['content'])
    for i in range(length):
        if response.json()["content"][i]["channel"]["id"] == "dvb://ac.1.1":
            pvr_id_partial.append(response.json()["content"][i]["id"])

    # Book 5 future events for recording and retrieve it's ID
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 12)
    i = 2
    while i <= 6:
        contentInstanceId = data[data.keys()[0]][i]
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url("post", make_booking_url(), body)
        assert response.status_code == 201
        pvr_id_future.append(response.json()['id'])
        i += 1

    # Book a future series for recording and retrieve its ID
    device_Id = get_STB_deviceId()
    body = {"id": "dvb://ac.1.c8"}  # LCN = 200
    response = call_ref_url('put', make_playout_url(device_Id), body)
    assert response.status_code == 200
    data = get_schedule_from_cmdc_season(['dvb://ac.1.c8'], 1)
    contentInstanceId = data[data.keys()[0]][1]
    body = {
        "contentInstanceId": contentInstanceId,
        "bookingType": "season"
    }
    response = call_ref_url('post', make_booking_url(), body)
    assert response.status_code == 201
    booked_ids.append(response.json()['id'])
    sleep(3)

    # elk end point data
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = ['get']
    epstruct['queryParameters'] = ['bookingType', 'embed', 'recordingContentState', 'transcodeState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    # Delete all transcode bookings
    delete_transcode_bookings()

    sleep(2)

    # Delete booked future recording
    delete_ongoing_future_bookings()

@pytest.mark.mgw
class Test_Transcode_State_Filter:
    @pytest.mark.sanity
    def test_transcodeState_transcoding_validation(self):
        # Send a transcode booking request for a completed recording
        i = 0
        while i <= len(pvr_id_complete)-2:
            body = {
                "bookingType": "event",
                "bookingId": pvr_id_complete[i],
                "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
                "audioLanguages": ["eng"]
            }
            sleep(5)
            response = call_ref_url("post", make_transcode_booking_url(), body)
            assert response.status_code == 201
            i += 1
        sleep(5)
        transcode_complete_filter_url = make_planner_url() + "?bookingType=event&transcodeState=transcoding&embed=transcodeBooking&limit=255"
        response = call_ref_url("get", transcode_complete_filter_url)
        assert response.status_code == 200
        assert response.json()["content"][0]["id"] == pvr_id_complete[0]
        for i in response.json()['content']:
            assert i['transcodeBookings'][0]['transcodeState'] == 'transcoding'

    def test_transcodeState_booked_validation(self):
        i = 0
        while i <= len(pvr_id_future)-1:
            body = {
                "bookingType": "event",
                "bookingId": pvr_id_future[i],
                "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
                "audioLanguages": ["eng"]
            }
            response = call_ref_url("post", make_transcode_booking_url(), body)
            assert response.status_code == 201
            i += 1
        sleep(5)
        transcode_booking_filter_url = make_planner_url() + "?bookingType=event&transcodeState=booked&embed=transcodeBooking&limit=255"
        response = call_ref_url("get", transcode_booking_filter_url)
        assert response.status_code == 200
        for i in response.json()['content']:
            assert i['transcodeBookings'][0]['transcodeState'] == 'booked'

    def test_completeRecording_transcodeState_validation(self):
        # Creating a filter with recordingContentState and embed=transcodeBooking
        filter_parameter = "?recordingContentState=complete&transcodeState=transcoding&embed=transcodeBooking&limit=255"
        transcode_complete_filter_url = make_planner_url() + filter_parameter
        response = call_ref_url("get", transcode_complete_filter_url)
        assert response.status_code == 200
        assert response.json()["content"][0]["id"] == pvr_id_complete[0]
        assert response.json()['content'][0]['transcodeBookings'][0]['transcodeState'] == 'transcoding'

    def test_partialRecording_transcodeState_validation(self):
        i = 0
        while i <= len(pvr_id_partial)-1:
            body = {
                "bookingType": "event",
                "bookingId": pvr_id_partial[i],
                "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
                "audioLanguages": ["eng"]
            }
            response = call_ref_url("post", make_transcode_booking_url(), body)
            assert response.status_code == 201
            i += 1
        filter_parameter = "?recordingContentState=partial&transcodeState=booked&embed=transcodeBooking&limit=255"
        transcode_complete_filter_url = make_planner_url() + filter_parameter
        response = call_ref_url("get", transcode_complete_filter_url)
        assert response.status_code == 200
        assert response.json()["content"][0]["id"] == pvr_id_partial[0]
        for i in response.json()['content']:
            assert i['transcodeBookings'][0]['transcodeState'] == 'booked'

    def test_completeRecording_transcodeStates_combination_validation(self):
        # Creating a filter with recordingContentState as complete and combination of transcode states
        filter_parameter = "?recordingContentState=complete&transcodeState=transcoding,booked&embed=transcodeBooking,eventBooking&limit=255"
        transcode_complete_filter_url = make_planner_url() + filter_parameter
        response = call_ref_url("get", transcode_complete_filter_url)
        assert response.status_code == 200
        for i in response.json()['content']:
            assert i['transcodeBookings'][0] == 'transcoding' or 'booked'
            assert i['booking']['recordingContentState'] =='complete'

    def test_partialRecording_transcodeStates_combination_validation(self):
        # Creating a filter with recordingContentState as partial and combination of transcode states
        filter_parameter = "?recordingContentState=partial&transcodeState=transcoding,booked,completed&embed=transcodeBooking,eventBooking&limit=255"
        transcode_complete_filter_url = make_planner_url() + filter_parameter
        response = call_ref_url("get", transcode_complete_filter_url)
        assert response.status_code == 200
        for i in response.json()['content']:
            assert i['transcodeBookings'][0] == 'transcoding' or 'booked' or 'completed'
            assert i['booking']['recordingContentState'] == 'partial'

    def test_content_not_available_scenario1(self):
        filter_parameter = "?bookingType=event&transcodeState=completed"
        filter_url = make_planner_url() + filter_parameter
        response = call_ref_url("get", filter_url)
        assert response.status_code == 204

    def test_content_not_available_scenario2(self):
        filter_parameter = "?recordingState=inProgress&transcodeState=completed"
        filter_url = make_planner_url() + filter_parameter
        response = call_ref_url("get", filter_url)
        assert response.status_code == 204

    def test_invalid_signature(self):
        filter_parameter = "?bookingType=event&transcodeState=complete"
        filter_url = make_planner_url() + filter_parameter
        response = call_ref_url("get", filter_url)
        assert response.status_code == 400
        assert response.json()['id'] == "BAD_REQUEST"
        assert response.json()['errors'] == ["The server is unable to process this request because a required parameter is either missing or malformed"]

    def test_invalid_method(self):
        filter_parameter = "?bookingType=event&transcodeState=booked"
        filter_url = make_planner_url() + filter_parameter
        response = call_ref_url("post", filter_url)
        assert response.status_code == 405
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"
        assert response.json()['errors'] == ["The request method is not supported"]

    def test_seasonId_transcode_filter_validation(self):
        response = call_ref_url("get", make_planner_url())
        for i in response.json()['content']:
            if "episodes" in i['_links']:
                season_url = i['_links']['episodes']['href']
        url = make_base_url() + season_url
        response = call_ref_url("get", url)
        assert response.status_code == 200
        episode_id = response.json()['content'][0]['id']
        body = {
            "bookingType": "event",
            "bookingId": episode_id,
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 201
        episode_transcode_url = url + "&transcodeState=transcoding,booked,completed&embed=transcodeBooking"
        response = call_ref_url("get", episode_transcode_url)
        assert response.status_code == 200

