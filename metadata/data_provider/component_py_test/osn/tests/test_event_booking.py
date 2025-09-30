from utils import *
import json
import time
import datetime
from conftest import opts as config
from content_utils import get_schedule_from_cmdc, convertCMDCtoDVB
from osn_utils import get_schedule_from_cmdc_OSN, convertCMDCtoDVB
from library_utils import make_delete_url, make_booking_url, make_stop_url, make_planner_url, get_contentObject_from_planner_list, ref_planner_total_count, delete_ongoing_future_bookings
from device_utils import get_STB_deviceId
from conftest import elk_endpoint
import os


def setup_module():
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is event booking module level setup ..."
    global booked_ids, data
    booked_ids = []
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    data = get_schedule_from_cmdc_OSN(['101'], 12)
    
    if len(data) == 0:
        return False

    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_bookings'
    epstruct['method'] = 'post'
#     epstruct['queryParameters'] = ['reminderBooking',
#                            'reminderState', 'downloadState', 'recordingState']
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

@pytest.mark.skipif(setup_module()==False,reason="setup module failed")
class TestBooking:

    @pytest.mark.sanity
    def test_booking_success_schemaValidation(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("booking.json"), response.json())

    def test_booking_failure_schemaValidation(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][2]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # book an already existing record
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking failure
        assert response.status_code == 403

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("error.json"), response.json())

    def test_bookRecord_success(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][3]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

    def test_bookRecordTwice_checkForError403(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][4]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # book an already existing record
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking failure
        assert response.status_code == 403

    '''
    def test_bookIncorrectEvent_checkForError403(self):
        #get content instance id for booking
        contentInstanceId = get_contentInstance_id("101",5)

        #Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId + "_",
            "bookingType":"event"}
        #body = {"contentInstanceId": eventId,"bookingType": "event", "targetDevices": ["cDVR"]}
        #response = requests.post(make_remote_booking_url(params), data=json.dumps(body), headers= { "x-cisco-vcs-identity" :header, "X-Forwarded-For":"10.149.204.10", "Content-Type": "application/json"})
        response =requests.post(make_booking_url(), data= json.dumps(body))

        #asset post response of event booking
        assert response.status_code == 403
        '''

    def test_book_prefixXtoContentID_checkForError400(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][6]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": "X" + myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

    def notest_to_check_conflictError409(self):
        # get content instance id's for booking
        now = datetime.datetime.now()
        eventTime = int((time.mktime(now.timetuple())
                         * 1000) + 2 * 60 * 60 * 1000)
        event_url = "http://" + config['stb']['ip'] + ':' + \
            config['stb']['port'] + "/cmdc/content?region=" + \
            str(region) + "&broadcastDateTime" + \
            str(eventTime) + "~" + str(eventTime) +\
            "&serviceList=dvb://ac.1.3&serviceList=101"
        response = requests.get(event_url)
        contentInstanceId1 = response.json()['contents'][0]['instanceId']
        contentInstanceId2 = response.json()['contents'][1]['instanceId']

        # Generate the URL for event1 booking and get the response
        body = {
            "contentInstanceId": contentInstanceId1,
            "bookingType": "event"}
        response = call_ref_url(
            'post', make_booking_url(), data=json.dumps(body))

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId2,
            "bookingType": "event"}
        response = call_ref_url(
            'post', make_booking_url(), data=json.dumps(body))

        # asset post response of event booking
        assert response.status_code == 409

    def test_to_check_bookingType(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][7]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert booking type is same as posted
        assert response.json()['bookingType'] == "event"

    def test_to_check_bookingID_isCreated(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][8]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert booking ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Booking ID is not created"

    def test_to_check_errorID403(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][9]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # book an already existing record
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking failure
        assert response.status_code == 403

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()[
            'id'] == "FORBIDDEN_REASON_RESOURCE_ALREADY_EXIST"

    def test_to_check_errorMessage403(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][10]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # book an already existing record
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking failure
        assert response.status_code == 403

        # assert error ID is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The event is already booked"
        assert error in response.json()['errors']

    def test_to_check_errorID400(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][11]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": "X" + myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "BAD_REQUEST"

    def test_to_check_errorMessage400(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][12]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": "X" + myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert error in response.json()['errors']

    def test_to_check_plannerEvent_href(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][13]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert planner href is created
        assert response.json()['_links'][
            'plannerEvent'] is not None, "ERROR: Planner event href is not available"

        assert response.json()['_links'][
            'plannerEvent']['href'] == "/contentInstances/" + urllib.quote_plus(convertCMDCtoDVB(contentInstanceId))

        assert response.json()['_links'][
            'plannerEvent']['method'] == "GET"

    def test_to_check_eventBooking_href(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][14]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert eventBooking href is created
        assert response.json()['_links'][
            'eventBooking'] is not None, "ERROR: Event booking href is not available"

        assert response.json()['_links'][
            'eventBooking']['href'] == "/agg/library/bookings/" + urllib.quote_plus(response.json()['id'])

        assert response.json()['_links'][
            'plannerEvent']['method'] == "GET"

    def test_to_check_recordingContentState(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][15]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert record content state is available
        assert response.json()[
            'recordingContentState'] is not None, "ERROR: recordingContentState is not available"
        assert response.json()["recordingContentState"] == 'empty'

    def test_to_check_recordingState_futureEvent(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][16]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert recordingState in planner
        assert response.json()['recordingState'] == "notStarted"
