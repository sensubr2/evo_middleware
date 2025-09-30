import requests
import json
import urllib
from utils import *

"""
Contains utils for below features
1. services
2. favorite
"""

def make_get_services_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/channels
    """
    return make_base_url() + str("/channels")

def make_channel_id_url(channel_id):
    """
    argument: 'id' of the channel
    return: http://<stb_ip>:<port>/channels/<id>
    """
    return make_get_services_url() + "/" + channel_id

def make_favorite_channels_url(user_profileid):
    """
    argument: user_profileid
    return: http://<stb_ip>:<port>/userProfiles/<user_profileid>/settings/
    """
    return make_base_url() + "/userProfiles/" + \
        str(user_profileid) + "/settings/"

def make_favorite_remove_url(channel_info):
    """
    argument: channel_info
    return: http://<stb_ip>:<port>/userProfiles/<user_profileid>/favoriteChannels/channel_id
    """
    return make_base_url() + channel_info['_links']['favorites_remove']['href']

def make_favorite_add_url(channel_info):
    """
    argument: channel_info
    return: http://<stb_ip>:<port>/userProfiles/<user_profileid>/favoriteChannels/channel_id
    """
    return make_base_url() + channel_info['_links']['favorites_add']['href']

def make_lockedchannel_url(household_Id):
    """
    argument: channel_info
    return: http://<stb_ip>:<port>/upm/households/<household_Id>/preferences/lockedChannels
    """
    return make_base_url() + str('/upm/households/')+household_Id+str('/preferences/lockedChannels')

def make_lockedchannel_payload(service_Id):
    """
    argument: channel_info
    return: [ {\"channelId\": "+"\""+<service_Id>+"\""+",\"timeLocked\": false}]
    """
    return "[ {\"channelId\": "+"\""+service_Id+"\""+",\"timeLocked\": false}]"

def ref_get_channels():
    """
    Function Name: ref_get_channels
    Arguments: None
    return: list of service id and instance id (dictionary)
    Description:
    """
    channels = []
    #base_url = make_base_url() + "/channels"
    try:
        response = call_ref_url(
            "get", make_get_services_url())
    except requests.exceptions.RequestException as e:
        print e
        sys.exit(1)
    for obj in response.json()["channels"]:
        channels.append(obj["id"])
    return channels

def ref_get_channels_lcn():
    """
    Function Name: ref_get_channels
    Arguments: None
    return: list of service id and instance id (dictionary)
    Description:
    """
    channels = []
    #base_url = make_base_url() + "/channels"
    try:
        response = call_ref_url(
            "get", make_get_services_url())
    except requests.exceptions.RequestException as e:
        print e
        sys.exit(1)
    for obj in response.json()["channels"]:
        chan_obj = {}
        chan_obj['id'] = obj['id']
        chan_obj['lcn'] = obj['logicalChannelNumber']
        channels.append(chan_obj)
    return channels

def get_channel_info(channel_id):
    """
    get channel object from service id
    """
    channel_list_resp = call_ref_url("get", make_base_url() + str("/channels?limit=255"))
    for obj in channel_list_resp.json()["channels"]:
        if channel_id == obj["id"]:
            channel = obj
            break
    return channel

def get_payload_channels(count, channels):
    """
    argument: count, channels
    return: payload (array)
    description: Get the payloads list for channels
    """
    payload = []
    data = []
    for i in range(count):
        # payload data
        data.append({'id': channels[i], 'playerstate':
                     {'position': 1}})
        # Encode the data to create a JSON payload
        payload.append(json.dumps(data[i]))
    return payload

def reset_favorite_list(profile_id):
    
    favoritelist = call_ref_url('get', make_userprofile_setting_url(profile_id) + \
                    str('/favoriteChannels'))
    if favoritelist.status_code == 200:
        for favs in favoritelist.json():
            call_ref_url('delete', make_userprofile_setting_url(profile_id) + \
                    str('/favoriteChannels') + str('/' + urllib.quote_plus(str(favs['id']))))
