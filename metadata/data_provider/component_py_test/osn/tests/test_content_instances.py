# from utils import *
# from content_utils import *
# from library_utils import *
# from channel_utils import *
import pytest
import json
import datetime
import time
import urllib
from operator import contains
from content_utils import get_schedule_from_cmdc,\
    get_contentInstance_resource_url
from osn_utils import get_schedule_from_cmdc_OSN, convertCMDCtoDVB    
from utils import call_ref_url, validate_json_draft4, get_schema_path,\
    make_base_url
from library_utils import make_planner_url, list_PVR_booking_ids_from_planner,\
    make_delete_url, make_booking_url, get_PDLs_duration,\
    make_booking_filter_url, delete_ongoing_future_bookings
from channel_utils import get_channel_info, ref_get_channels
from time import sleep
from playback_utils import make_playout_url
from device_utils import get_STB_deviceId
from conftest import elk_endpoint, series_serviceId
import os


def setup_module():
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is content instance module level setup ..."
    global booked_ids, data, planner_response, booking_ids,  \
        linear_channel_type_maping, linear_video_type_list, device_Id
    data = get_schedule_from_cmdc_OSN(['101'], 1)
    booked_ids = []
    device_Id = get_STB_deviceId()
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    # below array tobe removed once channelType in channel object is fixed
    linear_channel_type_maping = {
        1: 'mpeg2-SdDigitalTv',
        2: 'digitalRadio',
        3: 'teletext',
        4: 'mosaic',
        5: 'fmRadio',
        6: 'dataBroadcast',
        7: 'h264-SdDigitalTv',
        8: 'h264-HdDigitalTv',
        9: 'mhp',
        10: 'mpeg2-HdDigitalTv',
        11: 'h264-3dDigitalTv',
        12: 'hevc-UhdDigitalTv',
        13: 'broadcastDownload',
        14: 'interactive',
        15: 'recordableInteractive',
        16: 'vod'
    }

    linear_video_type_list = ["sd", "hd", "3d", "4k"]

    planner_response = call_ref_url("get", make_planner_url())
    booking_ids = list_PVR_booking_ids_from_planner(planner_response.json())
    
    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'contentInstances'
    epstruct['method'] = 'get'
#     epstruct['queryParameters'] = ['reminderBooking',
#                            'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\nThis is content instance module level teardown ..."
    for i in booked_ids:
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