#Not Working
    def test_restartStoppedRecording(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][0]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201
		
        time.sleep(5)

        print response.json()
        #assert recordingState in planner
        assert response.json()['recordingState'] == "inProgress"

        time.sleep(35)
		
		#stop teh ongoing recordingState
        response = cal_ref_url('delete', make_stop_url(response.json()['id']))
		
		# asset post response of record stop
        assert response.status_code == 201
		
        time.sleep(5)
		
		#assert recordingState in planner
        assert response.json()['recordingState'] == "ended"
		
		# book an already existing but stopped record
        response = call_ref_url('post', make_booking_url(), body)
		
		# asset post response of record stop
        assert response.status_code == 201
		
        time.sleep(5)
		
		#assert recordingState in planner
        assert response.json()['recordingState'] == "inProgress"

        response = call_ref_url('delete', make_delete_url(response.json()['id']))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(response.json()['id'])
			

    def test_to_check_recordingState_ongoingEvent(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][0]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        print myFinalString
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)
        print response.json()
        # asset post response of event booking
        assert response.status_code == 201
        time.sleep(5)
        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert recordingState in planner
        assert response.json()['recordingState'] == "inProgress"

    def test_to_check_targetDevices_isAvailable(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][17]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert targetDevices is available
        assert response.json()[
            'targetDevices'] is not None, "ERROR: targetDevices is not available"
        targetDevicesId = get_STB_deviceId()

        #assert response.json()['targetDevices'] == targetDevicesId
        assert targetDevicesId in response.json()['targetDevices']

    def test_to_check_createdDate_isAvailable(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][18]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert created datetime is not null
        assert response.json()[
            'created'] is not None, "ERROR: Created datetime is not available"

    def test_to_check_lastModifiedDate_isAvailable(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][19]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert modified datetime is not null
        assert response.json()[
            'lastModified'] is not None, "ERROR: Last modified datetime is not available"

    def test_to_check_booking_is_done_for_same_contentInstanceID(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][20]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert modified datetime is not null
        assert response.json()[
            'contentInstanceId'] is not None, "ERROR: ContentInstanceId is not available"
        resContentInstanceId = response.json()['contentInstanceId']

        assert resContentInstanceId == convertCMDCtoDVB(contentInstanceId)

    def test_to_check_contentInstanceId_isMandatory_fields_for_booking(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][21]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

    def test_to_check_bookingType_isMandatory_fields_for_booking(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][22]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

    def test_to_check_put_request_on_bookingURL(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][23]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('put', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 405

    def test_to_check_sameBookingIdIsPresentInPlanner(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][24]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert booking ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Booking ID is not created"

        #assert booking is available in planner
        res = call_ref_url('get', make_planner_url() + "?sort=-date")
        #count = res.json()['count']
        assert res.json()['content'][0]['id'] == response.json()['id']

    def test_to_check_bookingTypeIsPresentInPlanner(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][25]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # assert booking type is same as posted
        assert response.json()[
            'bookingType'] == "event", "ERROR: Booking type is not same as posted"

        #assert booking is available in planner

        filter = 'embed=eventBooking'
        content_found = get_contentObject_from_planner_list(response.json()['id'],
                                                            ref_planner_total_count(filter)['item_list'])

        assert response.json()['bookingType'] == \
            content_found['data']['booking']['bookingType']

    def test_to_check_title_isAvailableInPlanner(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][26]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert booking is available in planner
        res = call_ref_url('get', make_planner_url())
        count = res.json()['count']
        assert res.json()['content'][
            count - 1]['content']['title'] is not None, "ERROR: Title is not available"

    def test_to_check_durationIsPresentInPlanner(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][27]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        #assert booking is available in planner
        res = call_ref_url('get', make_planner_url())
        count = res.json()['count']
        assert res.json()['content'][
            count - 1]['content']['duration'] is not None, "ERROR: Duration is not available"

    def test_to_check_invalidpayloadSyntax(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][28]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event" + ","}
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

    def test_to_check_bookingWithOptionalParameters(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][29]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        target = []
        target.insert(0, get_STB_deviceId())
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event",
            "targetDevices": target,
            "conflictDetectOption": "none"}

        response = call_ref_url('post', make_booking_url(), body)
        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

    def notest_to_check_pastEventBooking(self):
        """
        Description: Validate past event booking response
        """
        # Generate the URL for event booking and get the response
        past_epoch_time = int(time.mktime(
            datetime.datetime.now().timetuple()) - 2000) * 1000
        pastEvent_url = make_base_url() + '/cmdc/content?region=' + str(region) + \
            '&serviceList=101&broadcastDateTime=' + \
            str(past_epoch_time) + '~' + str(past_epoch_time)

        # Capture all the instanceIds.
        pastEvent_response = call_ref_url("get", pastEvent_url)
        contentInstanceId = pastEvent_response.json()['contents'][
            0]['instanceId']
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event",
            "conflictDetectOption": "none"}

        response = call_ref_url('post', make_booking_url(), body)
        # asset post response of past event booking
        assert response.status_code == 403
        assert response.json()[
            'id'] == "FORBIDDEN_REASON_CONTENT_NOT_AVAILABLE"
        assert "Provided content is either un-available or invalid" in response.json()[
            'errors']
