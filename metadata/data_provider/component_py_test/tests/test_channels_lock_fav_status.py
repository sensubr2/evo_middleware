from utils import *
from channel_utils import *
from content_utils import get_contentInstance_resource_url, get_schedule_from_cmdc
from conftest import elk_endpoint
from device_utils import get_STB_deviceId
from playback_utils import make_playout_url
from library_utils import make_booking_url, get_contentObject_from_planner_list, make_delete_url, ref_planner_total_count, get_recordings_with_texttrack
import os

"""
	Test scenarios
	1.Test to validate channel list schema
	2.Test to validate required parameters
	4.Test to validate invalid request and return code 404
	5.Test to validate wrong request path and return code 404
	6.Test to validate missing parameter and return code 404
	7.Test to validate return code 404
"""


def setup_module(module):
    global lock_url, channels_url, channels_arr, fav_url, base_url, playout_url, grid_url, contentInstanceId, contentInstanceId_1, booked_ids, recording_with_texttrack
    print "\nGet channels module level setup"
    booked_ids = []
    #channels_arr = []
    channels_arr = ref_get_channels()
    channels_url = make_get_services_url()
    user_profileid = "0"
    url = make_favorite_channels_url(user_profileid)
    lock_url = url.strip() + "lockedChannels"
    fav_url = url.strip() + "favoriteChannels"

    base_url = make_base_url()
    grid_url = make_base_url() + '/agg/grid'

    device_Id = get_STB_deviceId()
    playout_url = make_playout_url(device_Id)
    
    data = get_schedule_from_cmdc([channels_arr[0]], 1)
    
    contentInstanceId = data[data.keys()[0]][3]
    contentInstanceId_1 = data[data.keys()[0]][4]
    
    recording_with_texttrack = get_recordings_with_texttrack("0:5:0", "dvb://ac.1.1")
    
    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'channels'
    epstruct['method'] = ['get']
#	 epstruct['queryParameters'] = ['reminderBooking',
#							'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    print "\n< Channels Schema > module level TEARDOWN ..."
    for i in booked_ids:
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)


class Test_get_channels:

    @pytest.mark.sanity
    def test_get_channels_response_schema(self):
        """
        Test to validate get response of channel list with schema.
        """
        response = call_ref_url("get", channels_url)
        assert response.status_code == 200
        json_data = response.json()
        assert validate_json_draft4(
    get_schema_path("channels.json"), json_data)

    @pytest.mark.sanity
    def test_get_channels_parameter_validation(self):
        """
        Test to validate the properties returned with proper info
        """
        response = call_ref_url("get", channels_url)
        assert response.status_code == 200
        assert response.json()["total"] is not None

        for obj in response.json()["channels"]:
            assert obj['logicalChannelNumber'] is not None
            assert obj['name'] is not None
            assert obj['id'] is not None
            assert obj["_links"]["self"]["href"] == "/channels/" + \
                urllib.quote_plus(obj['id'])
            assert obj["_links"]["self"]["templated"] is not None
            assert obj["_links"]["self"]["method"] is not None
            if "media" in obj:
            	media_len = len(obj["media"])
            	for i in range(media_len):
            		assert obj["media"][i]["mimeType"] is not None
                	assert obj["media"][i]["url"] is not None

        assert response.json()["_links"]["self"]["href"] == "/channels"
        assert response.json()["_links"]["self"]["templated"] == False
        assert response.json()["_links"]["self"]["method"] == "GET"
        assert response.json()["total"] is not None

    def test_get_channels_invalid_request(self):
        """
        Test to validate the response rtCode 404
        """
        invalid_url = base_url + "/CHANNELS"
        response = call_ref_url("get", invalid_url)
        assert response.status_code == 404

    def test_get_channels_request_wrong_path(self):
        """
        Test to validate the response rtCode 404
        """
        invalid_url = base_url + "/channelss/"
        response = call_ref_url("get", invalid_url)
        assert response.status_code == 404

    def test_get_channels_request_missing_param(self):
        """
        Test to validate the response rtCode 404
        """
        missing_param_url = base_url + "?count="
        response = call_ref_url("get", missing_param_url)
        assert response.status_code == 404

    def test_get_channels_request_invalid_method(self):
        """
        Test to validate the response rtcode 405
        """
        response = call_ref_url("put", channels_url)
        assert response.status_code == 405


