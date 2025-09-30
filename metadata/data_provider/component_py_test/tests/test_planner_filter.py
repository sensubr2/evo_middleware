from audioop import reverse
from time import sleep
import pytest
from conftest import file_dir as test_home
from conftest import ref_version
import json
import datetime
from content_utils import get_schedule_from_cmdc
from utils import get_schema_path, call_ref_url, validate_json_draft4,\
    make_base_url
from library_utils import make_booking_url, make_delete_url, make_planner_url,\
    make_booking_filter_url, delete_ongoing_future_bookings
import urllib
from conftest import elk_endpoint
import os


__author__ = 'ssuansia'


def setup_module(module):
    print "\n\n< Planner filter > module level SETUP ..."
    global planner_ref_schema, data, booked_ids
    planner_ref_schema = get_schema_path('libraryPlanner.json')
    booked_ids = []
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 6)
    for service in data.keys():
        for content in data[service]:
            body = {
                "contentInstanceId": content,
                "bookingType": "event"}
            response = call_ref_url('post', make_booking_url(), body)
            if (response.status_code == 201):
                print "INFO: booking success: " + str(response.json()['id'])
                booked_ids.append(response.json()['id'])
            else:
                print "ERROR: unable to book id: " + str(content)
                print response.json()['errors']
#             sleep(1)
    # elk end point data
    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = 'get'
    epstruct['queryParameters'] = 'bookingType,embed,sort'
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    "\n\n< Planner filter > module level TEARDOWN ..."
    for i in booked_ids:
        print "Delete id: " + str(i)
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)
#         sleep(1)


@pytest.mark.planner
class TestPlannerFilterSuccess:

    @pytest.mark.sanity
    def test_planner_schema(self):
        library_response = call_ref_url("get", make_planner_url())

        assert library_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    library_response.json())

    @pytest.mark.sanity
    def test_embed_eventbooking(self):
        filter_response = call_ref_url(
            "get", make_booking_filter_url("embed=eventBooking"))
        assert filter_response.status_code == 200
        assert len(filter_response.json()["content"]) == \
            filter_response.json()[
            "count"]  # changes after pagination implementation

        for obj in filter_response.json()["content"]:
            assert obj["_links"]["self"]["href"] is not None
            assert urllib.quote_plus(str(obj["id"])) in obj[
                "_links"]["self"]["href"]

    def test_invalid_booking_type_manual(self):
        # file a defect for it
        valid_url = make_planner_url()
        valid_signature = str(valid_url) + str("?bookingType=manual")
        url_response = call_ref_url("get", valid_signature)
        # check url invalid response code
        assert url_response.status_code == 204

    @pytest.mark.sanity
    def test_sorted_by_date_descending_order(self):
        sort_response = call_ref_url("get",
                                     make_booking_filter_url("sort=-date"))
        assert sort_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema, sort_response.json())

        instances = sort_response.json()["content"]
        dateTimeData = []

        for i in range(0, len(instances)):
            d1 = datetime.datetime.strptime(
                instances[i]['startDateTime'], "%Y-%m-%dT%H:%M:%SZ")
            dateTimeData.append(d1)
        past = None
        for x in range(0, len(dateTimeData)):
            if(past):
                assert dateTimeData[x] <= past
            past = dateTimeData[x]

    @pytest.mark.sanity
    def test_sorted_by_date_ascending_order(self):
        sort_response = call_ref_url(
            "get", make_booking_filter_url("sort=date"))
        assert sort_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema, sort_response.json())

        instances = sort_response.json()["content"]
        dateTimeData = []

        for i in range(0, len(instances)):
            d1 = datetime.datetime.strptime(
                instances[i]['startDateTime'], "%Y-%m-%dT%H:%M:%SZ")
            dateTimeData.append(d1)

        past = None
        for x in range(0, len(dateTimeData)):
            if(past):
                assert dateTimeData[x] >= past
            past = dateTimeData[x]

    @pytest.mark.sanity
    def test_sorted_by_title_ascending(self):
        sort_response = call_ref_url("get",
                                     make_booking_filter_url("sort=title"))
        assert sort_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    sort_response.json())

        instances = sort_response.json()["content"]
        expectations = []
        for i in range(0, len(instances)):
            expectations.append(instances[i]["content"]['title'])

        sortedList = sorted(expectations)
        for i in range(0, len(instances)):
            assert instances[i]["content"]['title'] == sortedList[i]

    @pytest.mark.sanity
    def test_sorted_by_title_descending(self):
        sort_response = call_ref_url("get",
                                     make_booking_filter_url("sort=-title"))
        assert sort_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    sort_response.json())

        instances = sort_response.json()["content"]
        expectations = []
        for i in range(0, len(instances)):
            expectations.append(instances[i]["content"]['title'])

        sortedList = list(expectations)
        sortedList.sort(reverse=True)
        for i in range(0, len(instances)):
            assert instances[i]["content"]['title'] == sortedList[i]


