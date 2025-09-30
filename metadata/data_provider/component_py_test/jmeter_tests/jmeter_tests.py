import pytest
from utils import *
from jmeter_utils import *
from content_utils import make_content_url,get_schedule_from_cmdc,get_contentInstance_resource_url
from library_utils import *
from conftest import file_dir
from device_utils import *
from playback_utils import *
from channel_utils import *

global USERPROFILE_ID,DEVICE_ID,LIMIT,PAGE_LOCATOR,NUM_OF_REQUESTS_AT_A_TIME

USERPROFILE_ID = get_STB_userProfileId()
DEVICE_ID = get_STB_deviceId()
LIMIT=40
PAGE_LOCATOR_ALL=5
PAGE_LOCATOR_TRANSCODE=10
NUM_OF_REQUESTS_AT_A_TIME = 10
"""
All planner GET scenarios that can be re-used with different value combinations can 
be added to this class.

In case the scenario being tested covers only one specific usecase, then it should
be written directly as a test function in PerformanceTest class.

TODO: move page 'limit', 'locator' values and jmeter 'loop count' and 'users' to config file.
"""
class PlannerFilterCombinations:
    global MAX_PLANNER_LOCATOR

    """
    The value of 'locator' request param which it should not cross for testing.
    This is the maximum 'locator' value an '/agg/library/planner' url can take.
    A greater value might crash the STB.

    Once the crash issue is fixed in data_provider code, this constant can be removed.
    """
    MAX_PLANNER_LOCATOR = 10000

    """
    Forms the final planner query, runs the jmeter tests, saves test results and validates results.
    These steps are common for all planner GET requests, what usually varies is collapse, limit and locator values.
    """
    def planner_page(self,query=None,collapse_value="false",sort_value="title",description="planner performance test",page_limit=10,page_locator=0,loop_count=1,users=5):

        if MAX_PLANNER_LOCATOR < page_locator:
            page_locator = MAX_PLANNER_LOCATOR

        #page_locator -= page_limit

        req_url = make_planner_url()+ query + "&limit="+str(page_limit)+"&locator="+str(page_locator)+"&sort="+sort_value
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, description+" [limit "+str(page_limit)+"] [locator "+str(page_locator)+"]", loop_count, "GET",None,users,users)
        save_results_to_file(result)
        #assert result["Err"] <= 0
        #assert result["Max"] < 2000

    """
    Helper function to form planner query with all filter options except 'transcoding'
    and then run jmeter test for the first page, and last page.
    Currently not testing the actual last page due to an issue in planner query, once that is resolved, the function needs to be updated.
    """
    def planner_all_preparedStatement_filters_url(self,collapse_value="false",sort_value="title",description="planner performance test",loop_count=1):
        query = "?bookingType=event,season,vod,manual&recordingContentState=empty,partial,complete&recordingState=notStarted,\
inProgress,ended,suspended,failed&embed=seasonBooking,eventBooking,showBooking,reminderBooking&downloadState=notStarted,inProgress,\
ended,suspended,failed&downloadedContentState=empty,partial,complete"

        self.planner_page(query,collapse_value,sort_value,description,LIMIT,0,loop_count,NUM_OF_REQUESTS_AT_A_TIME)
        self.planner_page(query,collapse_value,sort_value,description,LIMIT,PAGE_LOCATOR_ALL,loop_count,NUM_OF_REQUESTS_AT_A_TIME)

    """
    helper function to test transcodings planner filter.
    """
    def planner_dynamicStatement_filters_url(self,collapse_value="false",sort_value="title",description="planner performance test",loop_count=1):
        query = "?bookingType=event,season,manual&transcodeState=booked&collapse="+str(collapse_value)

        #self.planner_page(query,collapse_value,sort_value,description,40,0,loop_count,1)
        #self.planner_page(query,collapse_value,sort_value,description,40,8,loop_count,1)

    """
    planner url : recordingType and recordingState.
    """
    def planner_recording_filters_url(self,collapse_value="false",sort_value="title",description="planner performance test",loop_count=1):
        query = "?recordingContentState=empty,partial,complete&recordingState=notStarted,\
inProgress,ended,suspended,failed"

        self.planner_page(query,collapse_value,sort_value,description,LIMIT,0,loop_count,NUM_OF_REQUESTS_AT_A_TIME)
        self.planner_page(query,collapse_value,sort_value,description,LIMIT,PAGE_LOCATOR_ALL,loop_count,NUM_OF_REQUESTS_AT_A_TIME)

    """
    planner url : booking type.
    """
    def planner_booking_filters_url(self,collapse_value="false",sort_value="title",description="planner performance test",loop_count=1):
        query = "?bookingType=event,season,vod,manual"

        self.planner_page(query,collapse_value,sort_value,description,LIMIT,0,loop_count,NUM_OF_REQUESTS_AT_A_TIME)
        self.planner_page(query,collapse_value,sort_value,description,LIMIT,PAGE_LOCATOR_ALL,loop_count,NUM_OF_REQUESTS_AT_A_TIME)

    """
    planner url : recording state, event.
    """
    def planner_recState_event_filters_url(self,collapse_value="false",sort_value="title",description="planner performance test",loop_count=1):
        query = "?bookingType=event,season,vod,manual&recordingState=notStarted,\
inProgress,ended,suspended,failed"

        self.planner_page(query,collapse_value,sort_value,description,LIMIT,0,loop_count,NUM_OF_REQUESTS_AT_A_TIME)
        self.planner_page(query,collapse_value,sort_value,description,LIMIT,PAGE_LOCATOR_ALL,loop_count,NUM_OF_REQUESTS_AT_A_TIME)

