import pytest
from content_utils import get_schedule_from_cmdc
from utils import get_schema_path, call_ref_url
from library_utils import make_booking_url, make_delete_url, make_planner_url, delete_ongoing_future_bookings
from conftest import elk_endpoint
import os


"""
Precondition:
      This script requires atleast prebooking from 2 differnt services
      BAD Lie EP1 should be downloaded

validation of search query with uppercase substring
validation of search query with lowercase substring
validation of search query with uppercase,lowercase,uppercase chars
validation of search query with string and special char
validation of search query with string,specialchar,digit
validation of search query with colon
validation of search query with underscore
validation of search query with multiple special chars
validation of search query with digit
validation of search query with digit and multiple special chars
validation of search query with underscore and digit
validation of search query with specialcharacter(@)
validation of search query with digit,char,specialchar
validation of search query with digit and string
validation of search query with escape slash(\\)
validation of search query with escape sequence character(\n)
validation of search query with empty
validation of search query with double equal to (==)
validation of search query with not equal with string
validation of search query with greaterThan symbol with string
"""


def setup_module(module):
    """ setup any state specific to the execution of the given module."""
    print "\n\n< Qsearch > module level SETUP ..."
    global booked_ids, plannerSchema, data, \
        booking_response, planner_response
    
    # remove existing bookings
    delete_ongoing_future_bookings()
    
    booked_ids = []
    data = get_schedule_from_cmdc(
        ['dvb://ac.1.1', 'dvb://ac.1.3'], 1)
    plannerSchema = get_schema_path('libraryPlanner.json')

    for i in range(0, 1):
        contentInstanceId = data[data.keys()[i]][i]
        body = {
            "contentInstanceId": contentInstanceId,
            "bookingType": "event"}
        booking_response = call_ref_url('post', make_booking_url(), body)

        booked_ids.append(booking_response.json()['id'])

        # map the contentInstanceId to title
#         bookid_title_map[booking_response.json()['id']] = booking_response.json()[
#             'title']

    epstruct = {}
    epstruct['endpoint'] = 'agg_library_planner'
    epstruct['method'] = 'get'
    epstruct['queryParameters'] = 'q='
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    print "\n\n< Qsearch > module level TEARDOWN ..."
    for i in booked_ids:
        print "Delete id: " + str(i)
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)


