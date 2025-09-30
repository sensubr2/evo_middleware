import pytest
import requests
import json
import time
from utils import *
from random import randrange


def get_XPUSH_duration(minimumDuration):
    XPUSH = []
    minDur_time = time.strptime(minimumDuration, "%H:%M:%S")
    minDur_in_secs = minDur_time.tm_hour * 60 * 60 + \
        minDur_time.tm_min * 60 + minDur_time.tm_sec
    try:
        r = requests.get(make_get_XPUSH_url())
    except requests.exceptions.RequestException as e:
        print e
        sys.exit(1)
    assert r.status_code == 200
    allXPUSH = r.json()
    count = len(allXPUSH["body"])
    for i in range(count):
        duration = time.strptime(allXPUSH["body"][i]["duration"], "%H:%M:%S")
        dur_in_sec = duration.tm_hour * 60 * 60 + \
            duration.tm_min * 60 + duration.tm_sec
        if dur_in_sec >= minDur_in_secs:
            XPUSH.append(allXPUSH["body"][i])
    return XPUSH


def get_payload_XPUSH_with_duration(minDuration):
    """
        Get the payloads list for recordings
    """
    payload = []
    data = []

    XPUSH = get_XPUSH_duration(minDuration)
    totalXPUSH = len(XPUSH)
    for i in range(totalXPUSH):

        duration = time.strptime(XPUSH[i]["duration"], "%H:%M:%S")
        dur_in_sec = duration.tm_hour * 60 * 60 + \
            duration.tm_min * 60 + duration.tm_sec
        data.append({'id': XPUSH[i]["uri"],
                     'playerstate': {'position': 1}, 'duration': dur_in_sec})

        payload.append(json.dumps(data[i]))
    return payload

recordings = get_recordings()
channels = get_channels()
url = make_tune_services_url()
XPUSH = get_XPUSH_duration("0:5:0")
payloads = get_payload_XPUSH_with_duration("0:5:0")

device_Id = get_STB_deviceId()
playerposition_url = make_playerposition_url(device_Id)
playerspeed_url = make_playerspeed_url(device_Id)
volume_url = url + "/" + "volume"

speeds_supported = [
    '0',
    '1/10',
    '1/4',
    '1/2',
    '4',
    '8',
    '16',
    '30',
    '-1/10',
    '-1/4',
    '-1/2',
    '-4',
    '-8',
    '-16',
    '-30']


def set_get_speed(speed):
    response = requests.put(playerspeed_url,
                            json.dumps({"playbackSpeed": speed}))
    assert response.status_code == 200
    time.sleep(1)
    response = requests.get(playerspeed_url)
    assert response.status_code == 200
    assert response.json()['playbackSpeed'] == speed


@pytest.fixture(scope="class")
def playback_XPUSH():
    response = requests.put(make_tune_services_url(), data=payloads[0])
    print "payload:", payloads[0]
    assert response.status_code == 200
    parsedJson = json.loads(payloads[0])
    global playback_rec_duration_in_sec
    playback_rec_duration_in_sec = parsedJson["duration"]
    time.sleep(1)


def test_XPUSH_playback_success():
    """
            Test to play to valid XPUSH from list
    """
    print "url", url
    print "payload:", payloads[0]
    response = requests.put(url, data=payloads[0])

    assert response.status_code == 200


def test_XPUSH_same_playback():
    """
            Test to play to same valid XPUSH twice
    """
    for i in range(2):
        time.sleep(5)
        print "Playback same recording", payloads[0]
        response = requests.put(url, data=payloads[0])
        assert response.status_code == 200


def test_XPUSH_repeated_requests():
    """
            Test to play to different XPUSH with 5 sec delay
    """
    # do http PUT request
    for i in range(len(payloads)):
        time.sleep(5)
        response = requests.put(url, data=payloads[i])
        assert response.status_code == 200


def test_XPUSH_to_rec_playback():
    """
            Test to switch to recording playback from XPUSH playback
    """
    payload = []
    payload.append(payloads[0])
    payload.append(json.dumps(
        {'id': recordings[1], 'playerstate': {'position': 1}}))
    for i in range(len(payload)):
        print "payload:", payload[i]
        time.sleep(5)
        response = requests.put(url, data=payload[i])
        assert response.status_code == 200


def test_XPUSH_to_live():
    """
            Test to switch to live service from XPUSH playback
    """
    payload = []
    payload.append(payloads[0])
    payload.append(json.dumps(
        {'id': channels[0], 'playerstate': {'position': 1}}))
    for i in range(len(payload)):
        print "payload:", payload[i]
        time.sleep(5)
        response = requests.put(url, data=payload[i])
        assert response.status_code == 200


