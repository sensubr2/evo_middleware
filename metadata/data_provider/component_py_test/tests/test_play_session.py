from library_utils import *
from channel_utils import ref_get_channels
from utils import *
from playback_utils import get_play_session_url
from device_utils import get_STB_deviceId
import urllib
from conftest import elk_endpoint
import os

'''
    1. Service used in the script = dvb://ac.1.1
    2. This test requires 1 completely recorded events on service dvb://ac.1.1 to be already present in the STB

'''


pvr_id_complete = []
device_id = get_STB_deviceId()

def setup_module(module):
    # Get the ID and transcode profile of a recorded content
    global recorded_content_id
    recording_list = get_recordings_duration("0:2:0")
    recorded_content_id = recording_list[0]['id']

    # Get the ID and transcode profile of a linear service
    global channel_id
    channel_list = ref_get_channels()
    channel_id = channel_list[0]
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    delete_transcode_bookings()
    
    #Book a completely recorded content for transcoding
    record_complete_url = make_planner_url() + "?recordingContentState=complete"
    response = call_ref_url("get", record_complete_url)
    length = len(response.json()['content'])
    for i in range(length):
        if response.json()["content"][i]["channel"]["id"] == "dvb://ac.1.1":
            pvr_id_complete.append(response.json()["content"][i]["id"])
    global pvr_id, listing_response
    pvr_id = pvr_id_complete[0]
    body = {
        "bookingType": "event",
        "bookingId": pvr_id,
        "transcodeProfileId": "Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps",
        "audioLanguages": ["eng"]
    }
    sleep(5)
    print pvr_id
    turl = make_transcode_booking_url()
    response = call_ref_url("post", turl, body)
    assert response.status_code == 201
    listing_response = call_ref_url("get", make_transcode_booking_listing_url())
    assert listing_response.status_code == 200

    # Get the ID and transcode profile of the transcoded event
    global transcode_id, transcodeProfile, length
    length = len(listing_response.json()['content'])
    for i in range(length):
        if pvr_id in listing_response.json()['content'][i]['id']:
            transcode_id = listing_response.json()["content"][i]["transcodeBookings"][0]["id"]
            transcodeProfile = listing_response.json()["content"][i]["transcodeBookings"][0]["transcodeProfile"]
            break

    epstruct = {}
    epstruct['endpoint'] = 'devices_device_Id_playsessions'
    epstruct['method'] = ['post', 'get']
    epstruct['queryParameters'] = []
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

    
def teardown_module(module):
    # Delete the transcode booking made for verifying SyncandGo playsession
    for i in range(length):
        if "transcodeBookings" in listing_response.json()['content'][i]:
            transcode_id = listing_response.json()["content"][i]["transcodeBookings"][0]["id"]
            transcode_delete_url = make_transcode_booking_url() + "/" + urllib.quote_plus(transcode_id)
            response = call_ref_url("delete", transcode_delete_url)
            assert response.status_code == 200
            response = call_ref_url("get", make_transcode_booking_listing_url())
            assert transcode_id not in response.json()["content"]
        else:
            i += 1
@pytest.mark.mgw
class Test_play_session_uri_PVR:
    @pytest.mark.sanity
    def test_verify_playSession_schema(self):
        global pvr_playsession_uri , pvr_response, pvr_play_session_id
        pvr_playsession_uri = get_play_session_url(device_id) + "?instanceId=" + recorded_content_id + "&transcodeProfile=Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps"
        pvr_response = call_ref_url("post", pvr_playsession_uri)
        assert pvr_response.status_code == 201
        pvr_play_session_id = pvr_response.json()['id']
        assert validate_json_draft4(get_schema_path("playsession.json"), pvr_response.json())

    def test_verify_keepAlive_links(self):
        assert pvr_response.json()["keepAliveRate"] is not None
        assert validate_json_draft4(get_schema_path("link.json"), pvr_response.json()["_links"]["keepAlive"])
        assert pvr_response.json()["_links"]["keepAlive"]["method"] == "POST"

    def test_verify_keepAlive_response(self):
        keepAlive_url = get_play_session_url(device_id) + "/" + pvr_play_session_id + "/keepAlive"
        response = call_ref_url("post", keepAlive_url)
        assert response.status_code == 200

    def test_get_request_playsession_with_id(self):
        global play_url
        play_url = get_play_session_url(device_id) + "/" + pvr_play_session_id
        response = call_ref_url("get", play_url)
        assert response.status_code == 200
        assert validate_json_draft4(get_schema_path("playsession.json"), response.json())

    def test_delete_request_playsession_with_id(self):
        response = call_ref_url("delete", play_url)
        assert response.status_code == 200

    def test_verify_keepAlive_teardown(self):
        # Verify keep alive session is deleted
        keepAlive_url = get_play_session_url(device_id) + "/" + pvr_play_session_id + "/keepAlive"
        response = call_ref_url("post", keepAlive_url)
        assert response.status_code == 404

    def test_validate_deletion_playURL(self):
        # Sending get request again to validate the delete.
        response = call_ref_url("get", play_url)
        assert response.status_code == 404

    def test_bad_request(self):
        play_url = get_play_session_url(device_id)
        resp_without_query = call_ref_url("post", play_url)
        assert resp_without_query.status_code == 400
        resp_with_parameter_null = call_ref_url("post", play_url + "?instanceId=&transcodeProfile=")
        assert resp_with_parameter_null.status_code == 400

