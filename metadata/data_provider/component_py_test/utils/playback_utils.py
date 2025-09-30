import json
from utils import *
from device_utils import get_STB_deviceId, make_devices_url

"""
Contains utils for below features
1. planner
2. planner filters
3. booking
"""
device_id = get_STB_deviceId()

def make_playerposition_url(device_Id):
    """
    argument: device_Id
    return: http://<stb_ip>:<port>/devices/<device_Id>/playout/main/position
    """
    return make_devices_url() + "/" + str(device_Id) + \
        "/playout/main/position"
        
def make_playerspeed_url(device_Id):
    """
    argument: device_Id
    return: http://<stb_ip>:<port>/devices/<device_Id>/playout/main/speed
    """
    return make_devices_url() + "/" + str(device_Id) + \
        "/playout/main/speed"

def make_playout_url(device_Id):
    """
    argument: device_Id
    return: http://<stb_ip>:<port>/devices/<device_Id>/playout/main
    """
    return make_devices_url() + "/" + str(device_Id) + \
        "/playout/main"
        
def get_play_session_url(device_id):
    """
    argument: contentInstanceId
    return: http://<stb_ip>:<port>/devices/<device_Id>/playsessions
    """
    return make_devices_url() + "/" + str(device_id) + "/playsessions"

def make_device_settings_url(device_Id):
    """
    argument: device_Id
    return: http://<stb_ip>:<port>/devices/<device_Id>/playout/main
    """
    return make_devices_url() + "/" + str(device_Id) + \
        "/settings"

def set_get_speed(speed):
    """
    Set & get spped using playout/main/speed url
    """
    playerspeed_url = make_playerspeed_url(device_id)
    body = {"playbackSpeed": speed}
    response = call_ref_url('put', playerspeed_url, body)
    assert response.status_code == 200
    time.sleep(2)
    response = requests.get(playerspeed_url)
    assert response.status_code == 200
    assert response.json()['playbackSpeed'] == speed

def make_playerVolume_url(device_Id):
    """
    argument: device_Id
    return: http://<stb_ip>:<port>/devices/<device_Id>/playout/main/volume
    """
    return make_devices_url() + "/" + str(device_Id) + \
        "/playout/main/volume"
