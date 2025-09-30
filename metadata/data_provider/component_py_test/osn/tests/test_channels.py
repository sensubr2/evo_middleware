from utils import *
from channel_utils import *
from conftest import elk_endpoint
import os

"""
	Test scenarios
	1.Test to validate channel list schema
	2.Test to validate JSON response format
	3.Test to validate required parameters
	4.Test to validate return code 400
	5.Test to validate return code 400 
	6.Test to validate return code 400
	7.Test to validate return code 404
	8.Test to validate channel type is not null
	9.Test to validate video format is not null
	10.Test to service genre is not null
	11.Test to validate if service is locked
	12.Test to validate if service is not locked
	13. Tests to validate channelID implementation
"""


def setup_module(module):
    global base_url, channels_url, channel_schema_url, service_id, service_id_locked, lock_url,\
        fav_url, base_url_fav, payload, service_id_favorite
    base_url = make_base_url()
    channels_url = make_get_services_url()
    channel_schema_url = get_schema_path("channels.json")
    service_id = "dvb://2c.17.35"
    service_id_locked = "dvb://2c.c.66"
    service_id_favorite = "dvb://2c.c.65"
    lock_url = make_lockedchannel_url("123")
    response = call_ref_url_without_json_dump("put", lock_url, "[ ]")
    base_url_fav = make_favorite_channels_url("0")
    fav_url = base_url_fav.strip() + "favoriteChannels"
    payload = json.dumps([])
    response = call_ref_url_without_json_dump("put", fav_url, payload)

    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'channels'
    epstruct['method'] = ['get']
#	 epstruct['queryParameters'] = ['reminderBooking',
#							'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


# Teardown function module level
def teardown_module(module):
    print "\n< Channels Schema > module level TEARDOWN ..."
    # Deleting the blocked services
    response = call_ref_url_without_json_dump("put", lock_url, "[ ]")
    # Deleting the favorite services
    response = call_ref_url_without_json_dump("put", fav_url, payload)


def no_test_channels_validate_schema():
    """
    Test to validate get response of channel list with schema.
    """
    response = call_ref_url("get", channels_url)
    assert response.status_code == 200
    json_data = response.json()
    assert validate_json_draft4(channel_schema_url, json_data)


def no_test_get_channels_response_in_json_format():
    """
    Test to get the channels from given url.
    """
    response = call_ref_url("get", channels_url)
    assert response.status_code == 200


@pytest.mark.sanity
def no_test_get_channels_parameter_validation():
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
        assert obj['isPlayable'] == False
        assert obj['isLocked'] is not None
        assert obj["_links"]["self"]["href"] == "/channels/" + \
            urllib.quote_plus(obj['id'])
        assert obj["_links"]["self"]["templated"] is not None
        assert obj["_links"]["self"]["method"] is not None
        assert obj['isLocked'] == False
        assert obj['isFavorite'] == False

    assert response.json()["_links"]["self"]["href"] == "/channels"
    assert response.json()["_links"]["self"]["templated"] == False
    assert response.json()["_links"]["self"]["method"] == "GET"
    assert response.json()["total"] is not None


def no_test_get_channels_invalid_request():
    """
    Test to validate the response rtCode 404
    """
    invalid_url = base_url + "/CHANNELS"
    response = call_ref_url("get", invalid_url)
    assert response.status_code == 404


def no_test_get_channels_request_wrong_path():
    """
    Test to validate the response rtCode 404
    """
    invalid_url = base_url + "/channelss/"
    response = call_ref_url("get", invalid_url)
    assert response.status_code == 404


def no_test_get_channels_request_missing_param():
    """
    Test to validate the response rtCode 404
    """
    missing_param_url = base_url + "?count="
    response = call_ref_url("get", missing_param_url)
    assert response.status_code == 404


def no_test_get_channels_request_internal_error():
    """
    Test to validate the response rtcode 405
    """
    response = call_ref_url("put", base_url)
    assert response.status_code == 403


def no_test_channel_type_not_null():
    """
    Test to validate channel type is not null
    """
    # assert channelType property of service_id (dvb://ac.1.1) in the channel
    # list response
    print service_id
    channel_info = get_channel_info(service_id)
    print "[AniB]:"
    print channel_info
    assert channel_info['channelType'] is not None


def no_test_video_format_not_null():
    """
    Test to validate video format is not null
    """
    # assert  videoFormat property of  service_id (dvb://ac.1.1) in the
    # channel list response
    channel_info = get_channel_info(service_id)
    assert channel_info['videoFormat'] is not None


def notest_service_is_locked():
    """
    Test to validate if service is locked
    """
    response = call_ref_url_without_json_dump(
        "put", lock_url, make_lockedchannel_payload(service_id_locked))

    # assert isLocked property of service_id_locked (dvb://ac.1.3) which is
    # locked in the channel list response
    channel_info = get_channel_info(service_id_locked)
    assert channel_info['isLocked'] == True