@pytest.mark.planner
class TestPlannerFilterErrorCode:

    def test_embed_invalid_vale_assign_error_400(self):
        invalid_url = make_planner_url()

        invalid_url = str(invalid_url) + str("?embed==eventBooking")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_embed_invalid_attribute_error_400(self):
        invalid_url = make_planner_url()

        invalid_url = str(invalid_url) + str("?embbbed=eventBooking")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_sort_invalid_attribute_error_400(self):
        invalid_url = make_planner_url()

        invalid_url = str(invalid_url) + str("?soort=date")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_embed_invalid_without_value_error_400(self):
        invalid_url = make_planner_url()

        invalid_url = str(invalid_url) + str("?embed=")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_sort_invalid_without_value_error_400(self):
        invalid_url = make_planner_url()

        invalid_url = str(invalid_url) + str("?sort=")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_enbed_sort_invalid_without_value_error_400(self):
        invalid_url = make_planner_url()

        invalid_url = str(invalid_url) + str("?sort=&embed=")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_sort_date_invalid_vale_assign_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?sort==date")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_sort_type_invalid_vale_assign_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?sort==type")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_sort_title_invalid_vale_assign_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?sort==title")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_sort_title_invalid_any_two_vale_assign_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?sort==title&embed=eventBooking")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_embed_invalid_filter_parameter_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?embed=ggggging")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_embed_invalid_uppercase_parameter_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?embed=EVENTBOOKING")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_sort_title_uppercase_parameter_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?sort=TITLE")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_sort_date_uppercase_parameter_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?sort=DATE")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_sort_type_uppercase_parameter_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?sort=TYPE")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_embed_invalid_sort_type_id_error_400(self):
        invalid_url = make_planner_url()
        invalid_url = str(invalid_url) + str("?sort=id")
        url_response = call_ref_url("get", invalid_url)
        # check url invalid response code
        assert url_response.status_code == 400

    def test_invalid_signature_err_400(self):
        invalid_url = make_base_url() + "/agg/library/plannerxyz"
        url_response = call_ref_url("get", invalid_url)
        assert url_response.status_code == 400

    def test_embed_invalid_Method_error_405(self):
        # file a defect for it
        valid_url = make_planner_url()
        valid_signature = str(valid_url) + str("?embed=eventBooking")
        url_response = call_ref_url("post", valid_signature)
        # check url invalid response code
        assert url_response.status_code == 405

    def test_fort_invalid_Method_error_405(self):
        # file a defect for it
        valid_url = make_planner_url()
        valid_signature = str(valid_url) + str("?sort=date")
        url_response = call_ref_url("post", valid_signature)
        # check url invalid response code
        assert url_response.status_code == 405


