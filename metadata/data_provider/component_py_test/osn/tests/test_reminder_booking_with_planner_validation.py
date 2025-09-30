import pytest
from conftest import opts as config
from conftest import file_dir as test_home
from conftest import ref_version
from utils import get_schema_path, call_ref_url, validate_json_draft4
from content_utils import get_schedule_from_cmdc, convertCMDCtoDVB
from osn_utils import get_schedule_from_cmdc_OSN, convertCMDCtoDVB
from library_utils import make_delete_url, make_booking_url, make_reminder_url,\
    make_planner_url, get_contentObject_from_planner_list,\
    ref_planner_total_count, delete_reminder_bookings
import urllib
from device_utils import get_STB_deviceId
from conftest import elk_endpoint
import os


# setup and teardown fixtures

def setup_module(module):
    print "\n< Reminder Booking & Planner > module level SETUP ..."
    global reminder_ids, booked_ids, reminderSchema, data, booking_response, booking_object
    reminder_ids = []
    booked_ids = []
    
    # remove existing bookings
    delete_reminder_bookings()
    
    reminderSchema = get_schema_path('reminder.json')
    plannerSchema = get_schema_path('libraryPlanner.json')
    data = get_schedule_from_cmdc_OSN(['101'], 10)
    
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_reminders'
    epstruct['method'] = ['post']
    epstruct['queryParameters'] = ["id", "bookingType"]
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

def teardown_module(module):
    print "\n< Reminder Booking & Planner > module level TEARDOWN ..."
    for i in reminder_ids:
        print "Delete id: " + str(i)
        response = call_ref_url('delete', make_reminder_url()+"/"+str(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)
    
    for i in booked_ids:
        print "Delete id: " + str(i)
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)


class TestReminderBooking:

    @pytest.mark.sanity
    def test_reminder_booking_success_code_and_schema_validation(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][2]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        # Validate the schema of the JSON response
        assert validate_json_draft4(reminderSchema, response.json())

    def test_reminder_booking_failure_schema_validation(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][1]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        # book an already existing record
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking failure
        assert response.status_code == 403

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("error.json"), response.json())

    @pytest.mark.sanity
    def test_reminder_bookingId_bookingType(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][8]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        assert response.json()[
            'id'] is not None, "ERROR: Booking ID is not created"

        # assert booking type is same as posted
        assert response.json()['bookingType'] == "event"

    def test_links_self_href(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][5]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        # assert eventBooking href is created
        assert response.json()['_links'][
            'self'] is not None, "ERROR: Event booking href is not available"

        expected_self_link = '/agg/library/reminders/' + \
            urllib.quote_plus(str(response.json()['id']))

        print "\nExpected self link: " + str(expected_self_link)

        assert response.json()['_links']['self']['href'] == expected_self_link

    def test_links_reminderEvent_href(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][6]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        # assert eventBooking href is created
        assert response.json()['_links'][
            'reminderEvent'] is not None, "ERROR: Event booking href is not available"

        # assert eventBooking href is created
        assert response.json()['_links'][
            'self'] is not None, "ERROR: Event booking href is not available"

        expected_reminder_link = '/contentInstances/' + \
            urllib.quote_plus(convertCMDCtoDVB(contentInstanceId))

        print "\nExpected self link: " + str(expected_reminder_link)

        assert response.json()['_links']['reminderEvent'][
            'href'] == expected_reminder_link

    @pytest.mark.sanity
    def test_reminderState_future_event(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][7]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        # assert record content state is available
        assert response.json()[
            'reminderState'] is not None, "ERROR: ReminderState is not available"
        assert response.json()["reminderState"] == 'booked'

    def notest_targetDevices_isAvailable(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][3]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        #assert targetDevices is available
        assert response.json()[
            'targetDevices'] is not None, "ERROR: targetDevices is not available"
        targetDevicesId = get_STB_deviceId()
        print "Expected Target Device ID: " + str(targetDevicesId)
        #assert response.json()['targetDevices'] == targetDevicesId
        assert targetDevicesId in response.json()['targetDevices']

    @pytest.mark.sanity
    def test_createdDate_isAvailable(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][9]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        # assert created datetime is not null
        assert response.json()[
            'created'] is not None, "ERROR: Created datetime is not available"

    @pytest.mark.sanity
    def test_lastModifiedDate_isAvailable(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][10]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        # assert modified datetime is not null
        assert response.json()[
            'lastModified'] is not None, "ERROR: Last modified datetime is not available"

    def test_reminder_booking_with_optional_parameters(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][11]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        target = []
        target.insert(0, get_STB_deviceId())

        print "Target of 0: "
        print target

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event",
            "targetDevices": target}

        response = call_ref_url('post',make_reminder_url(), body)
        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        assert response.json()[
            'targetDevices'] is not None, "ERROR: targetDevices is not available"

        assert target[0] in response.json()['targetDevices']


