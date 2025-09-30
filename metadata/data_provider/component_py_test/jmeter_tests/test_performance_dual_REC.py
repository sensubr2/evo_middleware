import pytest
from utils import *
from jmeter_utils import *
from content_utils import make_content_url,get_schedule_from_cmdc,get_contentInstance_resource_url
from library_utils import *
from conftest import file_dir
from device_utils import *
from playback_utils import *
from channel_utils import *
from jmeter_tests import *

global USERPROFILE_ID,DEVICE_ID

USERPROFILE_ID = get_STB_userProfileId()
DEVICE_ID = get_STB_deviceId()

"""
Does the setup for 2 recordings and a playback before running jmeter
tests defined in PerformanceTests class in jmeter_tests.py script.
After the tests have run, it generates an html report.

TODO: make service locators used for setup configurable.
"""
@pytest.mark.jmeter_dual_REC
class TestPerformanceDualRecording:
    def setup_class(module):
        """ setup any state specific to the execution of the given class."""
        print "\n\nThis is class level setup ..."
        global booked_ids, data
        booked_ids = []

        device_Id = get_STB_deviceId()
        url = make_playout_url(device_Id)
        response = call_ref_url('put', url, {"id":"dvb://ac.1.1"})
        time.sleep(2)
        assert response.status_code == 200
        response = call_ref_url('get', url)
        assert response.status_code == 200
        contentInstanceId = response.json()['id']
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(),body)
        if (response.status_code == 201):
            print "INFO: booking success: " + str(response.json()['id'])
            # capture id for teardown operation
            booked_ids.append(response.json()['id'])
        else:
            print "ERROR: unable to book id: " + str(contentInstanceId)
            print response.json()['errors']

        response = call_ref_url('put', url, {"id":"dvb://ac.2.4"})
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url('get', url)
        assert response.status_code == 200

        contentInstanceId = response.json()['id']
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(),body)

        # asset post response of event booking
        if (response.status_code == 201):
            print "INFO: booking success: " + str(response.json()['id'])
            # capture id for teardown operation
            booked_ids.append(response.json()['id'])
        else:
            print "ERROR: unable to book id: " + str(contentInstanceId)
            print response.json()['errors']

        payloads = get_payload_recordings_with_duration("0:5:0")
        response = call_ref_url_without_json_dump("put", url, payloads[0])
        assert response.status_code == 200
        response = ref_rcu_press_key("0xE002")
        assert response.status_code == 200
        time.sleep(0.5)
        response = ref_rcu_release_key("0xE002")
        assert response.status_code == 200
        time.sleep(0.5)

    def teardown_class(module):
        """ teardown any state that was previously setup with a setup_class
        method.
        """
        print "\n\nThis is class level teardown ..."
        stop_url = "recordingState/inProgress/"
        time.sleep(5)
        for i in booked_ids:
            response = call_ref_url('delete', make_delete_url(stop_url + i))
            if (response.status_code != 200):
                print "WARNING: Delete failed for id: " + str(i) + ' ' + str(response.status_code)
        process_json()


    def test_runAllTests(self):
        tests = TestPerformance()
        tests.test_planner_urls()
        tests.test_planner_sortByTitle_nonTranscode_url()
        tests.test_planner_transcode_url()
        tests.test_planner_sortByDate_nonTranscode_url()
        tests.test_planner_sortByType_nonTranscode_url()
        tests.test_channels()

        tests.test_devices_get_url()
        tests.test_devices_playout_main_url()
        tests.test_user_profile_url()
        #tests.test_user_profile_favoriteChannels_url()
        tests.test_devices_playout_main_volume_url()
        tests.test_devices_playout_main_speed_url()
        tests.test_devices_playout_main_position_url()
