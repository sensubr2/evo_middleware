import time
from content_utils import get_schedule_from_cmdc
from library_utils import *
from conftest import elk_endpoint
from channel_utils import *
import os
from device_utils import *
from playback_utils import *


def setup_module():
    """ setup any state specific to the execution of the given module."""
    print  "\n\nThis is event booking module level setup ..."
    global booked_ids, data, device_Id
    device_Id = get_STB_deviceId()
    booked_ids = []
    # remove existing bookings
    delete_ongoing_future_bookings()

    data = get_schedule_from_cmdc(['dvb://ac.2.4'], 12)
    # get content instance id for booking current event
    contentInstanceId1 = data[data.keys()[0]][0]

    # Generate the URL for event booking and get the response
    body = {
        "contentInstanceId": contentInstanceId1,
        "bookingType": "event"}
    response = call_ref_url('post', make_booking_url(), body)
    booked_ids.append(response.json()['id'])

    # asset post response of event booking
    assert response.status_code == 201

    # get content instance id for booking current event
    contentInstanceId2 = data[data.keys()[0]][1]

    # Generate the URL for event booking and get the response
    body = {
        "contentInstanceId": contentInstanceId2,
        "bookingType": "event"}
    response = call_ref_url('post', make_booking_url(), body)
    # capture id for teardown operation
    booked_ids.append(response.json()['id'])
    # asset post response of event booking
    assert response.status_code == 201
    time.sleep(5)

    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_bookings'
    epstruct['method'] = 'post'
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is event booking module level teardown ..."
    for i in booked_ids:
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

class TestBooking:

    def test_standby(self):
        """
        Test to validate standby and wake up from standby
        """
        global playback_id
        valid_key = ["E000","E000"]
        #base_url = make_devices_rcu_key_url(device_id)
        for key in valid_key:
            response = ref_rcu_press_key(key)
            assert response.status_code == 200
            time.sleep(0.5)
            response = ref_rcu_release_key(key)
            assert response.status_code == 200
            time.sleep(5)

        filter_query = 'bookingType=event&embed=eventBooking&recordingState=inProgress'
        response = call_ref_url('get', make_booking_filter_url(filter_query))
        assert response.status_code == 200
        playback_id = response.json()['content'][0]['id']
        time.sleep(45)

    def test_playout_rec_playback(self):
        """Test to validate playback"""
        body = {
            "id": playback_id
        }
        url = make_playout_url(device_Id)
        response = call_ref_url('put', url, body)
        assert response.status_code == 200
        time.sleep(5)
        playerposition_url = make_playerposition_url(device_Id)
        response = call_ref_url('get', playerposition_url)
        assert response.status_code == 200
        assert response.json()['position'] > 2
        time.sleep(5)

    def test_record_playerspeed(self):
       """" Validate Recording placyback trickmodes"""
       speeds = [
           '2',
           '4',
           '8',
           '-4',
           '1/4',
           '1/2',
           '1/10',
           '-8',
           '-4',
           '4',
           '-2',
           '8',
           '4',
           '-1/10',
           '-1/4',
           '-1/2',
           '0',
       ]

       for i in range(len(speeds)):
           set_get_speed(speeds[i])

       time.sleep(0.5)

       response = ref_rcu_press_key("0xE002U")
       assert response.status_code == 200
       time.sleep(0.5)
       response = ref_rcu_release_key("0xE002U")
       assert response.status_code == 200
