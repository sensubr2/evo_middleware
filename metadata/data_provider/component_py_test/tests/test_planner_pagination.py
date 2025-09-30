import pytest
from conftest import file_dir as test_home
from conftest import ref_version
import urllib
from content_utils import get_schedule_from_cmdc
from library_utils import make_booking_url, make_delete_url, make_planner_url,\
                        ref_planner_total_count, delete_ongoing_future_bookings
from utils import get_schema_path, call_ref_url, validate_json_draft4,\
    make_base_url
from conftest import elk_endpoint
import os

__author__ = 'ssuansia'

def setup_module(module):    
    print "\n\n< Planner Pagination > module level SETUP ..."
    global booked_ids,planner_ref_schema, data
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    booked_ids = []
    planner_ref_schema = get_schema_path('libraryPlanner.json')
    data = get_schedule_from_cmdc(['dvb://ac.1.1'], 5)
    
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

    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = 'get'
    epstruct['queryParameters'] = 'limit_offset_locator'
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)
        
def teardown_module(module):
    print "\n\n< Planner Pagination > module level TEARDOWN ..."
    for i in booked_ids:
        print "Delete id: " + str(i)            
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

@pytest.mark.planner
class TestPlannerPaginationSuccess:
    """
    Class Name: test_schema_validation
    Description:
        - Default count test for all parameter type
        - Valid locator without offset
        - Valid locator with offset
        - Invalid locator without offset
        - Invalid locator with offset
        - Valid locator with valid Limit and no offset
        - Valid locator with max limit and offset
        - Valid locator with min limit and offset
        - Valid locator with valid limit and offset
        - Valid locator with Limit exceeding the boundary
            (more than number of contents) and no offset
        - Valid locator with Limit exceeding the boundary
            (more than number of contents) with positive(valid)
            offset
        - Valid locator with Limit exceeding the boundary
            (more than number of contents) with negative(valid)
            offset
        - Valid locator with valid locator and offset greater
            than contents existing
        - Total content count verification my making the all pages
            request
        - Filters and sorting combination(Scenario based tests)
        - Error Scenarios for following error code. [400,403,404,500]
    """
    @pytest.mark.sanity
    def test_schema_validation(self):
        planner_response = call_ref_url('get', make_planner_url())

        assert planner_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    planner_response.json())
    @pytest.mark.sanity
    def test_first_page(self):
        planner_response = call_ref_url('get', make_planner_url())
        
        assert planner_response.json()['_links']['self'][
            'href'] == "/agg/library/planner"
        assert planner_response.json()['_links']['page'][
            'href'] == "/agg/library/planner?&locator=10"
    @pytest.mark.sanity
    def test_first_page_default_validation(self):
        
        planner_response = call_ref_url('get', make_planner_url())

        # Test the default value of start record is 1
        assert int(planner_response.json()['locator']['start']) == 0
        # Test the total item count is greater than the default limit
        assert len(planner_response.json()['content']) == 10
        # Test total item count per page is equal to limit set
        assert planner_response.json()['count'] == \
            ((int(planner_response.json()['locator']['end']) -
              (int(planner_response.json()['locator']['start'])) + 1))

    def test_valid_offset_positive_integer(self):
        planner_response = call_ref_url('get', make_planner_url())

        offset = 5
        page_url = make_planner_url() + "?offset=" + str(offset)
        page_response = call_ref_url('get', page_url)
        assert offset < planner_response.json()['total']
        assert page_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    page_response.json())
    @pytest.mark.sanity
    def test_forward_page_traverse(self):      
        page_url = make_planner_url()
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    page_response.json())

        while ('key' in page_response.json()['_links']):
            next_locator = int(((str(page_response.json()
                                     ['_links']['page']['href']).split('?')[1]).
                                split('&')[1]).split('=')[1])
            page_url = make_base_url() + str(
                page_response.json()['_links']['page']['href'])
            page_response = call_ref_url("get", page_url)
            assert page_response.status_code == 300
            self_locator = int(((str(page_response.json()
                                     ['_links']['self']['href']).split('?')[1]).
                                split('&')[1]).split('=')[1])
            assert self_locator == next_locator

    @pytest.mark.sanity
    def test_total_item(self):

        total_report = ref_planner_total_count()
        assert total_report['cout_match']

    @pytest.mark.sanity
    def test_valid_self_link(self):
        planner_response = call_ref_url('get', make_planner_url())

        page_response = call_ref_url('get', make_planner_url())
        assert page_response.status_code == 200
        previous_data = page_response.json()['content'][0]['id']

        page_response = call_ref_url('get', make_base_url() +
                                     str(page_response.json()
                                         ['_links']['self']['href']))
        assert page_response.status_code == 200
        assert page_response.json()['content'][0]['id'] == previous_data

    @pytest.mark.sanity
    def test_valid_page_link(self):
        planner_response = call_ref_url('get', make_planner_url())

        total_data = ref_planner_total_count()
        limit = 10
        number_of_pages = (total_data['json_total'] / limit)

        counter = 0
        page_url = make_planner_url()
        while (counter < number_of_pages):
            page_response = call_ref_url('get', page_url)
            assert page_response.status_code == 200
            assert validate_json_draft4(planner_ref_schema,
                                        page_response.json())
            if (page_response.json()['_links'].get('page')):
                page_url = make_base_url() + str(
                    page_response.json()['_links']['page']['href'])

            counter += 1

    def test_offset_with_filter_embed_eventbooking(self):

        offset = 0
        # limit = 10  # give max allowable value
        page_url = make_planner_url() + "?offset=" + \
            str(offset) + "&embed=eventBooking"
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    page_response.json())

        for obj in page_response.json()["content"]:
            assert obj["_links"]["self"]["href"] is not None
            assert urllib.quote_plus(str(obj["id"])) in \
                    obj["_links"]["self"]["href"]

    def test_limit_with_filter_embed_eventbooking(self):

        limit = 100  # give max allowable value
        page_url = make_planner_url() + "?limit=" + str(
            limit) + "&embed=eventBooking"
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200

        for obj in page_response.json()["content"]:
            assert obj["_links"]["self"]["href"] is not None
            assert urllib.quote_plus(str(obj["id"])) in \
                    obj["_links"]["self"]["href"]

    def test_offset_limit_with_filter_embed_eventbooking(self):

        offset = 2
        limit = 5  # give max allowable value
        page_url = make_planner_url() + "?offset=" + \
            str(offset) + "&limit=" + str(
                limit) + "&embed=eventBooking"
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    page_response.json())

        for obj in page_response.json()["content"]:
            assert obj["_links"]["self"]["href"] is not None
            assert urllib.quote_plus(str(obj["id"])) in \
                    obj["_links"]["self"]["href"]

    @pytest.mark.sanity
    def test_valid_locator(self):
        total_data = ref_planner_total_count()

        locator = 2
        page_url = make_planner_url() + "?locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    page_response.json())

        assert total_data['item_list'][locator]['id'] == \
            page_response.json()['content'][0]['id']

        locator = 30
        page_url = make_planner_url() + "?locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        assert validate_json_draft4(planner_ref_schema,
                                    page_response.json())

        assert total_data['item_list'][locator]['id'] == \
            page_response.json()['content'][0]['id']


    def test_valid_limit_with_in_range(self):
        limit = 255  # give max allowable value
        page_url = make_planner_url() + "?limit=" + \
            str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200

        '''
        Xpush events should not show in planner response

        '''
        assert all('XPUSH' not in i['content']['title']
                   for i in page_response.json()['content'])

        limit = 123  # give max allowable value
        page_url = make_planner_url() + "?limit=" + \
            str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200

