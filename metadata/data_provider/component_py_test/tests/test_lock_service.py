from utils import *
from channel_utils import *
import urllib

from conftest import elk_endpoint
import os


"""
	Test scenarios
	Test to add a single channel to lock.
	Test to validate get fav channel schema.
	Test to add empty channel list.
	Test to add 10 channels to lock list including the existing one.
	Test to validate the parameter of json output.
	Test to validate the success return code 200.
	Test to validate invalid method.
	Test to validate missing param in url(Both get and put).
	Test to validate wrong url with extra characters(Both get and put).
	Test to validate wring url with case sensitive characters(Both get and put).
	Test to add a invalid channel to lock list.
	Test to add a list of valid and invalid channel to list.
	Test to add wrong dvb triplet to the list.
    Test to validate locking channels with invalid isTimeLocked payload value.
"""


def setup_module(module):
    global chan_ids, base_url, error_schema_url
    global lock_url
    user_profileid = "0"
    base_url = make_favorite_channels_url(user_profileid)
    chan_ids = ref_get_channels_lcn()
    lock_url = base_url.strip() + "lockedChannels"
    error_schema_url = get_schema_path("error.json")
    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'userProfiles_userProfileId_settings_lockedChannels'
    epstruct['method'] = ['put', 'get', 'post', 'delete']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    """
    Test to perform cleanup by adding empty list.
    """
    payload = {'count': 0, 'lockedChannels': []}
    response = call_ref_url("put", lock_url, payload)
    assert response.status_code == 200
    response = call_ref_url("get", lock_url)
    assert response.status_code == 204


class TestChannelLock:

    @pytest.mark.sanity
    def test_lock_with_post(self):
        """
        Test to add lock to a channel through post
        """
        payload = {"channelId": chan_ids[3][
            'id'], "isTimeLocked": False, "logicalChannelNumber": chan_ids[3]['lcn']}
        lock_post_url = str(lock_url) + '/' + \
            urllib.quote_plus(str(chan_ids[3]['id']))
        response = call_ref_url("post", lock_post_url, payload)
        assert response.status_code == 200
        response = call_ref_url("get", lock_url)
        for obj in response.json():
            assert obj['channelId'] == chan_ids[3]['id']

    def test_delete_locked_channel(self):
        """
        Test to remove lock from channel with "delete"
        """
        lock_post_url = str(lock_url) + '/' + \
            urllib.quote_plus(str(chan_ids[3]['id']))
        response = call_ref_url("delete", lock_post_url)
        assert response.status_code == 200
        response = call_ref_url("get", lock_url)

        if response is not None:
            tmp_chan_list = []
            for obj in response:
                # == chan_ids[3]['id']
                tmp_chan_list.append(str(obj['channelId']))

            assert chan_ids[3]['id'] not in tmp_chan_list

    def test_redelete_locked_channel_404(self):
        """
        Test to remove lock from already unlocked channel with "delete"
        """
        lock_post_url = str(lock_url) + '/' + \
            urllib.quote_plus(str(chan_ids[3]['id']))
        response = call_ref_url("delete", lock_post_url)
        assert response.status_code == 404

        json_data = response.json()

        assert validate_json_draft4(error_schema_url, json_data)
        assert json_data['id'] == "RESOURCE_NOT_FOUND"
        assert "The server has not found anything matching the Request-URI" in json_data[
            'errors']

