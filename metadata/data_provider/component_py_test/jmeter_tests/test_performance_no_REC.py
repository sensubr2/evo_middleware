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
Runs jmeter tests defined in PerformanceTests class in jmeter_tests.py script.
After the tests have run, it generates an html report.

Currently it assumes the box is in idle state, i.e there are no recordings or
playbacks or transcoding that are going on. Perhaps it should be enhanced to
make sure that the box is actually in idle state.
"""
@pytest.mark.jmeter_no_REC
class TestPerformanceNoRecording:
    def teardown_class(module):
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
        tests.test_reminder_booking_delete()
        tests.test_event_booking_delete()
