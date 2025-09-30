from utils import *
import json
import time
import datetime
from conftest import opts as config
from conftest import file_dir as test_home
from conftest import ref_version
from content_utils import get_schedule_from_cmdc
from library_utils import *
from channel_utils import ref_get_channels
from device_utils import get_STB_deviceId
from playback_utils import make_playout_url
from conftest import elk_endpoint
import os

# get item list from cmdc

def setup_module(module):
    print "\n\n< Planner with Booking > module level SETUP ..."
    global booked_ids, bookingSchema, plannerSchema, data, \
            booking_response, planner_response, booking_json, filter_query
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    booked_ids = []
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 1)
    bookingSchema = get_schema_path('booking.json')
    plannerSchema = get_schema_path('libraryPlanner.json')
    
    contentInstanceId = data[data.keys()[0]][5]
    body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
    booking_response = call_ref_url("post",
                                make_booking_url(),body)
     
    filter_query = 'embed=eventBooking&sort=-title&bookingType=event'
 
    planner_response = call_ref_url('get',\
                        make_planner_url() )
     
    booking_json = get_contentObject_from_planner_list(\
                        booking_response.json()['id'],\
                        ref_planner_total_count(filter_query)['item_list'])
    
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = 'get'
    epstruct['queryParameters'] = 'embed'
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)
    
def teardown_module(module):
    print "\n\n< Planner with Booking > module level TEARDOWN ..."
    for i in booked_ids:
        print "Delete id: " + str(i)            
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

