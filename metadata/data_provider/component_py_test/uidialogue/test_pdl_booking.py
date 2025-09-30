import requests
from utils import *
import json
import time
import datetime
from conftest import opts as config
from conftest import file_dir as test_home
from conftest import ref_version

def setup_module(module):
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is pdl booking module level setup ..."
    global planner_PDL_listing, ongoing_pdl_response, queued_pdl_response, pdl_progId, planner_response, booked_ids

    booked_ids=[]
    pdl_progId = ["programid://19359753", "programid://19359769", "programid://19359768"]
    
    body = {
            "contentInstanceId": pdl_progId[0],
            "bookingType": "vod"}
    
    ongoing_pdl_response = call_ref_url('post', make_booking_url(), body)
    assert ongoing_pdl_response.status_code == 201
    print "Booking successful"
    booked_ids.append(ongoing_pdl_response.json()['id'])
    time.sleep(1)
    
    body = {
            "contentInstanceId": pdl_progId[1],
            "bookingType": "vod",
            "targetDevices": get_STB_deviceId(),
            "conflictDetectOption": "none"
    }
    queued_pdl_response = call_ref_url('post', make_booking_url(), body)
    assert queued_pdl_response.status_code == 201
    booked_ids.append(queued_pdl_response.json()['id'])
    time.sleep(1)
    
    planner_response = requests.get(make_booking_filter_url("embed=eventBooking&bookingType=vod&sort=-date"))
    assert planner_response.status_code == 200

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    Deleting downloaded PDLs
    """
    print "\n\nThis is module level teardown ..."
    
    for i in booked_ids:
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

class Test_PDL_Booking:
    """
    This class is to validate the below scenarios
    1. Schema validation on successful pdl booking
    2. Schame validation for failed pdl booking
    3. PDL success response status code
    4. PDL booking with optional parameters status code
    5. To check mandatory parameters in response for ongoing download content 
    6. To check mandatory parameters in response for queued download content
    7. To check error response, id, message for invalid payload syntax
    8. To check error response, id, message for invalid payload
    9. To check error response, id, message for invalid method put
    10. To check error response when trying to book already downloaded content
    11. To check booked program id is present in booking response
    12. To check content instance id is mandatory to book pdl content
    13. To check booking type is mandatory to book pdl content
    14. To check created booking id is present in planner for vod content
    15. To check booking type is present in planner for vod content
    16. To check title is present in planner for vod content
    17. To check duration is present in planner for vod content
    """
    def test_pdlBooking_success_schemaValidation(self):
        """
        Validate the response schema of successful pdl booking
        """
        # Validate the schema of ongoing pdl download response
        assert validate_json_draft4(
            get_schema_path("booking.json"), ongoing_pdl_response.json())
        
        # Validate the schema of queued pdl download response
        assert validate_json_draft4(
            get_schema_path("booking.json"), queued_pdl_response.json())
        
    def test_booking_failure_schemaValidation(self):
        """
        Validate the response schema for pdl booking failure
        """
        body = {
            "contentInstanceId": pdl_progId[1],
            "bookingType": "vod"}
        # book an already downloaded PDL content
        response = call_ref_url('post', make_booking_url(), body)

        # asset post response of download error
        assert response.status_code == 403

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("error.json"), response.json())
        
    def test_pdlDownload_success(self):
        """
        Validate the response of successful pdl download
        """
        assert ongoing_pdl_response.status_code == 201
    
    def test_pdlBooking_with_optionalParameters(self):
        """
        Validate the response of successful pdl download with optional parameters in post query
        """
        assert queued_pdl_response.status_code == 201

    def test_to_check_mandatoryFieldsPresence_in_ongoingDownloadResponse(self):
        """
        Validate all mandatory parameters are present in pdl response
        check for the downloadedContentState = partial
                      downloadState = inProgress for ongoing pdl download
        """
        assert ongoing_pdl_response.json()[
            'id'] is not None, "ERROR: Booking ID is not created"
        assert ongoing_pdl_response.json()[
            'bookingType'] is not None, "ERROR: Booking type is not available"
        assert ongoing_pdl_response.json()['bookingType'] == "vod"
        assert ongoing_pdl_response.json()[
            'downloadedContentState'] is not None, "ERROR: downloadedContentState is not available"
        assert ongoing_pdl_response.json()["downloadedContentState"] == 'partial'
        assert ongoing_pdl_response.json()['downloadState'] == "inProgress"
        
        assert ongoing_pdl_response.json()[
            'targetDevices'] is not None, "ERROR: targetDevices is not available"
        targetDevicesId = get_STB_deviceId()
        assert targetDevicesId in ongoing_pdl_response.json()['targetDevices']
        
        assert ongoing_pdl_response.json()[
            'created'] is not None, "ERROR: Created datetime is not available"
            
        assert ongoing_pdl_response.json()[
            'lastModified'] is not None, "ERROR: Last modified datetime is not available"
        
        assert ongoing_pdl_response.json()['_links'][
            'plannerEvent'] is not None, "ERROR: Planner event href is not available"
        assert ongoing_pdl_response.json()['_links'][
            'plannerEvent']['href'] == "/contentInstances/" + urllib.quote_plus(pdl_progId[0])
        assert ongoing_pdl_response.json()['_links'][
            'plannerEvent']['method'] == "GET"
            
        assert ongoing_pdl_response.json()['_links'][
            'eventBooking'] is not None, "ERROR: Event booking href is not available"
        assert ongoing_pdl_response.json()['_links'][
            'eventBooking']['href'] == "/agg/library/bookings/" + urllib.quote_plus(ongoing_pdl_response.json()['id'])
        assert ongoing_pdl_response.json()['_links'][
            'plannerEvent']['method'] == "GET"
    
    def test_to_check_mandatoryFieldsPresence_in_scheduledDownloadResponse(self):
        """
        Validate all mandatory parameters are present in pdl response
        check for the downloadedContentState = empty
                      downloadState = notStarted for queued pdl download
        """
        assert queued_pdl_response.json()[
            'id'] is not None, "ERROR: Booking ID is not created"
        assert queued_pdl_response.json()[
            'bookingType'] is not None, "ERROR: Booking type is not available"
        assert queued_pdl_response.json()['bookingType'] == "vod"
        assert queued_pdl_response.json()[
            'downloadedContentState'] is not None, "ERROR: downloadedContentState is not available"
        assert queued_pdl_response.json()["downloadedContentState"] == 'empty'
        assert queued_pdl_response.json()['downloadState'] == "notStarted"
        
        assert queued_pdl_response.json()[
            'targetDevices'] is not None, "ERROR: targetDevices is not available"
        targetDevicesId = get_STB_deviceId()
        assert targetDevicesId in queued_pdl_response.json()['targetDevices']
        
        assert queued_pdl_response.json()[
            'created'] is not None, "ERROR: Created datetime is not available"
            
        assert queued_pdl_response.json()[
            'lastModified'] is not None, "ERROR: Last modified datetime is not available"
        
        assert queued_pdl_response.json()['_links'][
            'plannerEvent'] is not None, "ERROR: Planner event href is not available"
        assert queued_pdl_response.json()['_links'][
            'plannerEvent']['href'] == "/contentInstances/" + urllib.quote_plus(pdl_progId[1])
        assert queued_pdl_response.json()['_links'][
            'plannerEvent']['method'] == "GET"
            
        assert queued_pdl_response.json()['_links'][
            'eventBooking'] is not None, "ERROR: Event booking href is not available"
        assert queued_pdl_response.json()['_links'][
            'eventBooking']['href'] == "/agg/library/bookings/" + urllib.quote_plus(queued_pdl_response.json()['id'])
        assert queued_pdl_response.json()['_links'][
            'plannerEvent']['method'] == "GET"
               
    def test_to_check_pdlDownload_with_invalid_payload_syntax(self):
        """
        Validate error status code, id, message when invalid payload syntax is used for posting pdl booking 
        """
        body = {
            "contentInstanceId": pdl_progId[2],
            "bookingType": "vod" + ","}
        response = call_ref_url('post', make_booking_url(), body)
        
        # asset post response of event booking
        assert response.status_code == 400
        
        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "BAD_REQUEST"
        
        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert error in response.json()['errors']
        
    def test_to_check_pdlDownload_with_invalid_payload(self):
        """
        Validate error status code, id, message when invalid payload is used for posting pdl booking 
        """
        body = {
            "contentInstanceId": "X" + pdl_progId[2],
            "bookingType": "vod"}
        response = call_ref_url('post', make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 400
        
        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "BAD_REQUEST"
        
        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert error in response.json()['errors']
        
    def test_to_check_invalid_method_PUT(self):
        """
        Validate error status code, id, message when booking done with invalid method put
        """
        body = {
            "contentInstanceId": pdl_progId[2],
            "bookingType": "vod"}
        # Get the response for pdl booking with invalid method
        response = requests.put(make_booking_url(), body)

        # assert response of pdl booking
        assert response.status_code == 405
        
        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"
        
        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The request method is not supported"
        assert error in response.json()['errors']
        
    def test_to_check_forbidden_reason_for_already_downloaded_content(self):
        """
        Validate error status code, id, message when booking already downloaded content
        """ 
        body = {
            "contentInstanceId": pdl_progId[1],
            "bookingType": "vod"}
        # Get response of pdl booking of already downloaded content
        response = call_ref_url('post', make_booking_url(), body)
        
        # assert pdl booking status code
        assert response.status_code == 403
        
        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "FORBIDDEN_REASON_RESOURCE_ALREADY_EXIST"
        
        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The event is already booked"
        assert error in response.json()['errors']
        
    def test_to_check_programID_is_availableInResponse(self):
        """
        Validate same program id is available in response
        """
        ongoing_pdl_response.json()['programid'] is not None, "ERROR: ProgramID is not available in response."
        ongoing_pdl_response.json()['programid'] == pdl_progId[0]
        
        queued_pdl_response.json()['programid'] is not None, "ERROR: ProgramID is not available in response."
        queued_pdl_response.json()['programid'] == pdl_progId[1]
        
    def test_to_check_contentInstanceId_isMandatory_fields_for_pdl_booking(self):
        """
        Validate content instance id is mandatory field for pdl booking
        """
        body = {
                "bookingType": "vod"
        }
        # Get the response for pdl booking with no content instance
        response = call_ref_url('post', make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 400

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "BAD_REQUEST"
        
        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert error in response.json()['errors']
        
    def test_to_check_bookingType_isMandatory_fields_for_pdl_booking(self):
        """
        Validate booking type id is mandatory field for pdl booking
        """
        body = {
                "contentInstanceId": contentInstanceId
                }
        # Get the response for pdl booking with no content instance
        response = call_ref_url('post', make_booking_url(),body)

        # asset post response of event booking
        assert response.status_code == 400
        
        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "BAD_REQUEST"
        
        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        error = "The server is unable to process this request because a required parameter is either missing or malformed"
        assert error in response.json()['errors']
        
    def test_to_check_sameBookingIdIsPresentInPlanner(self):
        """
        Validate response booking id is present in planner
        """
        assert ongoing_pdl_response.json()['id'] is not None, "ERROR: Booking ID is not created"            
        #assert booking id is available in planner
        assert planner_response.json()['content'][0]['id'] == ongoing_pdl_response.json()['id']
            
    def test_to_check_bookingTypeIsPresentInPlanner(self):
        """
        Validate response booking type is present in planner
        """            
        #assert booking type is available in planner
        assert planner_response.json()['content'][0]['booking']['bookingType'] == ongoing_pdl_response.json()['bookingType']
         
    def test_to_check_title_isAvailableInPlanner(self):
        """
        Validate title is present in planner
        """
        assert planner_response.json()['content'][0]['content']['title'] is not None, "ERROR: Title is not available"
            
    def test_to_check_durationIsPresentInPlanner(self):
        """
        Validate duration is present in planner
        """
        assert planner_response.json()['content'][0]['content']['duration'] is not None, "ERROR: Duration is not available"