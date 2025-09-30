from time import sleep

from content_utils import get_schedule_from_cmdc, get_contentInstance_resource_url
from utils import *
from library_utils import *
import urllib
from conftest import elk_endpoint
import os

'''
    1. Service used in the script = dvb://ac.1.1
    2. This test requires 3 completely recorded events on service dvb://ac.1.1 to be already present in the STB
    3. This test requires 4 partially recorded events on service dvb://ac.1.1 to be already present in the STB
    4. Transcoding can only be done on events recorded on dvb://ac.1.1
'''


pvr_id_complete = []
pvr_id_future = []

def setup_module(module):
    # Delete existing transcode bookings
    delete_transcode_bookings()

    sleep(2)

    # Delete existing ongoing/future recordings
    delete_ongoing_future_bookings()

    # Retrieve ID of first complete recording
    global transcode_id, pvr_id_partial, contentInstanceId, pvr_id_future
    record_complete_url = make_planner_url() + "?recordingContentState=complete"
    response = call_ref_url("get", record_complete_url)
    length = len(response.json()['content'])
    for i in range(length):
        if response.json()["content"][i]["channel"]["id"] == "dvb://ac.1.1":
            pvr_id_complete.append(response.json()["content"][i]["id"])

    # Retrieve ID of first partial recording
    record_partial_url = make_planner_url() + "?recordingContentState=partial"
    response = call_ref_url("get", record_partial_url)
    pvr_id_partial = response.json()["content"][0]["id"]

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

@pytest.mark.mgw
class Test_Transcode_Booking:

    @pytest.mark.sanity
    def test_transcode_booking_schema_validation(self):
        # Send a transcode booking request for a completed recording
        global transcode_id
        body = {
            "bookingType": "event",
            "bookingId": pvr_id_complete[0],
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"],
            "subtitleLanguages": ["eng"]
        }
        sleep(5)
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 201
        transcode_id = response.json()['id']
        assert validate_json_draft4(get_schema_path("transcodebooking.json"),response.json())

    def test_transcode_booking_links_verification(self):
        # Verifying the ID present in different _links property
        global transcode_id
        response = call_ref_url("get", make_transcode_booking_listing_url())
        assert response.status_code == 200
        length = len(response.json()['content'])
        for i in range(length):
            if response.json()["content"][i]["id"] == pvr_id_complete[0]:
                assert urllib.quote_plus(pvr_id_complete[0]) in response.json()['content'][i]['transcodeBookings'][0]['_links']['parent']['href']
                transcode_id = response.json()["content"][i]["transcodeBookings"][0]["id"]

    def test_transcode_booking_language(self):
        # Verifying the language with which transcoding was performed
        language_set = "eng"
        response = call_ref_url("get", make_transcode_booking_listing_url())
        assert response.status_code == 200
        length = len(response.json()['content'])
        for i in range(length):
            if response.json()["content"][i]["id"] == pvr_id_complete[0]:
                assert language_set in response.json()['content'][i]['transcodeBookings'][0]['audioLanguages']

    def test_contentInstance_seasonTranscode_link(self):
        # Verifying seasonTranscodeBooking is not available for individual transcode booking in contentInstance response
        response = call_ref_url("get", get_contentInstance_resource_url(pvr_id_complete[0]))
        assert response.status_code == 200
        assert "seasonTranscodeBooking" not in response.json()["transcodeBookings"][0]["_links"]

    def test_listing_collapseTrue_nonseries(self):
        # Verifying transcodeBookings is not available for individual event when only 'transcodeSeasonBooking embed parameter is used.
        response = call_ref_url("get", make_planner_url() + "?collapse=true&embed=transcodeSeasonBooking")
        assert response.status_code == 200
        for i in response.json()["content"]:
            if i["id"] == pvr_id_complete[0]:
                assert "transcodeBookings" not in i

    def test_seasonTranscode_link_verification(self):
        # Verifying seasonTranscodeBooking is not available for individual transcode booking
        sleep(2)
        response = call_ref_url("get", make_planner_url() + "?collapse=true&embed=transcodeBooking,transcodeSeasonBooking")
        assert response.status_code == 200
        for i in response.json()["content"]:
            if i["id"] == pvr_id_complete[0]:
                assert "seasonTranscodeBooking" not in i["transcodeBookings"][0]["_links"]

    @pytest.mark.sanity
    def test_transcode_booking_deletion(self):
        # Verification of DELETE API and json response
        global transcode_id
        transcode_delete_url = make_transcode_booking_url() + "/" + urllib.quote_plus(transcode_id)
        response = call_ref_url("delete", transcode_delete_url)
        assert response.status_code == 200
        response = call_ref_url("get", make_transcode_booking_listing_url())
        assert transcode_id not in response.json()["content"]

    def test_transcode_booking_futureRecording(self):
        # Send a transcode booking request for a future booked event.
        i = 0
        while i <= len(pvr_id_future)-1:
            body = {
                "bookingType": "event",
                "bookingId": pvr_id_future[i],
                "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps"
            }
            response = call_ref_url("post", make_transcode_booking_url(), body)
            assert response.status_code == 201
            i += 1
        sleep(3)

    def test_trascode_queuePosition_modification(self):
        response = call_ref_url("get", make_transcode_booking_listing_url())
        assert response.status_code == 200
        for i in response.json()["content"]:
            assert isinstance(i['transcodeBookings'][0]['queuePosition'], int)

        #Retrieve the transcode id of the content in 4th position and move it to 1st position in the queue
        queueChange_transcodeId = response.json()['content'][3]['transcodeBookings'][0]['id']
        body = {
            "queuePosition": 1
        }
        response = call_ref_url("put", make_transcode_booking_url() + "/" + queueChange_transcodeId + "/queuePosition", body)
        assert response.status_code == 200
        response = call_ref_url("get", make_transcode_booking_listing_url())
        assert response.status_code == 200
        assert response.json()['content'][3]['transcodeBookings'][0]['queuePosition'] == 1

    def test_transcode_booking_partialRecording(self):
        # Send a transcode booking request for a partially recorded content
        body = {
            "bookingType": "event",
            "bookingId": pvr_id_partial,
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng", "swe", "fin"],
            "subtitleLanguages": ["swe"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 201

    def test_wrong_bookingType(self):
        # Send a transcode booking request for a completed recording
        body = {
            "bookingType": "vod",
            "bookingId": pvr_id_complete[0],
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"],
            "subtitleLanguages": ["fin"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 400
        #assert validate_json_draft4(get_schema_path("transcodebooking.json"), response.json())

    def test_transcode_booking_invalid_signature_no_body(self):
        # Validate invalid signature with no body error code
        response = call_ref_url("post", make_transcode_booking_url())
        assert response.status_code == 400

    def test_transcode_booking_invalid_signature(self):
        # Validate invalid signature error code
        transcode_booking_url = make_transcode_booking_url() + "ss"
        response = call_ref_url("post", transcode_booking_url)
        assert response.status_code == 404

    def test_transcode_listing_invalid_method(self):
        # Validate invalid method error code
        response = requests.put(make_transcode_booking_url())
        assert response.status_code == 405

    def test_deletion_of_deleted_content(self):
        # Validate error code for sending DELETE request for already deleted
        # transcode booking
        sleep(1)
        transcode_delete_url = make_transcode_booking_url() + "/" + \
            urllib.quote_plus(transcode_id)
        response = call_ref_url("delete", transcode_delete_url)
        assert response.status_code == 404