class TestReminderBookingFromPlanner:

    def test_after_post_planner_schemaValidation(self):
        contentInstanceId = data[data.keys()[0]][25]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        booking_response = call_ref_url('post',
            make_reminder_url(), body)

        filter_query = 'embed=eventBooking'

        planner_response = call_ref_url('get',
                                        make_planner_url())

        booking_object = get_contentObject_from_planner_list(
            booking_response.json()['id'],
            ref_planner_total_count(filter_query)['item_list'])

        print "Last booking id: " + str(booking_response.json()['id'])

        assert booking_response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(booking_response.json()['id'])

        assert validate_json_draft4(
            reminderSchema, booking_response.json())
        # Validate planner response time
        assert planner_response.status_code == 200

        assert booking_object['object_found']

        assert booking_response.json()['id'] == \
            booking_object['data']['booking']['id']

        assert booking_response.json()['bookingType'] == \
            booking_object['data']['booking']['bookingType']

#         assert booking_response.json()['reminderState'] == \
#                 booking_object['data']['booking']['reminderState']

        assert booking_response.json()['contentInstanceId'] == \
            booking_object['data']['booking']['contentInstanceId']

        assert booking_response.json()['title'] == \
            booking_object['data']['booking']['title']

        assert booking_response.json()['created'] == \
            booking_object['data']['booking']['created']

        assert booking_response.json()['lastModified'] == \
            booking_object['data']['booking']['lastModified']

        assert booking_response.json()['targetDevices'] == \
            booking_object['data']['booking']['targetDevices']

        assert booking_object['data']['booking']['_links'] is not None


class TestReminderBookingError:

    def test_to_check_error_code_400_and_message(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][12]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": "X" + myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "BAD_REQUEST"
        error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert error in response.json()['errors']

    def test_already_booked_error_code_403_and_message(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][13]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        reminder_ids.append(response.json()['id'])

        # book an already existing record
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking failure
        assert response.status_code == 403

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()[
            'id'] == "FORBIDDEN_REASON_RESOURCE_ALREADY_EXIST"

        error = "The event is already booked"
        assert error in response.json()['errors']

    def test_reminder_booking_ongoingEvent_error_403(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][0]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        print myFinalString

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 403

    def test_contentInstanceId_isMandatory_fields_for_booking_error_400(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][14]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

    def test_bookingType_isMandatory_fields_for_booking_error_400(self):
        # Generate the URL for event booking and get the response
        body = {
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

    def test_invalid_payload_syntax_error_400(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][15]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event" + ","}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 400

    def notest_reminder_conflisct_error_409(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][5]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 409

    def test_unsupported_put_request_on_reminderURL_error_405(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][16]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('put',make_reminder_url(),body)

        # asset post response of event booking
        assert response.status_code == 405

    def test_reminder_booking_with_empty_value_error_400(self):
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][17]
        myFinalString = convertCMDCtoDVB(contentInstanceId)
        target = []
        target.insert(0, get_STB_deviceId())
        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": ""}

        response = call_ref_url('post',make_reminder_url(), body)
        # asset post response of event booking
        assert response.status_code == 400

    def test_RecordtoRemind_Ongoing_NotAllowed(self):
        """
        Validate reminder booking of recording content
        response code should be 403
        """
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][0]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        booked_ids.append(response.json()['id'])

        # Book reminder of recording content
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 403

        # assert error Id
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()[
            'id'] == "FORBIDDEN_REASON_OPERATION_NOT_SUPPORTED"

        # assert error message
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The operation is not supported"
        assert error in response.json()['errors']

    def test_RecordtoRemind_Future_NotAllowed(self):
        """
        Validate reminder booking of recording content
        response code should be 403
        """
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][17]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        booked_ids.append(response.json()['id'])

        # Book reminder of recording content
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 403

        # assert error Id
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()[
            'id'] == "FORBIDDEN_REASON_RESOURCE_ALREADY_EXIST"

        # assert error message
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The event is already booked"
        assert error in response.json()['errors']

    def test_RemindtoRecord_Future_NotAllowed(self):
        """
        Validate reminder booking of recording content
        response code should be 403
        """
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][18]
        myFinalString = convertCMDCtoDVB(contentInstanceId)

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": myFinalString,
            "bookingType": "event"}
        response = call_ref_url('post',make_reminder_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        reminder_ids.append(response.json()['id'])

        # Book reminder of recording content
        response = call_ref_url('post',make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 403

        # assert error Id
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()[
            'id'] == "FORBIDDEN_REASON_RESOURCE_ALREADY_EXIST"

        # assert error message
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The event is already booked"
        assert error in response.json()['errors']