@pytest.mark.planner
class TestPlannerPaginationErrorCode:

    def test_valid_offset_without_value_error_400(self):

        page_url = make_planner_url() + "?offset="
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_valid_offset_with_uppercase_error_400(self):

        page_url = make_planner_url() + "?OFFSET=0"
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_invalid_offset_less_than_zero_error_400(self):

        offset = -1
        page_url = make_planner_url() + "?offset=" + \
            str(offset)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_invalid_offset_grater_than_total_error_400(self):
        planner_response = call_ref_url('get', make_planner_url())

        offset = planner_response.json()['total']
        page_url = make_planner_url() + "?offset=" + \
            str(offset)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400


    def test_invalid_limit_out_of_range_error_400(self):

        limit = 256
        page_url = make_planner_url() + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

        limit = 300
        page_url = make_planner_url() + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_invalid_limit_zero_or_negative_range_error_400(self):

        limit = -1
        page_url = make_planner_url() + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

        limit = 0
        page_url = make_planner_url() + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

        limit = -150
        page_url = make_planner_url() + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_valid_limit_with_uppercase_error_400(self):

        page_url = make_planner_url() + "?LIMIT=10"
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_valid_offset_invalid_limit_negative_integer_error_400(self):
        planner_response = call_ref_url('get', make_planner_url())

        offset = planner_response.json()['total'] - 1
        limit = -1
        page_url = make_planner_url() + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_valid_offset_invalid_limit_positive_integer_error_400(self):
        planner_response = call_ref_url('get', make_planner_url())

        offset = planner_response.json()['total'] - 1
        limit = 256
        page_url = make_planner_url() + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_valid_offset_invalid_limit_string_error_400(self):
        planner_response = call_ref_url('get', make_planner_url())

        offset = planner_response.json()['total'] - 1
        limit = "jhfjksdhfkjsdhfjkhfjkasdh"
        page_url = make_planner_url() + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_valid_limit_invalid_offset_negative_integer_error_400(self):
        planner_response = call_ref_url('get', make_planner_url())

        limit = planner_response.json()['total'] - 1
        offset = -1
        page_url = make_planner_url() + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_invalid_locator_error_400(self):

        total_data = ref_planner_total_count()

        locator = -1
        page_url = make_planner_url() + "?locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

        locator = total_data['json_total']
        page_url = make_planner_url() + "?locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_locator_without_value_error_400(self):

        page_url = make_planner_url() + "?locator="
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_locator_uppercase_error_400(self):

        page_url = make_planner_url() + "?LOCATOR="
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_valid_limit_invalid_offset_string_error_400(self):
        planner_response = call_ref_url('get', make_planner_url())

        limit = planner_response.json()['total'] - 1
        offset = "sdfkjhsdjkfhsdjkfhsdjkfh"
        page_url = make_planner_url() + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_valid_limit_invalid_offset_positive_integer_error_400(self):
        planner_response = call_ref_url('get', make_planner_url())

        limit = planner_response.json()['total'] - 1
        offset = planner_response.json()['total']
        page_url = make_planner_url() + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400