#
#     """
#     TO DO:
#         sorting test cases based on "title" : {reverse,normal},
#         validate json schema in all filter case
#         upper case lower case
#         sorting by title and date
#         multiple sort , saperated
#         secondary sort crieteria, if 1st nis not
#     """
#
#     # Filter by bookingType
#     def no_test_bookingtype_manual(self):
#         filter_response = call_ref_url(
#             "get", make_booking_filter_url("bookingType=manual"))
#         assert filter_response.status_code == 200
#         assert len(filter_response.join(["content"])) == \
#             self.filter_dist["manual"]
#
#     def no_test_bookingtype_event(self):
#         filter_response = call_ref_url(
#             "get", make_booking_filter_url("bookingType=event"))
#         assert filter_response.status_code == 200
#         assert len(filter_response.join(["event"])) == \
#             self.filter_dist["event"]
#
#     def no_test_bookingtype_event_manual(self):
#         filter_response = call_ref_url(
#             "get", make_booking_filter_url("bookingType=event,manual"))
#         assert filter_response.status_code == 200
#         assert (len(filter_response.join(["event"])) +
#                 len(filter_response.join(["manual"])) ) == \
#             (self.filter_dist["event"] + self.filter_dist["manual"])
#
#     def no_test_bookingtype_invalid_type(self):
#         filter_response = call_ref_url(
#             "get", make_booking_filter_url("bookingType=event,ma"))
#         assert filter_response.status_code == 400
#
#     # Filter by recordingState
#     def no_test_recordingState_inprogress(self):
#         filter_response = call_ref_url(
#             "get", make_booking_filter_url("recordingState=inProgress"))
#         assert filter_response.status_code == 200
#
#     def no_test_recordingState_not_started(self):
#         filter_response = call_ref_url(
#             "get", make_booking_filter_url("recordingState=notStarted"))
#         assert filter_response.status_code == 200
#
#     def no_test_recordingState_invalid_type(self):
#         filter_response = call_ref_url(
#             "get", make_booking_filter_url("recordingState=running"))
#         assert filter_response.status_code == 400
#
#     # Filter by recordingContentState
#     def no_test_recordingContentState_inprogress(
#             self):
#         filter_response = call_ref_url("get",
#                                        make_booking_filter_url(
#                                            "recordingContentState=partial"))
#         assert filter_response.status_code == 200
#         # there is no field in json response for
#         #recordingState and recordingContentState;
#
#     def no_test_recordingContentState_not_started(
#             self):
#         filter_response = call_ref_url("get",
#                                        make_booking_filter_url(
#                                            "recordingContentState=complete"))
#         assert filter_response.status_code == 200
#
#     def no_test_recordingContentState_invalid_type(
#             self):
#         filter_response = call_ref_url("get",
#                                        make_booking_filter_url(
#                                            "recordingContentState=incomplete"))
#         assert filter_response.status_code == 400
#
#     # Filter by embed
#
#     def no_test_embed_seasonbooking(self):
#         filter_response = call_ref_url(
#             "get", make_booking_filter_url("embed=seasonBooking"))
#         assert filter_response.status_code == 200
#
#     def no_test_embed_invalid_type(self):
#         filter_response = call_ref_url(
#             "put", make_booking_filter_url("embed=sereaseBooking"))
#         assert filter_response.status_code == 400
#
#     # Filter by fusion
#     def no_test_fusion_inprogress(self):
#         filter_response = call_ref_url("get", make_booking_filter_url(
#             "bookingType=event&recordingState=notStarted"))
#         assert filter_response.status_code == 200
#
#     def no_test_fusion_not_started(self):
#         filter_response = call_ref_url("get", make_booking_filter_url(
#             "bookingType=event&recordingState=inProgress"))
#         assert filter_response.status_code == 200
#
#     def no_test_fusion_invalid_type(self):
#         filter_response = call_ref_url("get", make_booking_filter_url(
#             "bookingType=event&recordingState=failed"))
#         assert filter_response.status_code == 200
