import urllib
from utils import *
from library_utils import *
from conftest import elk_endpoint
import os

'''
    1. Service used in the script = dvb://ac.1.1
    2. This test requires 1 completely recorded events on service dvb://ac.1.1 to be already present in the STB

'''

def setup_module(module):
    # Retrieve ID of first complete recording
    record_complete_url = make_planner_url() + "?recordingContentState=complete"
    response = call_ref_url("get", record_complete_url)
    global pvr_id, listing_response, length
    
    # remove existing bookings
    delete_transcode_bookings()
    
    pvr_id = response.json()["content"][0]["id"]
    body = {
        "bookingType": "event",
        "bookingId": pvr_id,
        "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
        "audioLanguages": ["eng"]
    }
    response = call_ref_url("post", make_transcode_booking_url(), body)
    assert response.status_code == 201
    listing_response = call_ref_url(
        "get", make_transcode_booking_listing_url())
    assert listing_response.status_code == 200
    length = len(listing_response.json()['content'])

    # elk end point data
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_transcodebookings'
    epstruct['method'] = ['get', 'post']
#     epstruct['queryParameters'] = ['reminderBooking',
#                            'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    # Delete recorded content transcode booking
    response = call_ref_url("get", make_transcode_booking_listing_url())
    assert response.status_code == 200
    for i in response.json()["content"]:
        if "transcodeBookings" in i:
            transcode_id = i["transcodeBookings"][0]["id"]
            transcode_delete_url = make_transcode_booking_url() + "/" + \
                urllib.quote_plus(transcode_id)
            response = call_ref_url("delete", transcode_delete_url)
            assert response.status_code == 200
            response = call_ref_url(
                "get", make_transcode_booking_listing_url())
            assert transcode_id not in i

@pytest.mark.mgw
class Test_Booked_transcode_listing:

    @pytest.mark.sanity
    def test_validate_transcodebooking_schema(self):
        for i in range(length):
            if pvr_id in listing_response.json()['content'][i]['id']:
                assert validate_json_draft4(get_schema_path(
                    "transcodebooking.json"), listing_response.json()['content'][i]['transcodeBookings'][0])
                break

    def test_transcode_booking_links_verification(self):
        # Verifying the ID present in different _links property
        global transcode_id
        for i in range(length):
            if pvr_id in listing_response.json()['content'][i]['id']:
                assert urllib.quote_plus(pvr_id) in listing_response.json()['content'][i][
                    'transcodeBookings'][0]['_links']['parent']['href']
    
    @pytest.mark.sanity
    def test_trancoded_content_instance(self):
        content_url = make_base_url() + "/contentInstances/" + urllib.quote_plus(pvr_id)
        print content_url
        response = call_ref_url("get", content_url)
        assert response.status_code == 200
        assert urllib.quote_plus(pvr_id) in response.json()['transcodeBookings'][
            0]['_links']['parent']['href']

    def test_transcoded_event_count(self):
        assert len(listing_response.json()[
                   "content"]) == listing_response.json()["count"]

    @pytest.mark.sanity
    def test_validate_transcode_queueposition(self):
        # Verifying queuepostion is an integer
        for i in range(length):
            if "transcodeBookings" in listing_response.json()['content'][i]:
                assert isinstance(listing_response.json()['content'][i][
                                  'transcodeBookings'][0]['queuePosition'], int)
            else:
                i += 1

    def test_transcodebooking_listing_invalid_signature(self):
        # Validate invalid signature error code
        transcode_booking_url = make_transcode_booking_listing_url() + "s"
        response = call_ref_url("get", transcode_booking_url)
        assert response.status_code == 400

    def test_transcodebooking_listing_invalid_method_test(self):
        # Validate invalid method error code
        response = call_ref_url("post", make_transcode_booking_listing_url())
        assert response.status_code == 405