class Test_Get_Linear_ContentInstances:
    """
    To validate the following scenarios
    1. contentInstance_schema
    2. contentInstance schema validation when booking is success
    3. error schema validation
    4. content instance response
    5. content instance response when booking is success
    6. error response 400 when bad syntax is requested
    7. error response 400 Id
    8. error response 400 message
    9. errorResponse404 when invalidContentInstanceId is requested
    10. error response 404 Id
    11. error response 404 message
    12. errorResponse405 when unsupported Put method is requested
    13. errorResponse405 when unsupported Post method is requested
    14. error response 405 Id
    15. error response 405 message
    16. Response validation for mandatory parameters
            a. content instance Id
            b. resource
            c. source
            d. self link for content instance id
            e. content type
            f. title
    17. Same contentInstanceID isAvailable inBookingSuccess
    18. schema data validation
    19. schema data validation when booking is success
    20. No Booking info when Event is Not Booked
    21. validate self href is in encoded format
    22. validate eventBooking href is in encoded format
    23. validtae plannerBooking href is in encoded format
    """

    @pytest.mark.sanity
    def test_to_check_contentInstance_schema(self):
        """
        Description: Validate get response schema of contentInstance
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("instance.json"),
            response.json())

    @pytest.mark.sanity
    def no_test_to_check_contentInstance_bookingSuccess_schema(self):
        """
        Description: Validate get response schema of contentInstance when successful booking is done for that Instance
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url("post", make_booking_url(), body)

        # assert post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("instance.json"), response.json())

    def no_test_to_check_error_schema(self):
        """
        Description: Validate error get response schema of contentInstance
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "put", get_contentInstance_resource_url(contentInstanceId))

        # assert error response 405
        assert response.status_code == 405

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("error.json"), response.json())

    def no_test_to_check_contentInstanceResponse(self):
        """
        Description: Validate get response of contentInstance
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][1]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

    def no_test_to_check_contentInstanceResponse_bookingSuccess(self):
        """
        Description: Validate get response of contentInstance when successful booking is done for that Instance
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url("post", make_booking_url(), body)

        # assert post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

    def no_test_to_check_errorResponse404_wrongURL(self):
        """
        Description: Validate 400 error response when bad syntax is passed
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get",
            make_base_url() +
            "/contentIns/" +
            contentInstanceId)

        # assert error response 400
        assert response.status_code == 404

    def no_test_to_check_errorResponse404_invalidContentInstanceId(self):
        """
        Description: Validate 404 error response when invalid content instance id is passed
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get",
            make_base_url() +
            "/contentInstances/XYZ" +
            contentInstanceId)

        # assert error response 404
        assert response.status_code == 404

    def no_test_to_check_errorID404(self):
        """
        Description: Validate 404 error ID when invalid content instance id is passed
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get",
            make_base_url() +
            "/contentInstances/XYZ" +
            contentInstanceId)

        # assert error response 404
        assert response.status_code == 404

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "RESOURCE_NOT_FOUND"

    def no_test_to_check_errorMessage404(self):
        """
        Description: Validate 404 error message when invalid content instance id is passed
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get",
            make_base_url() +
            "/contentInstances/XYZ" +
            contentInstanceId)

        # assert error response 404
        assert response.status_code == 404

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        expected_error = "The server has not found anything matching the Request-URI"
        assert expected_error in response.json()['errors']

    def no_test_to_check_errorResponse405_unsupportedMethodPut(self):
        """
        Description: Validate 405 error response when unsupported method is requested
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "put", get_contentInstance_resource_url(contentInstanceId))

        # assert error response 405
        assert response.status_code == 405

    def no_test_to_check_errorResponse405_unsupportedMethodPost(self):
        """
        Description: Validate 405 error response when unsupported method is requested
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "post", get_contentInstance_resource_url(contentInstanceId))

        # assert error response 405
        assert response.status_code == 405

    def no_test_to_check_errorID405(self):
        """
        Description: Validate 405 error id when unsupported method is requested
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "put", get_contentInstance_resource_url(contentInstanceId))

        # assert error response 405
        assert response.status_code == 405

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"

        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

    def no_test_to_check_errorMessage405(self):
        """
        Description: Validate 405 error message when unsupported method is requested
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "put", get_contentInstance_resource_url(contentInstanceId))

        # assert error response 405
        assert response.status_code == 405

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        expected_error = "The request method is not supported"
        assert expected_error in response.json()['errors']

    def no_test_to_check_contentInstanceId_isAvailable(self):
        """
        Description: Validate contentInstanceId is available in the get response
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        #assert ContentInstanceId is available
        assert response.json()[
            'id'] is not None, "ERROR: ContentInstanceId is not available"

        assert response.json()['id'] == contentInstanceId

    def no_test_to_check_contentInstanceResource_isAvailable(self):
        """
        Description: Validate contentInstanceResourse is available in the get response
        Note: here its constant "contentInstance"
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        #assert ContentInstanceResource is available
        assert response.json()[
            'resource'] is not None, "ERROR: ContentInstanceResource is not available"
        assert response.json()["resource"] == "contentInstance"

    def no_test_to_check_source_isAvailable(self):
        """
        Description: Validate source is available in the get response
        Note: here its "ltv"
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert ContentInstance source is available
        assert response.json()[
            'source'] is not None, "ERROR: ContentInstance source is not available"
        assert response.json()["source"] == "ltv"

    def no_test_to_check_contentInstanceSelfLink_isAvailable(self):
        """
        Description: Validate contentInstanceSelfLink is available in the get response
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert ContentInstance self link is available
        assert response.json()['_links'][
            'self'] is not None, "ERROR: ContentInstance self link is not available"

    def no_test_to_check_contentId_isAvailable(self):
        """
        Description: Validate contentId is available in the get response
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        #assert ContentId is available
        assert response.json()['content'][
            'id'] is not None, "ERROR: Content type is not available"
        assert response.json()['content']['id'] == contentInstanceId

    def no_test_to_check_contentResource_isAvailable(self):
        """
        Description: Validate content resource is available in the get response
        Note: here its "content"
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert Content resource is available
        assert response.json()['content'][
            'resource'] is not None, "ERROR: Content resource is not available"
        assert response.json()['content']['resource'] == "content"

    def no_test_to_check_contentType_isAvailable(self):
        """
        Description: Validate contentType is available in the get response
        Note: here its "standalone"
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        #assert ContentType is available
        assert response.json()['content'][
            'contentType'] is not None, "ERROR: Content type is not available"
        assert response.json()['content']['contentType'] == "standalone"

    def no_test_to_check_contentTitle_isAvailable(self):
        """
        Description: Validate contentType is available in the get response
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert Content title is available
        assert response.json()['content'][
            'title'] is not None, "ERROR: Content title is not available"

    def no_test_to_check_same_contentInstanceID_isAvailable_inBookingSuccess(
            self):
        """
        Description: Validate contentSelfLink is available in the get response
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][3]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url("post", make_booking_url(), body)

        # assert post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert content instance id
        assert response.json()['booking'][
            'contentInstanceId'] is not None, "ERROR: ContentInstanceId is not available"
        resContentInstanceId = response.json()['booking']['contentInstanceId']

        assert resContentInstanceId == contentInstanceId

    def no_test_to_check_schemaData_withoutBooking(self):
        """
        Description: Validate contentinstance response schema data when no booking is done
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][4]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert response.json()['id'] is not None
        assert response.json()['resource'] is not None
        assert response.json()['source'] is not None
        assert response.json()['_links']['self'] is not None
        assert response.json()['content']['id'] is not None
        assert response.json()['content']['resource'] is not None
        assert response.json()['content']['contentType'] is not None
        assert response.json()['content']['title'] is not None
        assert response.json()['content']['contentFlags'][
            0]['contentFlag'] is not None
        assert response.json()['content']['contentFlags'][
            0]['value'] is not None

    def no_test_to_check_schemaData_withBooking(self):
        """
        Description: Validate contentinstance response schema data for successful booking
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][4]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url("post", make_booking_url(), body)

        # assert post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert response.json()['id'] is not None
        assert response.json()['resource'] is not None
        assert response.json()['source'] is not None
        assert response.json()['_links']['self'] is not None
        assert response.json()['content']['id'] is not None
        assert response.json()['content']['resource'] is not None
        assert response.json()['content']['contentType'] is not None
        assert response.json()['content']['title'] is not None
        assert response.json()['content']['_links']['eventBooking'] is not None
        assert response.json()['content']['contentFlags'][
            0]['contentFlag'] is not None
        assert response.json()['content']['contentFlags'][
            0]['value'] is not None
        assert response.json()['booking']['id'] is not None
        assert response.json()['booking']['targetDevices'] is not None
        assert response.json()['booking']['created'] is not None
        assert response.json()['booking']['lastModified'] is not None
        assert response.json()['booking']['_links'][
            'plannerEvent'] is not None
        assert response.json()['booking']['_links'][
            'plannerEvent']['href'] == "/contentInstances/" + urllib.quote_plus(contentInstanceId)
        assert response.json()['booking']['_links'][
            'plannerEvent']['method'] == "GET"
        assert response.json()['booking']['_links'][
            'eventBooking'] is not None
        assert response.json()['booking']['_links'][
            'eventBooking']['href'] == "/agg/library/bookings/" + urllib.quote_plus(response.json()['booking'][
                'id'])
        assert response.json()['booking']['_links'][
            'eventBooking']['method'] == "GET"
        assert response.json()['booking']['bookingType'] is not None
        assert response.json()['booking']['recordingState'] is not None
        assert response.json()['booking']['recordingContentState'] is not None

    def no_test_to_check_noBookinginfo_whenEventisNotBooked(self):
        """
        Description: Validate no bookinginfo when no booking is done
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][5]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert 'booking' not in response.json()

    def no_test_to_check_self_href(self):
        """
        Description: Validate self href of linear contentInstance
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][5]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert self href is created
        assert response.json()['_links'][
            'self'] is not None, "ERROR: self href is not available"

        assert response.json()['_links'][
            'self']['href'] == "/contentInstances/" + urllib.quote_plus(contentInstanceId)

        assert response.json()['_links'][
            'self']['method'] == "GET"

    def no_test_to_check_channelObject_mandatoryParameters(self):
        """
        Description: Validate mandatory parameters in channel object
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][4]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert mandatory parameters against service DB
        assert response.json()['channel'][
            'id'] is not None, "ERROR: channel id is not available"
        channel_object = get_channel_info(
            response.json()["channel"]["id"])
        assert response.json()['channel']['id'] == channel_object['id']
        assert response.json()['channel']['name'] is not None
        assert response.json()['channel']['name'] == channel_object['name']
        assert response.json()['channel']['logicalChannelNumber'] is not None
        assert response.json()['channel']['logicalChannelNumber'] == channel_object[
            'logicalChannelNumber']
        assert response.json()['channel']['_links']['self'] is not None
        assert response.json()['channel']['_links']['self'][
            'href'] == '/channels/' + urllib.quote_plus(response.json()['channel']['id'])
        #assert response.json()["channel"]["_links"]["self"]["href"] == channel_obj["_links"]["self"]["href"]
        assert response.json()['channel']['_links']["self"]["method"] == channel_object[
            "_links"]["self"]["method"] == "GET"

    def no_test_to_check_channelObject_OptionalParameters(self):
        """
        Description: Validate optional parameters in channel object
        """
        # Get contentInstanceId from CMDC
        contentInstanceId = data[data.keys()[0]][4]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(contentInstanceId))
        # assert get response of contentInstance resource
        assert response.status_code == 200

        # validating optional parameters
        assert response.json()['channel'][
            'id'] is not None, "ERROR: channel id is not available"
        channel_object = get_channel_info(
            response.json()["channel"]["id"])
        #assert response.json()["channel"]["channelType"] == channel_object["type"]
        assert response.json()["channel"][
            "channelType"] in linear_channel_type_maping.values()

        assert response.json()["channel"][
            'videoFormat'] in linear_video_type_list
        #assert response.json()["channel"]["videoFormat"] == channel_object["videoFormat"]

        #assert response.json()["channel"]["genres"] == channel_object['']

    def no_test_isViewed_and_isLocked_current_event(self):
        filter_query = 'embed=eventBooking&sort=-title&bookingType=event'
        body = {
            "contentInstanceId": data[data.keys()[0]][0],
            "bookingType": "event"}
        booked_response = call_ref_url("post",
                                       make_booking_url(), body)

        assert booked_response.status_code == 201

        booked_ids.append(booked_response.json()['id'])

        response = call_ref_url(
            "get", get_contentInstance_resource_url(
                booked_response.json()['id']))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert response.json()['booking']['isViewed'] == 'false'

        # Wait for 50 sec to record
        sleep(50)

        stop_url = str(make_base_url() + str('/pps/households/1/catalog/') +
                       str(booked_response.json()['id']) +
                       str('/management'))

        response = call_ref_url("post", str(stop_url), data='stop')

        assert response.status_code == 200

        channels = ref_get_channels()
        sleep(2)
        body = {'id': str(booked_response.json()['id'])}

        response = call_ref_url("put", make_playout_url(device_Id),
                                body)
        # Sleep for 5 sec
        sleep(5)

        response = call_ref_url(
            "get", get_contentInstance_resource_url(
                booked_response.json()['id']))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert response.json()['booking']['isViewed'] == 'true'

        response = call_ref_url("put", make_playout_url(device_Id),
                                data=json.dumps({'id': channels[0]}))
        assert response.status_code == 200

        assert response.json()['booking']['isLocked'] == False

        # Sleep for 3 sec
        sleep(3)
        lock_url = str(make_base_url()) + str('/pps/households/1/catalog/') + \
            str(booked_response.json()['id']) + str('/lock')
        response = call_ref_url("put", lock_url, data=json.dumps(
            {"lock": unicode("true", "utf-8")}))

        assert response.status_code == 200

        # Sleep for 3 sec
        sleep(3)
        response = call_ref_url(
            "get", get_contentInstance_resource_url(
                booked_response.json()['id']))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert response.json()['booking']['isLocked']

#         sleep(2)
#         response = call_ref_url("put", lock_url,data=json.dumps({"lock" : "false"}))
#
#         assert response.status_code == 200


class Test_Get_PVR_ContentInstances:
    """
    To validate the following scenarios
    1. contentInstance_schema
    2. error schema validation
    3. response validation
    4. validate wrong URL error response 404
    5. validate prefix XYZ error response 404
    6. validate suffix XYZ error response 404
    7. validate invalid PVR Content instance id error response 404
    8. validate invalid method put error response 405
    9. validate invalid method post error response 405
    10. validate mandatory response parameters
    11. validate response contains same content instance id
    12. validate recording state and record content state for ongoing record
    13. validate recording state and record content state for scheduled record
    14. validate recorded contentInstanceId response
    15. validate self href is in encoded format
    16. validate eventBooking href is in encoded format
    17. validate plannerBooking href is in encoded format
    18. validate contentId is same as dvb ContentInstanceId which is booked
    """
#     planner_response = call_ref_url("get", make_planner_url())
#     assert planner_response.status_code == 200
#
#     booking_ids = list_booking_ids_from_planner(planner_response.json())

    @pytest.mark.sanity
    def test_to_check_pvrContentInstance_schema(self):
        """
        Description: Validate get response schema of PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("instance.json"),
            response.json())

    def test_to_check_error_schema(self):
        """
        Description: Validate error get response schema of PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "put", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert error response 405
        assert response.status_code == 405

        # Validate the schema of the JSON response
        assert validate_json_draft4(
            get_schema_path("error.json"), response.json())

    def test_to_validate_pvrContentInstance_response(self):
        """
        Description: Validate get response of PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

    def test_to_validate_wrongURL_errorResponse(self):
        """
        Description: Validate bad syntax error response of PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", make_base_url() + "/contentInstan/" + PVR_contentInstanceId)

        # assert get response of contentInstance resource
        assert response.status_code == 404

    def test_to_validate_prefixXYZ_errorResponse_ID_message(self):
        """
        Description: Validate error response of prefixed XYZ PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(
                "XYZ" + PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 404

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "RESOURCE_NOT_FOUND"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        expected_error = "The server has not found anything matching the Request-URI"
        assert expected_error in response.json()['errors']

    def test_to_validate_suffixXYZ_errorResponse_ID_message(self):
        """
        Description: Validate error response of suffixed XYZ PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(
                PVR_contentInstanceId + "XYZ"))

        # assert get response of contentInstance resource
        assert response.status_code == 404

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "RESOURCE_NOT_FOUND"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        expected_error = "The server has not found anything matching the Request-URI"
        assert expected_error in response.json()['errors']

    def test_to_validate_invalidPVRContentInstanceId_errorResponse_ID_message(
            self):
        """
        Description: Validate error response of invalid PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(
                PVR_contentInstanceId + "0"))

        # assert get response of contentInstance resource
        assert response.status_code == 404

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "RESOURCE_NOT_FOUND"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        expected_error = "The server has not found anything matching the Request-URI"
        assert expected_error in response.json()['errors']

    def test_to_validate_invalidMethodPUT_errorResponse_ID_message(self):
        """
        Description: Validate error response for invalid method put PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "put", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert error response 405
        assert response.status_code == 405

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        expected_error = "The request method is not supported"
        assert expected_error in response.json()['errors']

    def test_to_validate_invalidMethodPOST_errorResponse_ID_message(self):
        """
        Description: Validate error response for invalid method post PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "post", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert error response 405
        assert response.status_code == 405

        # assert error ID is created
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

        # assert error message is created
        assert response.json()[
            'errors'] is not None, "ERROR: Error message is not available"
        expected_error = "The request method is not supported"
        assert expected_error in response.json()['errors']

    def test_to_validate_mandatoryResponseParameters(self):
        """
        Description: Validate mandatory response parameters of PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert mandatory response parameters
        assert response.json()['id'] is not None
        assert response.json()['resource'] is not None
        assert response.json()['resource'] == "contentInstance"
        assert response.json()['source'] is not None
        assert response.json()['source'] == "pvr"
        assert response.json()['_links']['self']is not None
        assert response.json()['content']['id'] is not None
        assert response.json()['content']['resource'] is not None
        assert response.json()['content']['resource'] == "content"
        assert response.json()['content']['contentType'] is not None
        assert response.json()['content']['contentType'] == "standalone"
        assert response.json()['content']['title'] is not None
        assert response.json()['booking']['id'] is not None
        assert response.json()['booking']['targetDevices'] is not None
        assert response.json()['booking']['created'] is not None
        assert response.json()['booking']['lastModified'] is not None
        assert response.json()['booking']['_links'][
            'plannerEvent'] is not None
        assert response.json()['booking']['_links'][
            'eventBooking'] is not None
        assert response.json()['booking']['bookingType'] is not None
        assert response.json()['booking']['recordingState'] is not None
        assert response.json()['booking']['recordingContentState'] is not None

    def test_to_validate_sameContentInstanceId_inResponse(self):
        """
        Description: Validate mandatory response parameters of PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert response.json()['booking']['id'] is not None
        assert response.json()['id'] == response.json()['booking'][
            'id'] == PVR_contentInstanceId

    def test_to_validate_recordOngoing_contentInstanceId_response(self):
        """
        Description: Validate recordingState and recordingContentState for ongoing record
        recordingState = inProgress
        recordingContentState = partial
        """
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][0]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url("post", make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        PVR_contentInstanceId = response.json()['id']

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        time.sleep(5)
        print response.json()['booking']['recordingState']
        assert response.json()['booking']['recordingState'] == "inProgress"

    def test_to_validate_scheduledRecord_contentInstanceId_response(self):
        """
        Description: Validate recordingState and recordingContentState for scheduled record
        recordingState = notStarted
        recordingContentState = empty
        """
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][6]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url("post", make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        PVR_contentInstanceId = response.json()['id']

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert response.json()['booking']['recordingState'] == "notStarted"
        assert response.json()['booking']['recordingContentState'] == "empty"

    def test_to_validate_recorded_contentInstanceId_response(self):
        """
        Description: Validate recordingState and recordingContentState for recorded
        recordingState = ended
        recordingContentState = complete
        """
        response = call_ref_url(
            "get",
            make_planner_url() +
            "?recordingState=ended")

        PVR_contentInstanceId = response.json()['content'][0]['id']

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert response.json()['booking']['recordingState'] == "ended"

    def test_to_check_self_href(self):
        """
        Description: Validate self href of PVR contentInstance
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert eventBooking href is created
        assert response.json()['_links'][
            'self'] is not None, "ERROR: Event booking href is not available"

        assert response.json()['_links'][
            'self']['href'] == "/contentInstances/" + urllib.quote_plus(PVR_contentInstanceId)

        assert response.json()['_links'][
            'self']['method'] == "GET"

    def test_to_check_eventBooking_href(self):
        """
        Description: Validate event booking href of PVR content
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert event booking href is created
        assert response.json()['booking']['_links'][
            'eventBooking'] is not None, "ERROR: event booking href is not available"

        assert response.json()['booking']['_links'][
            'eventBooking']['href'] == "/agg/library/bookings/" + urllib.quote_plus(response.json()['booking'][
                'id'])

        assert response.json()['booking']['_links'][
            'eventBooking']['method'] == "GET"

    def test_to_check_plannerBooking_href(self):
        """
        Description: Validate planner booking href of PVR content
        """
        # Get PVR booking id
        assert len(booking_ids) > 0
        PVR_contentInstanceId = booking_ids[0]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        # assert planner booking href is created
        assert response.json()['booking']['_links'][
            'plannerEvent'] is not None, "ERROR: planner booking href is not available"

        assert response.json()['booking']['_links'][
            'plannerEvent']['href'] == "/contentInstances/" + urllib.quote_plus(response.json()['booking']['contentInstanceId'])

        assert response.json()['booking']['_links'][
            'plannerEvent']['method'] == "GET"

    def test_to_validate_contentId_is_same_as_dvbContentInstanceId_booked(
            self):
        """
        Description: Validate recordingState and recordingContentState for scheduled record
        recordingState = notStarted
        recordingContentState = empty
        """
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][7]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url("post", make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_ids.append(response.json()['id'])

        PVR_contentInstanceId = response.json()['id']

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PVR_contentInstanceId))

        # assert get response of contentInstance resource
        assert response.status_code == 200

        assert contentInstanceId == response.json()['content']['id']