@pytest.mark.planner
class TestBookingTitle:

    @pytest.mark.sanity
    def test_uppercase_substring_search(self):
        '''
                Description: validation of search query with uppercase substring
        '''
        search_query = '?q=MOV&embed=eventBooking'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 200

        assert all('MOV' in i['content']['title']
                   for i in planner_response.json()['content'])

    def test_lowercase_substing_search(self):
        '''
                Description: validation of search query with lowercase substring
        '''
        search_query = '?q=mov&embed=eventBooking'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 200

        assert all('mov' in i['content']['title'].lower()
                   for i in planner_response.json()['content'])

    def test_lower_upper_case_substing_search(self):
        '''
                Description: validation of search query with uppercase,lowercase,uppercase chars
        '''
        search_query = '?q=MoV&embed=eventBooking'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 200

        assert all('MoV'.lower() in i['content']['title'].lower()
                   for i in planner_response.json()['content'])

    def test_substing_with_special_char_atrate_search(self):
        '''
                Description: validation of search query with string and special char
        '''
        search_query = '?q=mov@'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_substing_with_special_char_atrate_num_search(self):
        '''
                Description: validation of search query with string,specialchar,digit
        '''
        search_query = '?q=mov@10'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_special_character_colon_search(self):
        '''
                Description: validation of search query with colon
        '''
        search_query = '?q=:&embed=eventBooking'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 200

        assert all(':' in i['content']['title']
                   for i in planner_response.json()['content'])

    @pytest.mark.sanity
    def test_special_character_underscore_search(self):
        '''
                Description: validation of search query with underscore
        '''
        search_query = '?q=_&embed=eventBooking&bookingType=event'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 200

        assert all('_' in i['content']['title']
                   for i in planner_response.json()['content'])

    def test_multiple_special_character_search(self):
        '''
                Description: validation of search query with multiple special chars
        '''
        search_query = '?q=_@#$'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def no_test_digit_search(self):
        '''
                Description: validation of search query with digit
        '''
        search_query = '?q=10&embed=eventBooking'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 200

        assert all('10' in i['content']['title']
                   for i in planner_response.json()['content'])

    def test_digit_with_multiple_special_chars_search(self):
        '''
                Description: validation of search query with digit and multiple special chars
        '''
        search_query = '?q=10@!$%'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def notest_underscore_with_digit_search(self):
        '''
                Description: validation of search query with underscore and digit
        '''
        search_query = '?q=_10&embed=eventBooking'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 200

        assert all("_10" in i['content']['title']
                   for i in planner_response.json()['content'])

    def notest_percentage_with_digit_search(self):
        '''
                Description: validation of search query with underscore and digit
        '''
        search_query = '?q=%10&embed=eventBooking'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

        assert all("%10" in i['content']['title']
                   for i in planner_response.json()['content'])

    @pytest.mark.sanity
    def test_special_character_atrate_search(self):
        '''
                Description: validation of search query with specialcharacter(@)
        '''
        search_query = '?q=@'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    @pytest.mark.sanity
    def test_digit_with_character_with_special_char_search(self):
        '''
                Description: validation of search query with digit,char,specialchar
        '''
        search_query = '?q=10M@'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_digit_with_string_search(self):
        '''
                Description: validation of search query with digit and string
        '''
        search_query = '?q=10HD'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_escape_slash_search(self):
        '''
                Description: validation of search query with escape slash(\\)
        '''
        search_query = '?q=\\'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_ampersand_search(self):
        '''
                Description: validation of search query with escape slash(\\)
        '''
        search_query = '?q=amp;'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_space_substring_search(self):
        '''
                Description: validation search query with space and string
        '''
        # QUESTION: How URL encryption should be handled for empty space ??
        search_query = '?q=  MOV'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_escape_slash_newLine_search(self):
        '''
                Description: validation of search query with escape sequence character(\n)
        '''
        search_query = '?q=\n'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def notest_escape_slash_tab_search(self):
        '''
                Description: validation of search query with escape sequence character(\n)
        '''
        search_query = '?q=\t'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_double_equal_query(self):
        '''
                Description: validation of search query with double equal to (==)
        '''
        search_query = '?q==MOV'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def notest_space_query(self):
        '''
                Description: validation of search query with space
        '''
        search_query = '?q=BAD Lie'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 200

        assert all('BAD Lie' in i['content']['title']
                   for i in planner_response.json()['content'])

    def test_search_with_255_char(self):
        '''
                Description: validation of search query with exactly 255 char
        '''
        word1 = "hbcdhchbhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhbbhbbbbbbbbhbbbbbbbbbbbbbbbbb"
        word2 = "bbbbbbbbbbbbbbbbbbbbbbbbbbyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy"
        word3 = "ysssssssssssssssssssssssssssssssssssssssssssssllllllllllllllllllllllllllllllll"
        search_query = word1 + word2 + word3
        print "The length of the search string is - ", len(search_query)
        planner_response = call_ref_url(
            'get', make_planner_url() + "?q=" + str(search_query))
        assert planner_response.status_code == 204


@pytest.mark.planner
class TestErrorConditions:

    def test_empty_query(self):
        '''
                Description: validation of search query with empty
        '''
        search_query = '?q='
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400

    def test_Not_equal_query(self):
        '''
                Description: validation of search query with not equal with string
        '''
        search_query = '?q!=MOV'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400

    def test_greater_than_symbol_query(self):
        '''
                Description: validation of search query with greaterThan symbol with string
        '''
        search_query = '?q>=MOV'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400

    def test_ampersand_delimeter_as_character_query(self):
        '''
                Description: validation of search query with greaterThan symbol with string
        '''
        search_query = '?q=&&'
        planner_response = call_ref_url(
            'get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400