@pytest.mark.mgw
class Test_play_session_uri_Linear:
    @pytest.mark.sanity
    def test_varify_playSession_schema(self):
        global linear_playsession_uri, linear_response, linear_play_session_id
        linear_playsession_uri = get_play_session_url(device_id) + "?channelId=" + channel_id + "&transcodeProfile=Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps"
        print "\n******"
        print linear_playsession_uri
        print "******"
        linear_response = call_ref_url("post", linear_playsession_uri)
        assert linear_response.status_code == 201
        linear_play_session_id = linear_response.json()['id']
        assert validate_json_draft4(get_schema_path("playsession.json"), linear_response.json())

    def test_multiple_playsession_error(self):
        response = call_ref_url("post", linear_playsession_uri)
        response = call_ref_url("post", linear_playsession_uri)
        assert response.status_code == 500

    def test_verify_keepAlive_links(self):
        assert linear_response.json()["keepAliveRate"] is not None
        assert validate_json_draft4(get_schema_path("link.json"), linear_response.json()["_links"]["keepAlive"])
        assert linear_response.json()["_links"]["keepAlive"]["method"] == "POST"

    def test_verify_keepAlive_response(self):
        keepAlive_url = get_play_session_url(device_id) + "/" + linear_play_session_id + "/keepAlive"
        response = call_ref_url("post", keepAlive_url)
        assert response.status_code == 200

    def test_get_request_playsession_with_id(self):
        global play_url
        play_url = get_play_session_url(device_id) + "/" + linear_play_session_id
        response = call_ref_url("get", play_url)
        assert  response.status_code == 200
        assert validate_json_draft4(get_schema_path("playsession.json"), response.json())

    def test_delete_request_playsession_with_id(self):
        response = call_ref_url("delete", play_url)
        assert response.status_code == 200

    def test_verify_keepAlive_teardown(self):
        # Verify keep alive session is deleted
        keepAlive_del_url = play_url + "/keepAlive"
        response = call_ref_url("post", keepAlive_del_url)
        assert response.status_code == 404

    def test_request_without_query(self):
        play_url = get_play_session_url(device_id)
        response = call_ref_url("post", play_url)
        assert response.status_code == 400

    def test_request_with_null_parameter(self):
        response = call_ref_url("post", play_url + "?instanceId=&transcodeProfile=")
        assert response.status_code == 405

    def test_request_with_invalid_name(self):
        play_url = get_play_session_url(device_id).replace("playsession","playsessions")
        response = call_ref_url("post", play_url)
        assert response.status_code == 404

@pytest.mark.mgw
class Test_SyncnGo_Playsession:
    @pytest.mark.sanity
    def test_verify_SyncandGo_schema(self):
        global transcode_play_session_id, list_playsession_uri, response
        list_playsession_uri = get_play_session_url(device_id) + "?instanceId=" + str(transcode_id) + "&transcodeProfile=" + str(transcodeProfile)
        response = call_ref_url("post", list_playsession_uri)
        assert response.status_code == 201
        transcode_play_session_id = response.json()['id']
        assert validate_json_draft4(get_schema_path("playsession.json"), response.json())
        assert response.json()["keepAliveRate"] is not None
        assert validate_json_draft4(get_schema_path("link.json"), response.json()["_links"]["playUrl"])

    def test_SyncandGo_playsession_links_verification(self):
        assert transcodeProfile in response.json()["_links"]["playUrl"]["href"]
        assert transcode_play_session_id in response.json()["_links"]["playUrl"]["href"]

    def test_delete_request_playsession_with_id(self):
        play_url = get_play_session_url(device_id) + "/" + transcode_play_session_id
        response = call_ref_url("delete", play_url)
        assert response.status_code == 200

    def test_SyncandGo_playsession_invalid_method(self):
        response = call_ref_url("get", list_playsession_uri)
        assert response.status_code == 405

    def test_SyncandGo_playsession_invalid_signature(self):
        invalid_signature_url = list_playsession_uri + "&"
        response = call_ref_url("post", invalid_signature_url)
        assert response.status_code == 400