@pytest.mark.usefixtures('playback_XPUSH')
class Test_Speed_XPUSH:

    def test_XPUSH_playerspeed_default(self):
        """
            Test to validate default speed
        """
        global volume_normal
        response = requests.get(playerspeed_url)
        assert response.status_code == 200
        assert response.json()['playbackSpeed'] == '1'
        response = requests.get(volume_url)
        assert response.status_code == 200
        volume_normal = response.json()['volumeLevel']
        print "volume:", volume_normal

    def test_XPUSH_playerspeed_set_get(self):
        """
                Set & get various trickmodes available for project (values from list speeds_supported)
        """
        for i in range(len(speeds_supported)):
            set_get_speed(speeds_supported[i])
            time.sleep(1)

    def test_XPUSH_playerspeed_set_get_random(self):
        """
                Set & get random value in range (-100 to 100)as speed
        """

        set_get_speed(str(randrange(-100, 100)))
        time.sleep(1)

    def test_XPUSH_playerspeed_play_XPUSH(self):
        """
                Playback other XPUSH while current playback is in 16 speed
        """
        set_get_speed('16')
        time.sleep(1)
        response = requests.put(url, data=payloads[1])
        assert response.status_code == 200
        time.sleep(1)

    def test_XPUSH_playerspeed_volume(self):
        """
                Check the volumelevel when playback is happening with trickmode
        """
        set_get_speed('0')
        time.sleep(1)
        response = requests.get(volume_url)
        assert response.status_code == 200
        print "volume_speed", response.json()['volumeLevel']
        assert response.json()['volumeLevel'] == volume_normal
        time.sleep(1)

    def test_XPUSH_playerspeed_pause_play_XPUSH(self):
        """
                playback other XPUSH while current playback is in pause
        """
        set_get_speed('0')
        time.sleep(2)
        response = requests.put(url, data=payloads[1])
        assert response.status_code == 200
        time.sleep(1)

    def test_XPUSH_playerspeed_tune_live(self):
        """
                Tune to live channel when playback is happening with trickmode and set the speed as 4.
        """
        time.sleep(1)
        set_get_speed('4')
        time.sleep(1)
        response = requests.put(url, data=json.dumps(
            {'id': channels[0], 'playerstate': {'position': 1}}))
        assert response.status_code == 200
        time.sleep(1)


@pytest.mark.usefixtures('playback_XPUSH')
class Test_Position_XPUSH:

    def test_XPUSH_playerposition_set_get(self):
        """
                Test set & get position
        """
        response = requests.get(playerposition_url)
        assert response.status_code == 200
        current_position = response.json()['position']
        response = requests.put(
            playerposition_url, json.dumps({"position": 30}))
        assert response.status_code == 200
        time.sleep(1)
        response = requests.get(playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= current_position + 30

    def test_XPUSH_playerposition_pause_position(self):
        """
                Test position before & after pause, change the position after pause
        """

        response = requests.get(playerposition_url)
        assert response.status_code == 200
        current_position = response.json()['position']
        response = requests.put(playerspeed_url,
                                json.dumps({"playbackSpeed": '0'}))
        assert response.status_code == 200
        time.sleep(5)
        response = requests.get(playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] == current_position
        response = requests.put(
            playerposition_url, json.dumps({"position": 50}))
        assert response.status_code == 200
        time.sleep(1)
        response = requests.put(playerspeed_url,
                                json.dumps({"playbackSpeed": '1'}))
        assert response.status_code == 200
        time.sleep(1)

        response = requests.get(playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] >= current_position + 50

    def test_XPUSH_playerposition_BOF(self):
        """
            Test the Beginning of File of XPUSH
        """
        response = requests.get(playerposition_url)
        assert response.status_code == 200
        current_position = response.json()['position']
        response = requests.put(playerspeed_url,
                                json.dumps({"playbackSpeed": '-30'}))
        assert response.status_code == 200
        time.sleep(1)
        time.sleep(current_position / 30)
        response = requests.get(playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] == 0
    """
    def test_XPUSH_playerposition_EOF(self):
        response = requests.put(playerspeed_url,
                                json.dumps({"playbackSpeed": '30'}))
        assert response.status_code == 200
        time.sleep(1)
        time.sleep(playback_rec_duration_in_sec / 30)
        response = requests.get(playerspeed_url)
        assert response.status_code == 200
        assert response.json()['playbackSpeed'] == '0'
        response = requests.get(playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] == playback_rec_duration_in_sec
    """