#@pytest.mark.usefixtures('delete_planner_list')
@pytest.mark.planner
class TestPlannerBooking:
    @pytest.mark.sanity
    def test_after_post_planner_schemaValidation(self):

        assert booking_response.status_code == 201
        
        # capture id for teardown operation
        booked_ids.append(booking_response.json()['id'])

        assert validate_json_draft4(
            bookingSchema, booking_response.json())
        # Validate planner response time
        assert planner_response.status_code == 200
        
    @pytest.mark.sanity
    def test_ContentId_created(self):
        assert booking_json['object_found'] == True

    @pytest.mark.sanity
    def test_to_check_bookingID_isCreated(self):

        assert booking_response.json()['id'] == \
                booking_json['data']['booking']['id']

    def test_to_check_bookingType(self):
        assert booking_response.json()['bookingType'] == \
                booking_json['data']['booking']['bookingType']

    @pytest.mark.sanity
    def test_to_check_contentInstanceId(self):
        assert booking_response.json()['contentInstanceId'] == \
                booking_json['data']['booking']['contentInstanceId']

    def test_to_check_title(self):
        assert booking_response.json()['title'] == \
                booking_json['data']['booking']['title']

    def test_to_check_created_time(self):
        assert booking_response.json()['created'] == \
                booking_json['data']['booking']['created']

    def test_to_check_lastModified(self):
        assert booking_response.json()['lastModified'] == \
                booking_json['data']['booking']['lastModified']

    @pytest.mark.sanity
    def test_to_check_recordingState(self):
        assert booking_response.json()['recordingState'] == \
                booking_json['data']['booking']['recordingState']

    @pytest.mark.sanity
    def test_to_check_recordingContentState(self):
        assert booking_response.json()['recordingContentState'] == \
                booking_json['data']['booking']['recordingContentState']

    def test_to_check_targetDevices(self):
        assert booking_response.json()['targetDevices'] == \
                booking_json['data']['booking']['targetDevices']

    def test_to_check_links(self):
        assert booking_json['data']['booking']['_links'] is not None

    @pytest.mark.sanity
    def test_to_check_links_eventBooking(self):
        assert booking_json['data']['booking']\
                ['_links']['eventBooking']['href'] == booking_response.json()\
                ['_links']['eventBooking']['href']

    @pytest.mark.sanity
    def test_to_check_links_plannerEvent(self):
        assert booking_json['data']['booking']\
                ['_links']['plannerEvent']['href'] == booking_response.json()\
                ['_links']['plannerEvent']['href']
    
    def test_to_check_links_eventBooking_with_encoded(self):
        expected_url = '/agg/library/bookings/' + \
                urllib.quote_plus(str(booking_response.json()['id']))
        print "\nExpected Encrypted URL: " + expected_url
        assert booking_json['data']['booking']\
                ['_links']['eventBooking']['href'] == expected_url

    def test_to_check_links_plannerEvent_with_encoded(self):
        expected_url = '/contentInstances/' + \
                urllib.quote_plus(str(booking_response.json()['contentInstanceId']))
        print "nExpected Encrypted URL: " + expected_url
        assert booking_json['data']['booking']\
                ['_links']['plannerEvent']['href'] == expected_url

    def test_to_check_recordingState_ongoingEvent(self):
        
        # test for "inProgress" condition
        assert booking_response.json()['recordingState'] == \
                booking_json['data']['booking']['recordingState']

    def test_isViewed_and_isLocked_current_event(self):

        body = {
                "contentInstanceId": data[data.keys()[0]][0],
                "bookingType": "event"}
        booked_response = call_ref_url("post",
                                    make_booking_url(),body)
        
        assert booked_response.status_code == 201
        
        booked_ids.append(booked_response.json()['id'])
        
        planner_json = get_contentObject_from_planner_list(\
                        booked_response.json()['id'],\
                        ref_planner_total_count(filter_query)['item_list'])
        
        assert planner_json['data']['isViewed'] == False
        
        #Wait for 60 sec to record
        sleep(60)
        
        stop_url = make_delete_url("recordingState/inProgress/" + str(booked_response.json()['id']))
        response = call_ref_url("delete", str(stop_url))
        
        assert response.status_code == 200 
    
        channels = ref_get_channels()
        sleep(2)
        body = {'id':str(booked_response.json()['id'])}
        device_id = get_STB_deviceId();
        response = call_ref_url("put", make_playout_url(device_id), body)
        assert response.status_code == 200
        # Sleep for 5 sec
        sleep(5)
        
        response = call_ref_url("put", make_playout_url(device_id), \
        {"id": 'dvb://ac.2.38f'})
        
        assert response.status_code == 200

        planner_json = get_contentObject_from_planner_list(\
                        booked_response.json()['id'],\
                        ref_planner_total_count(filter_query)['item_list'])
        
        assert planner_json['data']['isViewed'] == True
        response = call_ref_url("put", make_playout_url(device_id), {'id': channels[0]})
        assert response.status_code == 200
        
        assert planner_json['data']['isLocked'] == False
        
        # Sleep for 3 sec
        sleep(3)
        lock_url = str(make_base_url()) + str('/pps/households/1/catalog/') + \
                str(booked_response.json()['id']) + str('/lock')
        response = call_ref_url("put", lock_url, {"lock" : unicode("true", "utf-8")})
        
        assert response.status_code == 200
        
        # Sleep for 3 sec
        sleep(3)
        
        planner_json = get_contentObject_from_planner_list(\
                        booked_response.json()['id'],\
                        ref_planner_total_count(filter_query)['item_list'])
        
        assert planner_json['data']['isLocked'] == True
        
    def test_to_check_recordingState_futureEvent(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][7]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        book_response = call_ref_url("post", make_booking_url(),body)

        # asset post response of event booking
        assert book_response.status_code == 201
        
        # capture id for teardown operation
        booked_ids.append(book_response.json()['id'])
        
        filter_query = 'embed=eventBooking&sort=-date&bookingType=event'
         
        plan_response = call_ref_url('get',\
                        make_booking_filter_url(filter_query))
        
        assert plan_response.status_code == 200
        assert validate_json_draft4(plannerSchema, \
                                    plan_response.json())
        
        # test for "notStarted" condition
        assert book_response.json()['recordingState'] == plan_response.json()\
                            ['content'][0]['booking']['recordingState']
