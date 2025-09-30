import pytest
import urllib
from conftest import file_dir as test_home
from conftest import ref_version
import json
import datetime
from content_utils import get_schedule_from_cmdc
from library_utils import make_booking_url, get_contentObject_from_planner_list,\
    ref_planner_total_count, make_delete_url, delete_ongoing_future_bookings, delete_season_recordings, delete_season_bookings
from device_utils import get_STB_deviceId
from utils import get_schema_path, call_ref_url
from conftest import elk_endpoint
import os


__author__ = 'ssuansia'

# Setup function module level


def setup_module(module):
    print "\n\n< Planner Channel Schema > module level global SETUP ..."
    global plannerSchema, booked_ids, data, video_type_list, \
        channel_type_maping, planner_json, response
        
    # remove existing bookings
    delete_ongoing_future_bookings()
    delete_season_recordings()
    delete_season_bookings()
    
    # planner schema reference file
    plannerSchema = get_schema_path('libraryPlanner.json')
    # fetch list of instance id from cmdc
    data = get_schedule_from_cmdc(['dvb://ac.1.3'], 2)
    # initialize booking id list for capture booked ids
    booked_ids = []
    # Initialize channel type mapping
#     channel_type_maping = {1:'digital tv',2:'digital radio', \
# 3:'fm radio',4:'sd digital tv',5:'hd digital tv',6:'vod'}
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
    # Initialize video type mapping
    video_type_list = ["sd", "hd", "3d", "4k"]
    # book one event
    contentInstanceId = data[data.keys()[0]][2]
    # construct body for event booking
    body = {
        "contentInstanceId": contentInstanceId,
        "bookingType": "event"}
    # Call post url with body
    response = call_ref_url('post', make_booking_url(), body)
    # capture id for teardown operation
    if response.status_code == 201:
        booked_ids.append(response.json()['id'])
    else:
        exit

    planner_json = get_contentObject_from_planner_list(
        booked_ids[0], ref_planner_total_count()['item_list'])
    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = ['get']
#     epstruct['queryParameters'] = ['reminderBooking',
#                            'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


# Teardown function module level
def teardown_module(module):
    print "\n< Planner Channel Schema > module level TEARDOWN ..."
    # delete all booked id from this test
    for i in booked_ids:
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)


@pytest.mark.planner
class TestChannelObjectOnFullList:

    @pytest.mark.sanity
    def test_channel_id_not_empty(self):

        assert planner_json['data']['channel']['id'] == 'dvb://ac.1.3'

    @pytest.mark.sanity
    def test_channel_name_not_empty(self):

        assert planner_json['data']['channel']['name'] is not None

    @pytest.mark.sanity
    def test_channel_video_format_desired(self):

        assert planner_json['data']['channel'][
            'videoFormat'] in video_type_list

    @pytest.mark.sanity
    def test_channel_valid_achannelType(self):

        assert planner_json['data']['channel']['channelType'] is not None

        assert planner_json['data']['channel'][
            'channelType'] in channel_type_maping.values()

    @pytest.mark.sanity
    def test_channel_mandatory_links_available(self):

        assert planner_json['data']['channel']['_links'].has_key('self') \
            and planner_json['data']['channel']['_links'].has_key('playSession')

    @pytest.mark.sanity
    def test_channel_links_self_link(self):

        assert planner_json['data']['channel']['_links']['self']['href'] == \
            str('/channels/' + str(urllib.quote_plus(str(
                planner_json['data']['channel']['id']))))

    def test_channel_links_playSession_link(self):

        deviceid = get_STB_deviceId()
        expected_href = str('/devices/' + str(deviceid) +
                            '/playsessions?channelId=')

        assert planner_json['data']['channel']['_links']['playSession']['href'] == \
            str(str(expected_href) + str(urllib.quote_plus(
                str(planner_json['data']['channel']['id']))))

    def test_channel_links_self_link_method(self):

        assert planner_json['data']['channel'][
            '_links']['self']['method'] == 'GET'

    def test_channel_links_playSession_link_method(self):

        assert planner_json['data']['channel'][
            '_links']['playSession']['method'] == 'POST'