"""
Common scenarios for Event reminder booking/deletion, recording booking/deletion and Season booking/deletion.
Although booking and deletion scenario is same for season, its payload and delete url's are slightly different,
hence season jmeter test is not yet implemented.
"""
class ReminderRecordingScenarios:
    def booking_and_delete(self,post_url,delete_url,test="reminder",service_locator="dvb://ac.1.1",duration=1):
        #max_loop_count = 3
        postErrorCount = 0
        postMaxValue = 0
        deleteErrorCount = 0
        deleteMaxValue = 0
        post_payload_file = "payload.csv"
        delete_id_file = "ids.csv"

        data = get_schedule_from_cmdc([service_locator], duration)
        payloadDataFile = open("./jmeter_tests/"+post_payload_file, 'w')

        events = data[data.keys()[0]]
        event_count = len(events)
        if event_count > 2:
            #if event_count > max_loop_count:
                #event_count = max_loop_count +2

            #we want to skip the first event because reminder cannot be set for the current event.
            #and we are skipping the second event just to escape the edge case of being at the end
            #of current event.
            i = 1
            while i+1 < event_count:
                i=i+1
                payloadDataFile.write(events[i])
                if i+1<event_count:
                    payloadDataFile.write("\n")

            payloadDataFile.close()
            print "booking URL: " + post_url
            loop_count = event_count -2
            #keeping number of users to 1 to make sure each event is booked for reminder only once.
            result = run_jmeter_test(post_url, test+" booking [ for "+str(loop_count)+" events]", loop_count, "POST BOOKING",post_payload_file,0,1)
            save_results_to_file(result)
            postErrorCount = result["Err"]
            postMaxValue = result["Max"]
            print "\npostErrorCount is ",postErrorCount,", loop_count is ",loop_count

            #if there are any successful bookings, delete them.
            if postErrorCount < loop_count:
                ids = process_post_success_response_file(loop_count,"./jmeter_tests/"+delete_id_file)
                #reminder id will be added at runtime in jmeter
                print " delete URL: " + delete_url
                result = run_jmeter_test(delete_url, test+" delete [for "+str(len(ids))+" events]", len(ids), "DELETE BOOKING",delete_id_file,0,1)
                save_results_to_file(result)
                deleteErrorCount = result["Err"]
                deleteMaxValue = result["Max"]


            os.remove("./jmeter_tests/"+post_payload_file)
            os.remove("./jmeter_tests/"+delete_id_file)
            assert postErrorCount <= 0
            assert postMaxValue < 2000
            assert deleteErrorCount <= 0
            assert deleteMaxValue < 2000


        else:
            print "cannot test reminder bookings, no future events."

