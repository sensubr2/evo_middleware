from content_utils import get_schedule_from_cmdc
from utils import *
from library_utils import *
import urllib
from conftest import elk_endpoint
import os


def test_get_recordings_complete():
    """
        Get the recordings which are complete and not booked for transcoding
    """
    global pvr_id_complete
    pvr_id_complete = []
    record_complete_url = make_planner_url(
    ) + "?embed=transcodeBooking&recordingContentState=complete&limit=255"
    response = call_ref_url("get", record_complete_url)
    length = len(response.json()['content'])
    for i in range(length):
        if response.json()["content"][i]["channel"][
                "id"] == "dvb://ac.1.1" and "transcodeBookings" not in response.json()['content'][i]:
            pvr_id_complete.append(response.json()["content"][i]["id"])

    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = '/agg/library/transcodebookings'
    epstruct['method'] = ['post']
#     epstruct['queryParameters'] = ['reminderBooking',
#                            'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def test_bulk_transcode_bookings_complete():
    """
        Book the recordings for transcoding
    """
    for i in range(len(pvr_id_complete)):

        body = {
            "bookingType": "event",
            "bookingId": pvr_id_complete[i],
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"]}
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 201
        assert validate_json_draft4(
            get_schema_path("transcodebooking.json"),
            response.json())

        body = {
            "bookingType": "event",
            "bookingId": pvr_id_complete[i],
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps",
            "audioLanguages": ["eng"]}
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 201
        assert validate_json_draft4(
            get_schema_path("transcodebooking.json"),
            response.json())
        body = {
            "bookingType": "event",
            "bookingId": pvr_id_complete[i],
            "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_400x224_25FPS_16X9_1024Kbps",
            "audioLanguages": ["eng"]}
        response = call_ref_url("post", make_transcode_booking_url(), body)
        assert response.status_code == 201
        assert validate_json_draft4(
            get_schema_path("transcodebooking.json"),
            response.json())