class Test_Get_PVR_ContentInstances_Channel:

    def setup_class(self):
        """
        setup any state specific to the execution of the given class.
        """
        print "\n\nThis is content instance channel class level setup ..."
        global pvr_booked_ids, resp_data, booked_content_instance_id, channel_type_maping, video_type_list

        resp_data = get_schedule_from_cmdc_OSN(['dvb://ac.1.3'], 1)

        # below array tobe removed once channelType in channel object is fixed
        channel_type_maping = {
            1: 'mpeg2-SdDigitalTv',
            2: 'digitalRadio',
            3: 'teletext',
            4: 'mosaic',
            5: 'fmRadio',
            6: 'dataBroadcast',
            7: 'h264-SdDigitalTv',
            8: 'h264-HdDigitalTv',
            9: 'mhp',
            10: 'mpeg2-HdDigitalTv',
            11: 'h264-3dDigitalTv',
            12: 'hevc-UhdDigitalTv',
            13: 'broadcastDownload',
            14: 'interactive',
            15: 'recordableInteractive',
            16: 'vod'
        }

        video_type_list = ["sd", "hd", "3d", "4k"]
        contentInstanceId = resp_data[resp_data.keys()[0]][1]

        # payload for event booking
        body = {"contentInstanceId": contentInstanceId,
                "bookingType": "event"}

        response = call_ref_url("post", make_booking_url(), body)
        # asset post response of event booking
        assert response.status_code == 201
        booked_content_instance_id = response.json()["id"]

        # capture id for teardown operation
        pvr_booked_ids = booked_content_instance_id

        planner_response = call_ref_url("get", make_planner_url())

    def teardown_class(self):
        """ teardown any state that was previously setup with a setup_module
        method.
        """
        print "\n\nThis is content instance channel class level teardown ..."
        response = call_ref_url('delete', make_delete_url(pvr_booked_ids))

    """
    To validate the following scenarios
    1. validate channel object and mandatory parameters
    2. validate channel object self links
    3. validate channel object optional data
    """

    def test_to_validate_mandatory_parameters_in_PVR_CI_channel_object(self):
        """
        Description: Validate channel object and mandatory parameters inside channel object
        self links = which should point to same service
        id = dvb triplet (dvb://onid.tsid.sid)
        logicalchannelnumber = LCN
        """

        # Generate the content instance URL and get the response
        ci_response = call_ref_url(
            "get", get_contentInstance_resource_url(booked_content_instance_id))
        assert ci_response.status_code == 200
        assert booked_content_instance_id == ci_response.json()["id"]

        # validating mandatory parameters
        service_obj = get_channel_info(ci_response.json()["channel"]["id"])
        assert service_obj["id"] == ci_response.json()["channel"]["id"]
        assert service_obj["name"] == ci_response.json()["channel"]["name"]
        assert service_obj["logicalChannelNumber"] == ci_response.json()["channel"][
            "logicalChannelNumber"]

    def test_to_validate_links_in_PVR_CI_channel_object(self):
        """
        Description: Validate links in channel object
        """
        # Generate the content instance URL and get the response
        ci_response = call_ref_url(
            "get", get_contentInstance_resource_url(booked_content_instance_id))
        assert ci_response.status_code == 200
        assert booked_content_instance_id == ci_response.json()["id"]

        # validating self links
        service_obj = get_channel_info(ci_response.json()["channel"]["id"])
        # assert ContentInstance self link is available
        assert service_obj["_links"][
            "self"] is not None, "ERROR: channel self link is not available"
        # below line should be uncommented once encode link is fixed in channels api
        #assert service_obj["_links"]["self"]["href"] == ci_response.json()["channel"]["_links"]["self"]["href"]
        ci_response.json()["channel"]["_links"]["self"][
            "href"] == "/channels/" + urllib.quote_plus(ci_response.json()["channel"]["id"])
        assert ci_response.json()["channel"]["_links"][
            "self"]["method"] == "GET"

    def test_to_validate_optional_parameters_in_PVR_CI_channel_object(self):
        """
        Description: Validate optional parameters in channel object
        """
        # Generate the content instance URL and get the response
        ci_response = call_ref_url(
            "get", get_contentInstance_resource_url(booked_content_instance_id))
        assert ci_response.status_code == 200
        assert booked_content_instance_id == ci_response.json()["id"]

        # validating optional parameters
        service_obj = get_channel_info(ci_response.json()["channel"]["id"])
        # below lines should be uncommented once channel object channelType is fixed
        #assert service_obj["channelType"] == ci_response.json()["channel"]["channelType"]
        #assert service_obj["videoFormat"] == ci_response.json()["channel"]["videoFormat"]
        assert ci_response.json()["channel"][
            "channelType"] in channel_type_maping.values()
        assert ci_response.json()["channel"]['videoFormat'] in video_type_list

        assert ci_response.json()["channel"][
            "genres"] is not None, "ERROR: genres not available in channel"

    @pytest.mark.PDL
    def test_to_validate_PDL_event_PVR_CI_channel_object(self):
        """
        Description: Validate optional parameters in channel object
        """
        # calling this API by consider CI set up as it already have downloaded
        # contents
        pdl_items_from_planner = get_PDLs_duration("0:0:1")
        ci_response = call_ref_url(
            "get", get_contentInstance_resource_url(
                pdl_items_from_planner[0]["uri"]))
        assert ci_response.status_code == 200
        assert "channel" not in ci_response.json()