"""
Jmeter performance tests per each scenario go into this class.
These tests are invoked from either 'test_performance_dual_REC.py' or 'test_performance_no_REC.py'

run commands:
# runs tests on the box and generates test report.
py.test -svm jmeter_no_REC

#starts 2 recordings and a playback of a recorded event before running tests.
#And then generates test report.

py.test -svm jmeter_dual_REC
"""
class TestPerformance:

    def test_planner_sortByTitle_nonTranscode_url(self):
        planner = PlannerFilterCombinations()
        planner.planner_all_preparedStatement_filters_url("false","title","all planner filters except transcoding. collapse=false. sort=title",5)
        planner.planner_all_preparedStatement_filters_url("false","-title","all planner filters except transcoding. collapse=false, sort=-title",5)
        #planner.planner_all_preparedStatement_filters_url("true","-title","all planner filters except transcoding. collapse=true, sort=-title",5)

    def test_planner_transcode_url(self):
        planner = PlannerFilterCombinations()
        planner.planner_dynamicStatement_filters_url("false","title","planner: all filters except transcoding, collapse=false, sort=title",5)

    def test_planner_sortByDate_nonTranscode_url(self):
        planner = PlannerFilterCombinations()
        planner.planner_all_preparedStatement_filters_url("false","date","all planner filters except transcoding. collapse=false. sort=date",5)
        planner.planner_all_preparedStatement_filters_url("false","-date","all planner filters except transcoding. collapse=false, sort=-date",5)
        #planner.planner_all_preparedStatement_filters_url("true","-date","all planner filters except transcoding. collapse=true, sort=-date",5)

    def test_planner_sortByType_nonTranscode_url(self):
        planner = PlannerFilterCombinations()
        planner.planner_all_preparedStatement_filters_url("false","type","all planner filters except transcoding. collapse=false. sort=type",5)
        planner.planner_all_preparedStatement_filters_url("false","-type","all planner filters except transcoding. collapse=false, sort=-type",5)
        #planner.planner_all_preparedStatement_filters_url("true","-type","all planner filters except transcoding. collapse=true, sort=-type",5)

    def test_planner_urls(self):
        planner = PlannerFilterCombinations()
        planner.planner_recording_filters_url("false","type","planner: recordings. collapse=false. sort=type",5)
        planner.planner_booking_filters_url("false","type","planner: bookings. collapse=false. sort=type",5)
        planner.planner_recState_event_filters_url("false","type","planner: bookings, recordings. collapse=false. sort=type",5)

    def test_devices_get_url(self):
        #/devices : [GET]
        req_url = make_devices_url()
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "devices information", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000

    def test_devices_playout_main_url(self):
        #/devices/playout/main : [GET]
        req_url = make_playout_url(DEVICE_ID)
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "devices playout main", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000

    def test_user_profile_url(self):
        req_url = make_favorite_channels_url(USERPROFILE_ID)
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "User profiles settings", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000

    '''
    def test_user_profile_favoriteChannels_url(self):
        req_url = make_favorite_channels_url(USERPROFILE_ID)+'favoriteChannels'
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "User profiles favorite channels", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000
    '''
    '''
    def test_devices_deivceId_url(self):
        #/devices/{deviceId} : [GET]
        req_url = make_devices_url()+"/"+DEVICE_ID
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "devices [/devices/\{deviceId\}]", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000
    '''
    def test_devices_playout_main_volume_url(self):
        #/devices/playout/main : [GET]
        req_url = make_playerVolume_url(DEVICE_ID)
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "devices playout main volume", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000

    def test_devices_playout_main_speed_url(self):
        #/devices/playout/main : [GET]
        req_url = make_playerspeed_url(DEVICE_ID)
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "devices playout main speed]", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000

    def test_devices_playout_main_position_url(self):
        #/devices/playout/main : [GET]
        req_url = make_playerposition_url(DEVICE_ID)
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "devices playout main position]", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000

    def test_reminder_booking_delete(self):
        test = ReminderRecordingScenarios()
        test.booking_and_delete(make_reminder_url(),make_reminder_url(),"reminder")

    def test_event_booking_delete(self):
        test = ReminderRecordingScenarios()
        test.booking_and_delete(make_booking_url(),make_booking_url(),"event")

    def test_channels(self):
        req_url = make_get_services_url()
        response = call_ref_url("get", req_url)
        assert response.status_code == 200
        json_data = response.json()
        last_page_locator = json_data["total"] - 20

        requests = [{"url":req_url+"?limit=20&locator=0","desc":"channels first page"},\
                    {"url":req_url+"?limit=20&locator="+str(last_page_locator),"desc":"channels last page"}]

        for req in requests:
            print "request URL: " + req["url"]
            result = run_jmeter_test(req["url"], req["desc"], 10, "GET")
            save_results_to_file(result)
            assert result["Err"] <= 0
            assert result["Max"] < 2000

    '''
    def test_configuration_url(self):
        #/devices/playout/main : [GET]
        req_url = make_base_url()+"/configuration"
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "configuration", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000

    def test_planner_url(self):
        req_url = make_planner_url()+"?limit=255"
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "planner", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000
    '''

    def test_pvrContentInstance_url(self):
        planner_response = call_ref_url("get", make_planner_url())
        assert planner_response.status_code == 200

        booking_ids = list_booking_ids_from_planner(planner_response.json())
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        req_url = get_contentInstance_resource_url(PVR_contentInstanceId)
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "PVRContentInstances", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000

    def test_linear_contentInstance_url(self):
        content_resp = call_ref_url("get",
                    make_content_url("25264", "dvb://ac.1.1", 100));
        assert content_resp.status_code == 200;
        last_cont_idx = len(content_resp.json()["contents"]);

        req_url = get_contentInstance_resource_url(
                urllib.quote_plus(content_resp.json()["contents"][last_cont_idx - 1]["instanceId"]));
        print "request URL: " + req_url
        result = run_jmeter_test(req_url, "linearContentInstanceURL", 10, "GET")
        save_results_to_file(result)
        assert result["Err"] <= 0
        assert result["Max"] < 2000