class Test_lock_and_favorite_status_as_true:

	
	def setup_class(self):
		global planner_response, locked_record
		# Lock a channel
		payload = {'count': 1, 'lockedChannels': [
                  {'channelId': str(channels_arr[0]), 'isTimeLocked': False}]}
		response = call_ref_url("put", lock_url, payload)
		assert response.status_code == 200
		
		#Add a channel to favorite list
		payload = json.dumps([channels_arr[0]])
		response = call_ref_url_without_json_dump("put", fav_url, payload)
		assert response.status_code == 200
		
		#record an event
		body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
		response = call_ref_url('post', make_booking_url(), body)
		assert response.status_code == 201
		booked_ids.append(response.json()['id'])
		locked_record = response.json()['id']
 		
		planner_response = get_contentObject_from_planner_list(response.json()['id'], ref_planner_total_count()['item_list'])
         
	def test_channel_lock_in_playout_linear(self):
		# get playout response and check for locked status
		body = {"id": channels_arr[0]}
		response = call_ref_url("put", playout_url, body)
		assert response.status_code == 200
		time.sleep(2)
		
		playout_response = call_ref_url('get', playout_url)
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['isLocked'] == True
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['_links']['unlock'] is not None
		
	def test_channel_lock_in_playout_PEL(self):
		body = {"id": json.loads(recording_with_texttrack)["id"]}
		response = call_ref_url('put', playout_url, body)
		assert response.status_code == 200
		playout_response = call_ref_url('get', playout_url)
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['isLocked'] == True
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['_links']['unlock'] is not None
		
	def test_channel_lock_in_channels_info(self):
		channel_info = get_channel_info(channels_arr[0])
		assert channel_info['isLocked'] == True
		assert channel_info['_links']['unlock'] is not None
       
	def no_test_channel_lock_in_grid(self):
		# get grid response and check for locked status
		grid_response = call_ref_url('get', grid_url + "?limit=2")
		for obj in grid_response.json()['channels']:
			if obj['id'] == channels_arr[0]:
				assert obj['isLocked'] == True
				assert obj['_links']['unlock'] is not None
        		
	def test_channel_lock_in_contentInstance_linear(self):
		# get content instance response and check for locked status
		content_response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
		assert content_response.json()['channel']['isLocked'] == True
		assert content_response.json()['channel']['_links']['unlock'] is not None
        
	def test_channel_lock_in_PEL_contentInstance(self):
		# get content instance response and check for locked status
		content_response = call_ref_url(
            "get", get_contentInstance_resource_url(locked_record))
		assert content_response.json()['channel']['isLocked'] == True
		assert content_response.json()['channel']['_links']['unlock'] is not None
		
	def test_channel_lock_in_planner(self):
		#check for locked status
		assert planner_response['data']['channel']['isLocked'] == True
		assert planner_response['data']['channel']['_links']['unlock'] is not None
		
	def test_channel_is_fav_in_playout_linear(self):
		# get playout response and check for locked status
		body = {'id': channels_arr[0]}
		response = call_ref_url("put", playout_url, body)
		assert response.status_code == 200
		time.sleep(2)
		
		playout_response = call_ref_url('get', playout_url)
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['isFavorite'] == True
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['_links']['favorites_remove'] is not None
		
	def test_channel_is_fav_in_playout_PEL(self):
		body = {"id": json.loads(recording_with_texttrack)["id"]}
		response = call_ref_url('put', playout_url, body)
		assert response.status_code == 200
		
		playout_response = call_ref_url('get', playout_url)
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['isFavorite'] == True
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['_links']['favorites_remove'] is not None
	
	def test_channel_is_fav_in_channels_info(self):
		channel_info = get_channel_info(channels_arr[0])
		assert channel_info['isFavorite'] == True
		assert channel_info['_links']['favorites_remove'] is not None
		
	def no_test_channel_is_fav_in_grid(self):
		# get grid response and check for locked status
		grid_response = call_ref_url('get', grid_url + "?limit=2")
		for obj in grid_response.json()['channels']:
			if obj['id'] == channels_arr[0]:
				assert obj['isFavorite'] == True
				assert obj['_links']['favorites_remove'] is not None
		
	def test_channel_is_fav_in_contentInstance_linear(self):
		# get content instance response and check for locked status
		content_response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
		assert content_response.json()['channel']['isFavorite'] == True
		assert content_response.json()['channel']['_links']['favorites_remove'] is not None
	
	def test_channel_is_fav_in_PEL_contentInstance(self):
		# get content instance response and check for locked status
		content_response = call_ref_url(
            "get", get_contentInstance_resource_url(locked_record))
		assert content_response.json()['channel']['isFavorite'] == True
		assert content_response.json()['channel']['_links']['favorites_remove'] is not None
		
	def test_channel_is_fav_in_planner(self):
		#check for fav status
		assert planner_response['data']['channel']['isFavorite'] == True
		assert planner_response['data']['channel']['_links']['favorites_remove'] is not None
		
    
