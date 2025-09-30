import pytest
from conftest import file_dir as test_home
from conftest import ref_version
import json
import datetime
import urllib
from utils import get_schema_path, call_ref_url, validate_json_draft4,\
    make_base_url
from content_utils import get_schedule_from_cmdc
from library_utils import make_booking_url, ref_planner_total_count,\
    make_delete_url, make_planner_url, delete_ongoing_future_bookings
from device_utils import get_STB_deviceId
from conftest import elk_endpoint
import os


__author__ = 'ssuansia'

# setup and teardown fixtures

def setup_module(module):
    print "\n\n< Planner Schema & Error > module level SETUP ..."

    global booked_ids,plannerSchema, data, total_report,total_report_with_filter
    
    # remove existing bookings
    delete_ongoing_future_bookings()

    booked_ids = []
    plannerSchema = get_schema_path('libraryPlanner.json')
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 2)
    
    for service in data.keys():    
        for content in data[service]:
            body = {
                "contentInstanceId": content,
                "bookingType": "event"}
            response = call_ref_url('post',make_booking_url(), body)
            if (response.status_code == 201):
                print "INFO: booking success: " + str(response.json()['id'])
                booked_ids.append(response.json()['id'])
            else:
                print "ERROR: unable to book id: " + str(content)
                print response.json()['errors']
#             sleep(1)
    total_report = ref_planner_total_count()
    total_report_with_filter = ref_planner_total_count('embed=eventBooking&bookingType=event')
    
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = ['get']
    epstruct['queryParameters'] = []
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)
    
def teardown_module(module):
    print "\n\n< Planner Pagination > module level TEARDOWN ..."
    for i in booked_ids:
        print "Delete id: " + str(i)            
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

@pytest.mark.sanity
@pytest.mark.planner
class TestPlannerBasic:
    
    def test_response_code_and_schema_validation(self):
        planner_response = call_ref_url("get", make_planner_url())
        assert planner_response.status_code == 200
        assert validate_json_draft4(plannerSchema,
                                    planner_response.json())

    def test_planner_total_count(self):
        assert total_report['cout_match']

    def test_title_not_null(self):
        assert all(i["content"]["title"] is not None for i in
                   total_report['item_list'])
        
    def test_id_not_null(self):
        assert all(i["id"] is not None for i in
                   total_report['item_list'])
        
    def test_resource_not_null(self):
        assert all(i["resource"] in ['contentInstance'] for i in
                   total_report['item_list'])
        
    def test_source_not_null(self):
        assert all(i["source"] in ['pvr','ltv','vod'] for i in
                   total_report['item_list'])
    
    def test_isViewed_not_null(self):
        formats = [True,False]
        assert all(i["isViewed"] in formats for i in
                   total_report['item_list'])
    
    def test_isLocked_not_null(self):
        formats = [True,False]
        assert all(i["isLocked"] in formats for i in
                   total_report['item_list'])
        
    def test_link_self_not_null(self):
        expected_href = str('/contentInstances/')
        assert all(i["_links"]['self']['href'] == str(expected_href) + \
                   urllib.quote_plus(str(i["id"])) for i in
                   total_report['item_list'])
    
    def test_link_playSession_not_null(self):
        deviceid = get_STB_deviceId()
        expected_href = str('/devices/' + str(deviceid) + '/playsessions?instanceId=')
        assert all(i['_links']['playSession']['href'] == str(expected_href) + \
                   urllib.quote_plus(str(i["id"])) for i in
                   total_report['item_list'])
    
    def test_content_videoFormat_not_null(self):
        formats = ["sd","hd","3d","4k"]
        assert all(i["content"]["videoFormat"] in formats for i in
                   total_report['item_list'])
    
    def test_content_id_not_null(self):
        assert all(i["content"]["id"] is not None for i in
                   total_report['item_list'])
    
    def test_content_resource_not_null(self):
        assert all(i["content"]["resource"] in ['content'] for i in
                   total_report['item_list'])

@pytest.mark.planner
class TestplannerBasicNonVODcontent:
## Post review, commented the bellow lines as pdl contents will not have the following attributes
    def test_startDateTime_not_null(self):
        assert all(i["startDateTime"] is not None for i in
                   total_report_with_filter['item_list'])
         
    def test_channel_channelId_not_null(self):
        assert all(i["channel"]["id"] is not None for i in
                   total_report_with_filter['item_list'])
     
    def test_channel_videoFormat_not_null(self):
        formats = ["sd","hd","3d","4k"]
        assert all(i["channel"]["videoFormat"] in formats for i in
                   total_report_with_filter['item_list'])
     
    def test_channel_channelType_not_null(self):
        formats = ['mpeg2-SdDigitalTv','digitalRadio','teletext',
        'mosaic','fmRadio','dataBroadcast','h264-SdDigitalTv',
        'h264-HdDigitalTv','mhp','mpeg2-HdDigitalTv','h264-3dDigitalTv',
        'hevc-UhdDigitalTv','broadcastDownload','interactive',
        'recordableInteractive','vod']
         
        assert all(i["channel"]["channelType"] in formats for i in
                   total_report_with_filter['item_list'])
     
    def test_channel_link_self_not_null(self):
        assert all(i["channel"]["_links"]['self']['href'] == str('/channels/') + \
                   urllib.quote_plus(str(i["channel"]["id"])) for i in
                   total_report_with_filter['item_list'])
     
    def test_channel_link_playSession_not_null(self):
        deviceid = get_STB_deviceId()
        expected_href = str('/devices/' + str(deviceid) + '/playsessions?channelId=')
        assert all(i['channel']['_links']['playSession']['href'] == str(expected_href) + \
                   urllib.quote_plus(str(i["channel"]["id"])) for i in
                   total_report_with_filter['item_list'])

@pytest.mark.planner
class TestHTTPErrorCode:

    def test_invalid_signature_err_400(self):
        invalid_url = make_base_url() + "/agg/library/plannerxyz"
        url_response = call_ref_url("get", invalid_url)
        assert url_response.status_code == 400
        
    def test_invalid_end_point_err_400(self):

        invalid_url = make_planner_url() + "?limit==5"
        url_response = call_ref_url("get", invalid_url)
        assert url_response.status_code == 400
    def test_Invalid_value_passing_err_400(self):

        invalid_url = make_planner_url() + "?limit=\"5\""
        url_response = call_ref_url("get", invalid_url)
        assert url_response.status_code == 400
        
    def test_Invalid_parameter_err_400(self):

        invalid_url = make_planner_url() + "?xyz=5"
        url_response = call_ref_url("get", invalid_url)
        assert url_response.status_code == 400

    def test_invalid_url_path_err_404(self):

        invalid_url = make_base_url() + '/abcd123xy' 
        url_response = call_ref_url("get", invalid_url)
        assert url_response.status_code == 404
        
    def test_invalid_method_err_405(self):

        invalid_url = make_base_url() + "/agg/library/planner"
        url_response = call_ref_url("put", invalid_url)
        assert url_response.status_code == 405
        
    