@pytest.mark.PDL
class Test_pdl_contentInstance:

    def setup_class(module):
        """ setup any state specific to the execution of the given class."""
        print "\n\nThis is class level setup ..."
        global booked_id, data, series_data, planner_PDL_listing, body

        data = get_schedule_from_cmdc_OSN(['dvb://ac.1.1'], 12)
        series_data = get_schedule_from_cmdc_OSN([series_serviceId], 1)

        body = {
            "contentId": "programid://797946~programid://797946",
            "contentInstanceDelivery": {
                "uri": "http://10.225.86.166/content/newco/MOVIE/newco-NEWC0300000000007420-201503141024210000.nff",
                "physicalContentId": "newco-NEWC0300000000007420-201503141024210000.nff",
                "keyfileUrl": "http://10.225.86.166/content/newco/oecm//0005/newco-NEWC0300000000007420-201503141024210000.nff_000008005_05896.oecm",
                "fileSize": 32416889
            },
            "content": {
                "title": "Alladin",
                "duration": 6899999,
                "synopsis": " A movie with a banal Disney plot."
            }
        }
        PDL_download_url = make_base_url() + str("/pps/households/123/pdl")

        response = call_ref_url("post",
                                PDL_download_url, json.dumps(body))
        assert response.status_code == 201

        planner_PDL_listing = make_booking_filter_url(
            "embed=eventBooking&bookingType=vod")

    def teardown_class(module):
        """ teardown any state that was previously setup with a setup_class
        method.
        Deleting downloaded PDLs
        """
        print "\n\nThis is class level teardown ..."
        # single event deletion
        response = call_ref_url('delete', make_delete_url(booked_id))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(booked_id)

        # PDL deletion
        response = call_ref_url("get", planner_PDL_listing)
        assert response.status_code == 200
        for obj in response.json()['content']:
            if obj["booking"]["title"] == body['content']['title']:
                response = call_ref_url("delete",
                                        make_booking_url() + "/" + str(obj["booking"]["id"]))
                assert response.status_code == 200
                print "PDL content deleted"

    def test_to_check_instanceID_of_PDL_content(self):
        response = call_ref_url("get", planner_PDL_listing)
        assert response.status_code == 200

        for i in range(response.json()['total']):
            if response.json()['content'][i]['content']['title'] == body['content']['title']:
                assert response.json()['content'][i]['content'][
                    'id'] in body['contentId']
                assert response.json()['content'][i]['booking'][
                    'contentInstanceId'] in body['contentId']

    def test_to_check_instanceID_of_PDL_contentInstanceID(self):
        response = call_ref_url("get", planner_PDL_listing)
        assert response.status_code == 200

        for obj in response.json()['content']:
            if obj["booking"]["title"] == body['content']['title']:
                PDL_bookingId = obj["booking"]["id"]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PDL_bookingId))

        assert response.json()['content']['id'] == response.json()['booking'][
            'contentInstanceId'] in body['contentId']

    def test_to_validate_mandatoryResponseParameters_PDL_content(self):
        response = call_ref_url("get", planner_PDL_listing)
        assert response.status_code == 200

        for obj in response.json()['content']:
            if obj["booking"]["title"] == body['content']['title']:
                PDL_bookingId = obj["booking"]["id"]

        # Generate the content instance URL and get the response
        response = call_ref_url(
            "get", get_contentInstance_resource_url(PDL_bookingId))

        # assert mandatory response parameters
        assert response.json()['id'] is not None
        assert response.json()['resource'] is not None
        assert response.json()['resource'] == "contentInstance"
        assert response.json()['source'] is not None
        assert response.json()['source'] == "vod"
        assert response.json()['_links']['self']is not None
        assert response.json()['content']['id'] is not None
        assert response.json()['content']['resource'] is not None
        assert response.json()['content']['resource'] == "content"
        assert response.json()['content']['contentType'] is not None
        assert response.json()['content']['contentType'] == "standalone"
        assert response.json()['content']['title'] is not None
        assert response.json()['booking']['id'] is not None
        assert response.json()['booking']['targetDevices'] is not None
        assert response.json()['booking']['created'] is not None
        assert response.json()['booking']['lastModified'] is not None
        assert response.json()['booking']['_links'][
            'plannerEvent'] is not None
        assert response.json()['booking']['_links'][
            'eventBooking'] is not None
        assert response.json()['booking']['bookingType'] is not None

    def no_test_to_check_instanceID_of_series_content(self):
        series_contentInstanceId = series_data[series_data.keys()[0]][1]

        # Generate the URL for season event booking and get the response
        body = {
            "contentInstanceId": series_contentInstanceId,
            "bookingType": "season"}
        response = call_ref_url("post", make_booking_url(), body)

        # asset post response of season event booking
        assert response.status_code == 201
        series_booked_id = response.json()['id']
        response = call_ref_url(
            "get", make_planner_url() + str("?bookingType=season"))
        assert response.status_code == 200
        count = filter(lambda x: response.json()['content'][x][
                       'id'] == booked_id, response.json()['content'])

        # assert series recorded content instance id is present in planner
        # response
        assert response.json()['content'][count]['content'][
            'id'] == series_contentInstanceId

    def test_to_check_instanceID_of_single_event(self):
        global booked_id
        # get content instance id for booking
        contentInstanceId = data[data.keys()[0]][2]

        # Generate the URL for event booking and get the response
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        response = call_ref_url("post", make_booking_url(), body)

        # asset post response of event booking
        assert response.status_code == 201

        # capture id for teardown operation
        booked_id = response.json()['id']

        response = call_ref_url("get", make_planner_url(
        ) + str("?limit=200&embed=eventBooking"))
        assert response.status_code == 200

        for i in range(response.json()['total']):
            if response.json()['content'][i]['id'] == booked_id:
                assert response.json()['content'][i]['content'][
                    'id'] == contentInstanceId
                assert response.json()['content'][i]['booking'][
                    'contentInstanceId'] == contentInstanceId