#     @pytest.mark.sanity
#     def test_lock_with_mandatory_prameter_post_body(self):
#         """
#         Test to add lock to a channel through post using only mandatory parameter.
#         """
#         payload = {"isTimeLocked": False}
#         lock_post_url = str(lock_url) + '/' + \
#             urllib.quote_plus(str(chan_ids[3]['id']))
#         response = call_ref_url("post", lock_post_url, payload)
#         assert response.status_code == 200
#         response = call_ref_url("get", lock_url)
#         for obj in response.json():
#             assert obj['channelId'] == chan_ids[3]['id']

    def test_lock_with_post_bad_request_empty_channelid_inurl_404(self):
        """
        Test to post method with empty channel id in url
        """
        payload = {"channelId": str(chan_ids[4][
                                    'id']), "isTimeLocked": 'false', "logicalChannelNumber": str(chan_ids[4]['lcn'])}
        lock_post_url = str(lock_url) + '/' + ''
        response = call_ref_url("post", lock_post_url, payload)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        assert json_data['id'] == "RESOURCE_NOT_FOUND"
        assert "The server has not found anything matching the Request-URI" in json_data[
            'errors']

    def test_lock_with_post_bad_request_empty_channelid_inbody_400(self):
        """
        Test to post method with empty channel id in post body
        """
        payload = {"channelId": '', "isTimeLocked": 'false'}
        lock_post_url = str(lock_url) + '/' + \
            urllib.quote_plus(str(chan_ids[4]['id']))
        response = call_ref_url("post", lock_post_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        assert json_data['id'] == "BAD_REQUEST"
        assert "The server is unable to process this request because a required parameter is either missing or malformed" in json_data[
            'errors']

    def test_lock_with_post_different_serviceid_url_and_body_500(self):
        """
        Test to post method with different channel id in url and body
        """
        payload = {"channelId": chan_ids[3][
            'id'], "isTimeLocked": False, "logicalChannelNumber": str(chan_ids[3]['lcn'])}
        lock_post_url = str(lock_url) + '/' + \
            urllib.quote_plus(str(chan_ids[4]['id']))
        response = call_ref_url("post", lock_post_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        assert json_data['id'] == "BAD_REQUEST"
        assert "The server is unable to process this request because a required parameter is either missing or malformed" in json_data[
            'errors']

    def test_lock_with_post_bad_request_missing_parameter_400(self):
        """
        Test to post method with missing mandatory parameter.
        """
        payload = {"channelId": chan_ids[4]['id']}
        lock_post_url = str(lock_url) + '/' + \
            urllib.quote_plus(str(chan_ids[4]['id']))
        response = call_ref_url("post", lock_post_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        assert json_data['id'] == "BAD_REQUEST"
        assert "The server is unable to process this request because a required parameter is either missing or malformed" in json_data[
            'errors']

    def test_lock_with_post_invalid_channel_404(self):
        """
        Test to post method with invalid triplet
        """
        payload = {"channelId": 'pqr://abc.zyx.123'}
        lock_post_url = str(lock_url) + '/' + \
            urllib.quote_plus(str('pqr://abc.zyx.123'))
        response = call_ref_url("post", lock_post_url, payload)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        assert json_data['id'] == "RESOURCE_NOT_FOUND"
        assert "The server has not found anything matching the Request-URI" in json_data[
            'errors']

    @pytest.mark.sanity
    def test_lock_add_empty_channel_list(self):
        """
        Test to perform cleanup by adding empty list.
        """
        payload = {'count': 0, 'lockedChannels': []}
        response = call_ref_url("put", lock_url, payload)
        assert response.status_code == 200
        response = call_ref_url("get", lock_url)
        assert response.status_code == 204

    @pytest.mark.sanity
    def test_lock_single_channel(self):
        """
        Test to add  single channel to favorites channel list.
        """
        payload = {'count': 1, 'lockedChannels': [
            {'channelId': str(chan_ids[1]['id']), 'isTimeLocked': False}]}
        response = call_ref_url("put", lock_url, payload)
        assert response.status_code == 200
        response = call_ref_url("get", lock_url)
        assert response.status_code == 200
        for obj in response.json():
            assert obj['channelId'] == chan_ids[1]['id']

    @pytest.mark.sanity
    def test_lock_channel_get_schema_validation(self):
        """
        Test to validate get response of favorites with schema.
        """
        get_schema_url = get_schema_path("lockedChannels.json")
        response = call_ref_url("get", lock_url)
        assert response.status_code == 200
        json_data = response.json()
        assert validate_json_draft4(get_schema_url, json_data)

    @pytest.mark.sanity
    def test_lock_to_multiple_channel_list(self):
        """
        Test to lock 10 channels  list.
        """
        chanidsstruct = []
        counter = 0
        for ids in chan_ids[0:10]:
            chanidsstruct.append({
                'channelId': str(ids['id']),
                'isTimeLocked': False
            })
            counter += 1
        payload = {'count': counter, 'lockedChannels': chanidsstruct}
        response = call_ref_url("put", lock_url, payload)
        assert response.status_code == 200
        response = call_ref_url("get", lock_url)
        assert response.status_code == 200
        tmp_list = []
        for channo in chan_ids[0:10]:
            tmp_list.append(channo['id'])

        for obj in response.json():
            assert obj['channelId'] in tmp_list

    def test_lock_channel_parameter_validation(self):
        """
        Test to validate the properties returned with proper info
        """
        response = call_ref_url("get", lock_url)
        assert response.status_code == 200
        for obj in response.json():
            assert obj['channelId'] is not None
            assert obj['isTimeLocked'] is not None

    def test_lock_channel_validate_invalid_method(self):
        """
        Test to validate for invalid method
        """
#         payload = {'count': 1, 'lockedChannels': [
#             {'channelId': str(chan_ids[1]), 'isTimeLocked': False}]}
        response = call_ref_url("options", lock_url)
        assert response.status_code == 405
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        assert json_data['id'] == "METHOD_NOT_ALLOWED"
        assert "The request method is not supported" in json_data['errors']

    def test_lock_channel_with_invalid_userprofileId(self):
        """
        Test to check invalid user profileId
        """
        user_profileid = "defaultUserProfile"
        base_url = make_favorite_channels_url(user_profileid)
        invalid_lock_url = base_url.strip() + "lockedChannels"
        payload = {'count': 1, 'lockedChannels': [
            {'channelId': str(chan_ids[2]['id']), 'isTimeLocked': False}]}
        response = call_ref_url("get", invalid_lock_url)
        assert response.status_code == 404
        response = call_ref_url(
            "put", invalid_lock_url, payload)
        assert response.status_code == 404

    def test_lock_channel_wrong_url_extra_character(self):
        """
        Test to validate rtcode 404
        """
        invalid_lock_url = base_url.strip() + "lockedChannels123"
        payload = {'count': 1, 'lockedChannels': [
            {'channelId': str(chan_ids[2]['id']), 'isTimeLocked': False}]}
        # Validation of error code put method
        response = call_ref_url(
            "put", invalid_lock_url, payload)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        # Validation of error code get method
        response = call_ref_url("get", invalid_lock_url)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)

    def test_lock_channel_wrong_url_casesensitive(self):
        """
        Test to validate rtcode 404
        """
        invalid_lock_url = base_url.strip() + "LOCKCHANNELS"
        payload = {'count': 1, 'lockedChannels': [
            {'channelId': str(chan_ids[2]['id']), 'isTimeLocked': False}]}
        # Validation of error code put method
        response = call_ref_url(
            "put", invalid_lock_url, payload)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        # Validation of error code get method
        response = call_ref_url("get", invalid_lock_url)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)

    def test_lock_add_invalid_channel(self):
        """
        Test to add lock to an invalid channel .
        """
        lock_chan_before = []
        lock_chan_after = []
        response = call_ref_url("get", lock_url)
        assert response.status_code == 200
        lock_chan_before = response.json()
        payload = {'count': 1, 'lockedChannels': [
            {'channelId': 'invalid_channel', 'isTimeLocked': False}]}
        response = call_ref_url("put", lock_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        response = call_ref_url("get", lock_url)
        assert response.status_code == 200
        lock_chan_after = response.json()
        assert lock_chan_before == lock_chan_after

    def test_lock_valid_and_invalid_channel(self):
        """
        Test to check for valid and invalid channel list
        """
        lock_chan_before = []
        lock_chan_after = []
        response = call_ref_url("get", lock_url)
        assert response.status_code == 200
        lock_chan_before = response.json()
        payload = {'count': 3,
                   'lockedChannels': [
                       {
                           'channelId': str(chan_ids[1]['id']),
                           'isTimeLocked': False
                       },
                       {
                           'channelId': str(chan_ids[2]['id']),
                           'isTimeLocked': False
                       },
                       {
                           'channelId': str('invalid_channel'),
                           'isTimeLocked': False
                       }
                   ]
                   }
        response = call_ref_url("put", lock_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
        response = call_ref_url("get", lock_url)
        assert response.status_code == 200
        lock_chan_after = response.json()
        assert lock_chan_before == lock_chan_after

    def test_lock_invalid_dvb_url(self):
        """
        Test to check for invalid dvb triplate.
        """
        payload = {'count': 1, 'lockedChannels': [
            {'channelId': 'dvb://ac.67c.22', 'isTimeLocked': False}]}

        response = call_ref_url("put", lock_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)

    def test_lock_invalid_counter(self):
        """
        Test to check for invalid dvb triplate.
        """
        payload = {'count': 1,
                   'lockedChannels': [
                       {
                           'channelId': str(chan_ids[1]['id']),
                           'isTimeLocked': False
                       },
                       {
                           'channelId': str(chan_ids[2]['id']),
                           'isTimeLocked': False
                       },
                       {
                           'channelId': str(chan_ids[3]['id']),
                           'isTimeLocked': False
                       }
                   ]
                   }

        response = call_ref_url("put", lock_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)

    def test_lock_invalid_isTimeLocked(self):
        """
        Test to lock invalid isTimeLocked (True) .
        """
        payload = {'count': 3,
                   'lockedChannels': [
                       {
                           'channelId': str(chan_ids[1]['id']),
                           'isTimeLocked': False
                       },
                       {
                           'channelId': str(chan_ids[2]['id']),
                           'isTimeLocked': True
                       },
                       {
                           'channelId': str(chan_ids[3]['id']),
                           'isTimeLocked': False
                       }
                   ]
                   }

        response = call_ref_url("put", lock_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)

    def test_lock_with_empty_payload(self):
        """
        Test to lock with empty payload
        """
        payload = {}

        response = call_ref_url("put", lock_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(error_schema_url, json_data)
