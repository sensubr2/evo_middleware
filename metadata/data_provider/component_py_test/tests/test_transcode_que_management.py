from utils import *
from library_utils import *
import urllib
from conftest import elk_endpoint
import os

'''
    1. Service used in the script = dvb://ac.1.1
    2. This test requires 5 completely recorded events on service dvb://ac.1.1 to be already present in the STB
'''

transcode_ids = []

def setup_module(module):
    recording_list = get_recordings_duration("0:5:0")
    # Book 5 events for transcoding
    for i in range(5):
        if recording_list[i]["channel"]["id"] == "dvb://ac.1.1":
            body = {
                "bookingType": "event",
                "bookingId": recording_list[i]['id'],
                "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
                "audioLanguages": ["eng"],
                "subtitleLanguages": ["eng"]
            }
            sleep(2)
            response = call_ref_url("post", make_transcode_booking_url(), body)
            assert response.status_code == 201
            transcode_ids.append(response.json()['id'])

    epstruct = {}
    epstruct['endpoint'] = 'agg_library_transcodebookings'
    epstruct['method'] = ['post']
    epstruct['queryParameters'] = ['bookingtype', 'bookingId', 'transcodeProfileId', 'audioLanguages']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    # Delete all transcode bookings
    delete_transcode_bookings()

    sleep(2)

    # Delete booked future recording
    delete_ongoing_future_bookings()

class Test_transcode_queue_mgmt:

    def test_verify_transcode_queue_positions(self):
        url = make_planner_url() + "?embed=transcodeBooking&transcodeState=booked,transcoding"
        response = call_ref_url("get", url)
        assert response.status_code == 200
        trascode_booking_list = response.json()
        # Verify the queue positions of all transcode bookings and ongoing transcodings
        for i in range(len(transcode_ids)):
            for j in range(len(trascode_booking_list['content'])):
                if transcode_ids[i] == trascode_booking_list['content'][j]['transcodeBookings'][0]['id']:
                    assert trascode_booking_list['content'][j]['transcodeBookings'][0]['queuePosition'] == (i+1)

    def test_verify_change_from_booked_to_transcoding_state(self):
        # Change queue position of 4th booked event to 2
        body = {
            "queuePosition": 2
        }
        response = call_ref_url("put", make_transcode_booking_url() + "/" + transcode_ids[3] + "/queuePosition",body)
        assert response.status_code == 200
        sleep(5)
        url = make_planner_url() + "?embed=transcodeBooking&transcodeState=booked,transcoding,suspended"
        response = call_ref_url("get", url)
        assert response.status_code == 200
        queue_pos = response.json()
        for i in range(len(transcode_ids)):
            # Verify the queue position and state of the transcoding event after queue position change
            if queue_pos['content'][i]['transcodeBookings'][0]['id'] == transcode_ids[3]:
                assert queue_pos['content'][i]['transcodeBookings'][0]['queuePosition'] == 2
                assert queue_pos['content'][i]['transcodeBookings'][0]['transcodeState'] == 'transcoding'

            # Verify the queue position and state of the suspended event after queue position change
            if queue_pos['content'][i]['transcodeBookings'][0]['id'] == transcode_ids[1]:
                assert queue_pos['content'][i]['transcodeBookings'][0]['queuePosition'] == 3
                assert queue_pos['content'][i]['transcodeBookings'][0]['transcodeState'] == 'suspended'

    def test_verify_change_from_suspended_to_transcoding_state(self):
        # Change queue position of 3rd suspended event to 1.
        body = {
            "queuePosition": 1
        }
        response = call_ref_url("put", make_transcode_booking_url() + "/" + transcode_ids[1] + "/queuePosition",body)
        assert response.status_code == 200
        sleep(5)
        url = make_planner_url() + "?embed=transcodeBooking&transcodeState=booked,transcoding,suspended"
        response = call_ref_url("get", url)
        assert response.status_code == 200
        queue_pos = response.json()
        for i in range(len(transcode_ids)):
            # Verify the queue position and state of the transcoding event after queue position change
            if queue_pos['content'][i]['transcodeBookings'][0]['id'] == transcode_ids[1]:
                assert queue_pos['content'][i]['transcodeBookings'][0]['queuePosition'] == 1
                assert queue_pos['content'][i]['transcodeBookings'][0]['transcodeState'] == 'transcoding'

            # Verify the queue position and state of the suspended event after queue position change
            if queue_pos['content'][i]['transcodeBookings'][0]['id'] == transcode_ids[3]:
                assert queue_pos['content'][i]['transcodeBookings'][0]['queuePosition'] == 3
                assert queue_pos['content'][i]['transcodeBookings'][0]['transcodeState'] == 'suspended'

    def test_verify_all_transcodings_completed(self):
        # Wait for all the transcodings to complete
        sleep(400)
        response = call_ref_url("get", make_transcode_booking_listing_url())
        assert response.status_code == 200
        complete_resp = response.json()
        # Verify transcodeState, transcodePercentage and download link for all completed transcodings
        for i in range(len(transcode_ids)):
            for j in range(len(complete_resp['content'])):
                if transcode_ids[i] == complete_resp['content'][j]['transcodeBookings'][0]['id']:
                    assert complete_resp['content'][j]['transcodeBookings'][0]['transcodeState'] == 'completed'
                    assert complete_resp['content'][j]['transcodeBookings'][0]['transcodePercentage'] == 100
                    assert complete_resp['content'][j]['transcodeBookings'][0]['_links']['download']['href'] is not None
