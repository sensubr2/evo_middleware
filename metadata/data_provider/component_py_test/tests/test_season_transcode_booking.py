from time import sleep
from content_utils import get_schedule_from_cmdc_season, get_contentInstance_resource_url
from utils import *
from library_utils import *
from device_utils import get_STB_deviceId
from playback_utils import make_playout_url
from conftest import elk_endpoint, series_serviceId
import os

signup_id = []
transcode_id = []
contentInstance_id = []


def setup_module(module):
    # Book 2 future series for recording and retrieve its ID
    device_Id = get_STB_deviceId()
    body = {"id": series_serviceId}  # LCN = 200
    data = get_schedule_from_cmdc_season([series_serviceId], 2)
    i = 1
    while i < 3:
        contentInstanceId = data[data.keys()[0]][i]
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "season"
        }
        response = call_ref_url('post', make_booking_url(), body)
        assert response.status_code == 201
        signup_id.append(response.json()['id'])
        contentInstance_id.append(response.json()['contentInstanceId'])
        i += 1

    sleep(10)

    epstruct = {}
    epstruct['endpoint'] = 'agg_library_transcodebookings'
    epstruct['method'] = ['post']
    epstruct['queryParameters'] = ['bookingType', 'bookingId', 'transcodeProfileId']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

def teardown_module(module):
    # Delete the series booking
    for i in signup_id:
        response = call_ref_url('delete', make_delete_url(i) + "/season?deleteSeasonOption=season")
        assert response.status_code == 200

    sleep(2)

    # Delete booked future recording
    delete_ongoing_future_bookings()

    sleep(2)

    # Delete all transcode bookings
    delete_transcode_bookings()