def no_test_service_is_not_locked():
    """
    Test to validate if service is not locked
    """
    # assert isLocked property of service_id_favorite  which is not locked in
    # the channel list response
    channel_info = get_channel_info(service_id_favorite)
    assert channel_info['isLocked'] == False


def no_test_service_is_favorite():
    """
    Test to validate if service is locked
    """
    channel_info = get_channel_info(service_id_favorite)
    response = call_ref_url('post', make_favorite_add_url(channel_info))

    # assert isLocked property of service_id_locked (dvb://ac.2.4) which is
    # set as favorite in the channel list response
    channel_info = get_channel_info(service_id_favorite)
    assert channel_info['isFavorite'] == True
    assert channel_info['_links']['favorites_remove']['method'] == 'DELETE'


def no_test_service_is_not_favorite():
    """
    Test to validate if service is locked
    """
    # assert isLocked property of service_id_locked (dvb://ac.1.3) which is
    # not favorite in the channel list response
    channel_info = get_channel_info(service_id_locked)
    assert channel_info['isFavorite'] == False
    assert channel_info['_links']['favorites_add']['method'] == 'POST'

# not working
def no_test_service_favorite_and_locked():
    """
    Test to validate favourite and locked properties 
    """
    # Adding service_id as favorite and locked
    channel_info = get_channel_info(service_id)
    assert channel_info['isFavorite'] == False
    assert channel_info['isLocked'] == False

    response = call_ref_url_without_json_dump(
        "put", lock_url, make_lockedchannel_payload(service_id))
    assert response.status_code == 200

    response = call_ref_url('post', make_favorite_add_url(channel_info))
    assert response.status_code == 200

    # Validating if service_id set as favorite and locked
    channel_info = get_channel_info(service_id)
    assert channel_info['isFavorite'] == True
    assert channel_info['isLocked'] == True

    # Removing service_id from favorite and locked list
    response = call_ref_url('delete', make_favorite_remove_url(channel_info))
    assert response.status_code == 200

    response = call_ref_url_without_json_dump("put", lock_url, "[ ]")
    assert response.status_code == 200

    # Validating if service_id is as not set as favorite and locked
    channel_info = get_channel_info(service_id)
    assert channel_info['isFavorite'] == False
    assert channel_info['isLocked'] == False

def no_test_channelID_validate_schema():
	# Validating channelID schema. For service MOV1, when channel ID is given
	channelID_schema_url = get_schema_path('channel.json')
	channelID_url = make_channel_id_url(service_id)
	response = call_ref_url("get", channelID_url)
	assert response.status_code == 200
	json_data = response.json()
	assert validate_json_draft4(channelID_schema_url, json_data)

def no_test_channelID_validate_selflink():
	#Validating channelID response when self link is given in the query
	response_channels = call_ref_url("get", channels_url)
	assert response_channels.status_code == 200
	length = len(response_channels.json()['channels'])
	for i in range(length):
		if response_channels.json()["channels"][i]["id"] == service_id:
			selflink = response_channels.json()['channels'][i]['_links']['self']['href']
			break
	selflink_url= make_base_url() + selflink
	response = call_ref_url("get", selflink_url)
	assert response.status_code == 200


def no_test_channelID_locked():
	#Validates isLocked parameter in channel ID response
	#for blocked service
    response = call_ref_url_without_json_dump("put", lock_url, make_lockedchannel_payload(service_id_locked))
    channelID_url = make_channel_id_url(service_id_locked)
    response = call_ref_url("get", channelID_url)
    assert response.status_code == 200
    assert response.json()['isLocked']== True
    #for non-blocked service
    channelID_url = make_channel_id_url(service_id)
    response = call_ref_url("get", channelID_url)
    assert response.status_code == 200
    assert response.json()['isLocked'] == False

def no_test_channelID_favourite():
	#Adding and removing same service as favourite. Service 102
    service_id_fav = "dvb://2c.c.65"
    #when service is not set as favourite
    channelID_url = make_channel_id_url(service_id_fav)
    response = call_ref_url("get", channelID_url)
    assert response.status_code == 200
    assert response.json()['isFavorite'] == False
    assert response.json()['_links']['favorites_add']['method'] == 'POST'
    #Set the service as favourite
    channel_info = get_channel_info(service_id_fav)
    response_fav = call_ref_url('post', make_favorite_add_url(channel_info))
    #Validating response when service is set as favourite
    channelID_url = make_channel_id_url(service_id_fav)
    response = call_ref_url("get", channelID_url)
    assert response.status_code == 200
    assert response.json()['isFavorite'] == True
    assert response.json()['_links']['favorites_remove']['method'] == 'DELETE'
    #clean up: deleting the favourite service which was set
    response_fav = call_ref_url('delete', make_favorite_add_url(channel_info))

def no_test_channelID_invalid_request():
    #Passing invalid parameter in query
    invalid_id = "dvb://ac."
    invalid_url = make_channel_id_url(invalid_id)
    response = call_ref_url("get", invalid_url)
    assert response.status_code == 404