class Test_lock_and_favorite_status_as_false:
	
	def setup_class(self):
		global unlocked_record, planner_response
		#Remove fav channels
		payload = json.dumps([])
		response = call_ref_url_without_json_dump("put", fav_url, payload)
		assert response.status_code == 200
		
		#Unlock channel
		response = call_ref_url("get", lock_url)
		if response.status_code == 200:
			resp = call_ref_url("delete",lock_url + "/" + urllib.quote_plus(str(channels_arr[0])))
			assert resp.status_code == 200
			
		#record an event
		body = {
            "contentInstanceId": contentInstanceId_1,
            "bookingType": "event"}
		response = call_ref_url('post', make_booking_url(), body)
		assert response.status_code == 201
		booked_ids.append(response.json()['id'])
		unlocked_record = response.json()['id']
 		
		planner_response = get_contentObject_from_planner_list(response.json()['id'], ref_planner_total_count()['item_list'])
 	
	def test_channel_lock_in_playout_linear(self):
		# get playout response and check for locked status
		body = {'id': channels_arr[0]}
		response = call_ref_url("put", playout_url, body)
		assert response.status_code == 200
		time.sleep(2)
		
		playout_response = call_ref_url('get', playout_url)
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['isLocked'] == False
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['_links']['lock'] is not None
		
	def test_channel_lock_in_playout_PEL(self):
		body = {"id": json.loads(recording_with_texttrack)["id"]}
		response = call_ref_url('put', playout_url, body)
		assert response.status_code == 200
		
		playout_response = call_ref_url('get', playout_url)
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['isLocked'] == False
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['_links']['lock'] is not None
	
	def test_channel_lock_in_channels_info(self):
		channel_info = get_channel_info(channels_arr[0])
		assert channel_info['isLocked'] == False
		assert channel_info['_links']['lock'] is not None
       
	def no_test_channel_lock_in_grid(self):
		# get grid response and check for locked status
		grid_response = call_ref_url('get', grid_url + "?limit=2")
		for obj in grid_response.json()['channels']:
			if obj['id'] == channels_arr[0]:
				assert obj['isLocked'] == False
				assert obj['_links']['lock'] is not None
        		
	def test_channel_lock_in_contentInstance_linear(self):
		# get content instance response and check for locked status
		content_response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
		assert content_response.json()['channel']['isLocked'] == False
		assert content_response.json()['channel']['_links']['lock'] is not None
		
	def test_channel_lock_in_PEL_contentInstance(self):
		# get content instance response and check for locked status
		content_response = call_ref_url(
            "get", get_contentInstance_resource_url(unlocked_record))
		assert content_response.json()['channel']['isLocked'] == False
		assert content_response.json()['channel']['_links']['lock'] is not None
        
	def test_channel_lock_in_planner(self):
		#check for locked status
		assert planner_response['data']['channel']['isLocked'] == False
		assert planner_response['data']['channel']['_links']['lock'] is not None
		
	def test_channel_is_fav_in_playout_linear(self):
		# get playout response and check for locked status
		body = {'id': channels_arr[0]}
		response = call_ref_url("put", playout_url, body)
		assert response.status_code == 200
		time.sleep(2)
		
		playout_response = call_ref_url('get', playout_url)
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['isFavorite'] == False
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['_links']['favorites_add'] is not None
		
	def test_channel_is_fav_in_playout_PEL(self):
		body = {"id": json.loads(recording_with_texttrack)["id"]}
		response = call_ref_url('put', playout_url, body)
		assert response.status_code == 200
		playout_response = call_ref_url('get', playout_url)
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['isFavorite'] == False
		assert playout_response.json()['playoutInstance']['contentInstance']['channel']['_links']['favorites_add'] is not None
	
	def test_channel_is_fav_in_channels_info(self):
		channel_info = get_channel_info(channels_arr[0])
		assert channel_info['isFavorite'] == False
		assert channel_info['_links']['favorites_add'] is not None
		
	def no_test_channel_is_fav_in_grid(self):
		# get grid response and check for locked status
		grid_response = call_ref_url('get', grid_url + "?limit=2")
		for obj in grid_response.json()['channels']:
			if obj['id'] == channels_arr[0]:
				assert obj['isFavorite'] == False
				assert obj['_links']['favorites_add'] is not None
		
	def test_channel_is_fav_in_contentInstance_linear(self):
		# get content instance response and check for locked status
		content_response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
		assert content_response.json()['channel']['isFavorite'] == False
		assert content_response.json()['channel']['_links']['favorites_add'] is not None
		
	def test_channel_is_fav_in_PEL_contentInstance(self):
		content_response = call_ref_url(
            "get", get_contentInstance_resource_url(unlocked_record))
		assert content_response.json()['channel']['isFavorite'] == False
		assert content_response.json()['channel']['_links']['favorites_add'] is not None
		
	def test_channel_is_fav_in_planner(self):
		#check for fav status in planner
		assert planner_response['data']['channel']['isFavorite'] == False
		assert planner_response['data']['channel']['_links']['favorites_add'] is not None
		