class Test_Season_Transcode_Booking:

    def test_season_transcode_booking(self):
        for i in signup_id:
            body = {
                "bookingType": "season",
                "bookingId": i,
                "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
                "audioLanguages": ["eng"]
            }
            response = call_ref_url("post", make_transcode_booking_url(), body)
            assert response.status_code == 201
            assert validate_json_draft4(get_schema_path("transcodeseries.json"), response.json())
            assert response.json()['id'] is not None
            transcode_id.append(response.json()['id'])
            assert response.json()['transcodeProfile'] is not None
            assert response.json()['bookingType'] == "season"
            assert response.json()['_links']['parent']['href'] is not None
            assert response.json()['_links']['self']['href'] is not None
            assert response.json()['_links']['seasonTranscodeBooking']['href'] is not None

    def test_season_transcode_listing_collapseTrue(self):
        # Verifying transcodeBookings object for series event is same as transcodeSeries schema when collapse=True is used
        response = call_ref_url("get", make_planner_url() + "?collapse=true&embed=transcodeSeasonBooking")
        assert response.status_code == 200
        for i in response.json()["content"]:
            if i["id"] == signup_id[0]:
                assert validate_json_draft4(get_schema_path("transcodeseries.json"), i["transcodeBookings"][0])

    def test_season_transcode_listing_bookingType(self):
        # Verifying transcodeBookings object for series event is same as transcodeSeries schema when bookingType=season is used
        response = call_ref_url("get", make_planner_url() + "?bookingType=season&embed=transcodeSeasonBooking")
        assert response.status_code == 200
        for i in response.json()["content"]:
            if i["id"] == signup_id[0]:
                assert validate_json_draft4(get_schema_path("transcodeseries.json"), i["transcodeBookings"][0])

    def test_contentInstance_series_transcode_object(self):
        # Verifying seasonTranscodeBooking link exists for an episode event in contentInstance response
        global pvr_id
        response = call_ref_url("get", get_contentInstance_resource_url(contentInstance_id[0]))
        assert response.status_code == 200
        pvr_id = response.json()['booking']['id']
        response = call_ref_url("get", get_contentInstance_resource_url(pvr_id))
        assert response.status_code == 200
        assert response.json()['transcodeBookings'][0]['_links']['seasonTranscodeBooking']['href'] is not None

    def test_season_transcode_with_seasonIDfilter(self):
        # Verifying seasonTranscodeBooking link exists when seasonID is used in the filter query
        #using planner query to get season id
        response = call_ref_url("get", make_planner_url() + "?limit=255")
        assert response.status_code == 200
        for i in response.json()["content"]:
            if i["id"] == pvr_id:
                season_id = i["content"]["seasonId"]
        response = call_ref_url("get", make_planner_url() + "?embed=transcodeBooking,transcodeSeasonBooking&collapse=true&seasonId=" + str(season_id))
        assert response.status_code == 200
        assert response.json()["content"][0]['transcodeBookings'][0]['_links']['seasonTranscodeBooking']['href'] is not None

    def test_season_transcode_listing_collapseFalse(self):
        # Verifying seasonTranscodeBooking link exists for an episode event when collapse parameter is not given in query
        response = call_ref_url("get", make_planner_url() + "?embed=transcodeBooking,transcodeSeasonBooking")
        assert response.status_code == 200
        for i in response.json()["content"]:
            if i["id"] == pvr_id:
                assert i['transcodeBookings'][0]['_links']['seasonTranscodeBooking']['href'] is not None

    def test_season_transcode_listing_embedParameter_notSet(self):
        # Verifying transcodeSeasonBooking embed parameter is ignored when 'transcodeBooking' embed parameter is not given in query
        response = call_ref_url("get", make_planner_url() + "?embed=transcodeSeasonBooking")
        assert response.status_code == 200
        for i in response.json()["content"]:
            if i["id"] == pvr_id:
                assert "transcodeBookings" not in i

    def test_mandatory_request_parameters(self):
        # Booking Type is not sent in the body of the request
        body = {
            "bookingId": signup_id[0],
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 400
        assert response.json()['id'] == "BAD_REQUEST"
        assert response.json()['errors'] == ["The server is unable to process this request because a required parameter is either missing or malformed"]
        sleep(1)

        # Booking ID is not sent in the body of the request
        body = {
            "bookingType": "season",
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 400
        assert response.json()['id'] == "BAD_REQUEST"
        assert response.json()['errors'] == ["The server is unable to process this request because a required parameter is either missing or malformed"]
        sleep(1)

        # Transcode Profile is not sent in the body of the request
        body = {
            "bookingType": "season",
            "bookingId": signup_id[0],
            "audioLanguages": ["eng"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 400
        assert response.json()['id'] == "BAD_REQUEST"
        assert response.json()['errors'] == ["The server is unable to process this request because a required parameter is either missing or malformed"]

    def test_same_profile_transcode_booking(self):
        body = {
            "bookingType": "season",
            "bookingId": signup_id[0],
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 403
        assert response.json()['id'] == "FORBIDDEN_REASON_RESOURCE_ALREADY_EXIST"
        assert response.json()['errors'] == ["The event is already booked"]

    def test_wrong_bookingType(self):
        body = {
            "bookingType": "event",
            "bookingId": signup_id[0],
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"],
            "subtitleLanguages": ["eng"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 400

    def test_wrong_signup_id(self):
        body = {
            "bookingType": "season",
            "bookingId": "GCL:seriesid://453~signupid://66666~~",
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"],
            "subtitleLanguages": ["eng"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 404
        assert response.json()['id'] == "RESOURCE_NOT_FOUND"
        assert response.json()['errors'] == ["The server has not found anything matching the Request-URI"]

    def test_invlaid_profile_passed(self):
        body = {
            "bookingType": "season",
            "bookingId": signup_id[0],
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps" + "s",
            "audioLanguages": ["eng"],
            "subtitleLanguages": ["eng"]
        }
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 400

    def test_single_season_transcode_deletion(self):
        response = call_ref_url("get", make_transcode_booking_listing_url())
        assert response.status_code == 200
        deletion_id = response.json()['content'][1]['transcodeBookings'][0]['id']
        transcode_delete_url = make_transcode_booking_url() + "/" + urllib.quote_plus(deletion_id)
        response = call_ref_url("delete", transcode_delete_url)
        assert response.status_code == 200

    def test_season_transcode_deletion(self):
        for i in transcode_id:
            delete_url = make_transcode_booking_url() + "/" + i + "/season?deleteTranscodeSeasonOption=season"
            response = call_ref_url("delete", delete_url)
            assert response.status_code == 200
            response = call_ref_url("get", make_transcode_booking_listing_url())
            assert response.status_code == 200
            assert i not in response.json()

    def test_already_deleted_content(self):
        delete_url = make_transcode_booking_url() + "/" + transcode_id[0] + "/season?deleteTranscodeSeasonOption=season"
        response = call_ref_url("delete", delete_url)
        assert response.status_code == 404

    def test_wrong_method(self):
        delete_url = make_transcode_booking_url() + "/" + transcode_id[0] + "/season?deleteTranscodeSeasonOption=season"
        response = call_ref_url("put", delete_url)
        assert response.status_code == 405

    def test_wrong_signup_id(self):
        delete_url = make_transcode_booking_url() + "/GCL:seriesid://453~signupid://66666~~" + "/season?deleteTranscodeSeasonOption=season"
        response = call_ref_url("delete", delete_url)
        assert response.status_code == 404

    def test_invalid_signature(self):
        delete_url = make_transcode_booking_url() + transcode_id[0] + "/season?deleteTranscodeSeasonOption=seasons"
        response = call_ref_url("delete", delete_url)
        assert response.status_code == 404