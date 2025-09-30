import json
from utils import *

"""
Contains utils for below features
1. devices
2. device id/id's
"""
global STB_INFO
STB_INFO = None

def make_devices_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/devices
    """
    return make_base_url() + str("/devices")

def get_configured_deviceInfo():
    """
    arguments:
    return:
    Description: Returns the STB device info based on box name specified in config.json
    """
    global STB_INFO
    if STB_INFO is None:
        print "new /devices request.\n"
        r = call_ref_url("get", make_devices_url())

        for obj in r.json()['devices']:
            if obj['settings']['displayName'] == \
                    config['stb']['box_name']:
                STB_INFO = obj
                break
            else:
                return r.json()['devices'][0]
    else:
        print "using cached device info.\n"

    if STB_INFO is None:
        raise RuntimeError("Could not get device information from the STB.")

    return STB_INFO


def make_devices_rcu_key_url(device_id):
    """
    argument: none
    return type: http://<stb_ip>:<port>/devices/<device_id>/key
    """
    return make_devices_url() + "/" + str(device_id) + "/key"

def ref_rcu_press_key(key):
    """
    Arguments: key
    return: status code of key press PUT request.
    """
    # key press
    payload_key_press = '''{
    "messagetype":4,
    "down-flag":1,
    "padding": "",
    "key":"''' + str(key) + '"}'
    base_url = make_devices_rcu_key_url(get_STB_deviceId())
    return requests.put(base_url, payload_key_press)


def ref_rcu_release_key(key):
    """
    Arguments: key
    return: status code of key release PUT request.
    """
    # key release
    payload_key_release = '''{
    "messagetype":4,
    "down-flag":0,
    "padding": "",
    "key":"''' + str(key) + '"}'
    base_url = make_devices_rcu_key_url(get_STB_deviceId())
    return requests.put(base_url, payload_key_release)

def get_STB_deviceId():
    """
    arguments:
    return:
    Description: Returns the STB device ID based on box name specified in config.json
    """
    #stbinfo = get_configured_deviceInfo()
    #return stbinfo['id']
    return get_configured_deviceInfo()['id']


def get_list_of_transcodeprofile_id():
    """
    Arguments: none
    return: list of service id and instance id (dictionary)
    Description:
    """
    resp = call_ref_url("get", make_devices_url())
    device_id_list = map(lambda x: x['id'], resp.json()[
                         'devices'][0]['transcodeProfiles'])
    return device_id_list

def goto_fullscreen():
    """
    arguments:
    return:
    Description: Go to Standby in and out to switch to full screen
    """
    #Put STB to STBY
    print "-------Going to standby------"
    response = ref_rcu_press_key("E000")
    assert response.status_code == 200
    time.sleep(0.5)
    response = ref_rcu_release_key("E000")
    assert response.status_code == 200
    time.sleep(1)

    #Wake up STB
    print "-------coming out of standby------"
    response = ref_rcu_press_key("E000")
    assert response.status_code == 200
    time.sleep(0.5)
    response = ref_rcu_release_key("E000")
    assert response.status_code == 200
    time.sleep(1)

def get_STB_userProfileId():
    """
    arguments:
    return:
    Description: Returns the STB device ID based on box name specified in config.json
    """
    #stbinfo = get_configured_deviceInfo()
    #return stbinfo['userProfileId']
    return get_configured_deviceInfo()['userProfileId']

def make_devices_peripherals_url(device_id):
    """
    argument: none
    return type: http://<stb_ip>:<port>/devices/<device_id>/peripherals
    """
    return make_devices_url() + "/" + str(device_id) + "/peripherals"

def make_smartcard_url(device_id, peripherals_id):
    """
    return type: http://<stb_ip>:<port>/devices/<device_id>/peripherals/<periferalsId>/SmartCard/<SmartCardId>
    """
    return make_devices_url() + "/" + str(device_id) + "/peripherals/" +str(peripherals_id) + "/smartCard"
