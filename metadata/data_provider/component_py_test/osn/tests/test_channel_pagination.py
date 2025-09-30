import pytest
from conftest import file_dir as test_home
from conftest import ref_version
import urllib
from channel_utils import make_get_services_url
from library_utils import ref_channel_total_count
from utils import get_schema_path, call_ref_url, validate_json_draft4,\
    make_base_url
import random
from conftest import elk_endpoint
import os


__author__ = 'nagjain'


def setup_module(module):
    print "\n\n< Channel Pagination > module level SETUP ..."
    global channel_schema_url, channels_url, total_count, ref_channel_total_count

    total_count = 60
    channels_url = make_get_services_url()
    channel_schema_url = get_schema_path("channels.json")

    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'channels'
    epstruct['method'] = ['get']
    epstruct['queryParameters'] = ['limit','offset','locator']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    print "\n\n< Channel Pagination > module level TEARDOWN ..."


class TestChannelPagination:
    """
    Class Name: test_channel_pagination_validation
    Description:
        - Schema validation for pagination
        - Checking for the self link and page link
        - Check for start and end value for default
        - Check for positive valid offset
        - Check for the total channels
        - Check whether self link is working
        - Check whether page link is working
        - Check for positive valid locator without offset
        - Check for valid locator and valid offset
        - Check for valid locator and limit without offset
        - Check for only valid limit in range
        - Valid locator with max limit and offset
        - Valid locator with min limit and offset
        - Error Scenario no offset value
        - upper case OFFSET with correct value
        - Negative offset value without locator
        - Offset greater than the total value
        - Limit out of range
        - zero, negative limit values
        - Limit in upper case
        - Valid offset and negative limit
        - valid offset and out of range limit
        - Valid locator and limit exceed the range and no offset
        - Valid locator with Limit exceeding the boundary with positive offset
        - Valid locator with limit exceeding the range and negative offset
        - Valid offset and strings in limit
        - Valid limit and negative offset
        - Negative locator without offset
        - Locator without any value specified
        - Invalid locator with  valid offset
        - Upper case locator
        - Valid limit and string offset
        - Valid limit and invalid offset
        - valid locator with offset exceeding boundary
    """
    @pytest.mark.sanity
    def test_channel_pagination_schema_validation(self):
        # Schema validation for pagination
        channel_response = call_ref_url("get", channels_url)
        assert channel_response.status_code == 200
        json_data = channel_response.json()
        assert validate_json_draft4(channel_schema_url, json_data)

    @pytest.mark.sanity
    def test_channel_pagination_first_page(self):
        # Checking for the self link and page link
        channel_response = call_ref_url('get', channels_url)

        assert channel_response.json()['_links']['self'][
            'href'] == "/channels"
        assert channel_response.json()['_links']['page'][
            'href'] == "/channels?&locator=40"

    @pytest.mark.sanity
    def test_channel_pagination_first_page_default_validation(self):
        # Check for start and end value for default
        channel_response = call_ref_url('get', channels_url)

        # Test the default value of start record is 1
        assert int(channel_response.json()['locator']['start']) == 0
        # Test the total item count is greater than the default limit
        assert len(channel_response.json()['channels']) == 40
        # Test total item count per page is equal to limit set
        assert channel_response.json()['count'] == \
            ((int(channel_response.json()['locator']['end']) -
              (int(channel_response.json()['locator']['start'])) + 1))

    def test_channel_pagination_valid_offset_positive_integer(self):
        # Check for positive valid offset
        channel_response = call_ref_url('get', channels_url)

        offset = 5
        page_url = channels_url + "?offset=" + str(offset)
        page_response = call_ref_url('get', page_url)
        assert offset < channel_response.json()['total']
        assert page_response.status_code == 200
        assert validate_json_draft4(channel_schema_url,
                                    page_response.json())

    @pytest.mark.sanity
    def test_channel_pagination_total_channels(self):
        # Check for the total channels
        channel_response = call_ref_url("get", channels_url)
        print channel_response.json()
        assert channel_response.status_code == 200
        assert channel_response.json()['total'] == total_count

    @pytest.mark.sanity
    def test_channel_pagination_valid_self_link(self):
        # Check whether self link is working
        page_response = call_ref_url('get', channels_url)
        assert page_response.status_code == 200
        previous_data = page_response.json()['channels'][0]['id']

        page_response = call_ref_url('get', make_base_url() +
                                     str(page_response.json()
                                         ['_links']['self']['href']))
        assert page_response.status_code == 200
        assert page_response.json()['channels'][0]['id'] == previous_data

    @pytest.mark.sanity
    def test_channel_pagination_valid_page_link(self):
        # Check whether page link is working
        limit = 255
        number_of_pages = (total_count / limit)
        if (total_count % limit != 0):
            number_of_pages += 1
        counter = 0
        page_url = channels_url + "?limit=255"
        while (counter <= number_of_pages):
            print "The page URL", page_url
            if (counter == number_of_pages):
                page_response = call_ref_url('get', page_url)
                assert page_response.status_code == 200
                link_length = len(page_response.json()['_links'])
                assert link_length < 2
                assert page_response.json()['_links']['self'][
                    'href'] is not None
                assert int(page_response.json()['locator'][
                           'end']) == total_count - 1
            else:
                page_response = call_ref_url('get', page_url)
                assert page_response.status_code == 200
                assert validate_json_draft4(channel_schema_url,
                                            page_response.json())
                if (page_response.json()['_links'].get('page')):
                    page_url = make_base_url() + str(
                        page_response.json()['_links']['page']['href'])

            counter += 1

    @pytest.mark.sanity
    def test_channel_pagination_valid_locator_without_offset(self):
        # Check for positive valid locator without offset
        total_data = ref_channel_total_count()
        locator = random.randint(1, 60)
        page_url = channels_url + "?locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        assert validate_json_draft4(channel_schema_url,
                                    page_response.json())

        assert total_data[locator]['id'] == \
            page_response.json()['channels'][0]['id']

        locator = random.randint(1, 60)
        page_url = channels_url + "?locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        print page_response
        assert page_response.status_code == 200
        assert validate_json_draft4(channel_schema_url,
                                    page_response.json())
        assert int(page_response.json()['locator']['start']) == locator
        # assert int(page_response.json()['locator']['end']) == locator + 39
        # Check the first id in the page will be same as locator id in total
        # item
        assert total_data[locator]['id'] == \
            page_response.json()['channels'][0]['id']

    def test_channel_pagination_valid_locator_with_offset(self):
        # Check for valid locator and valid offset and verify links
        locator = random.randint(1, 59)
        offset = 2
        page_url = channels_url + "?locator=" + \
            str(locator) + "&offset=" + str(offset)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        expected_self_link = "/channels?" + page_url.split('?')[1]
        expected_page_link = "/channels?&locator=" + \
            (str(40 + locator + offset))
        assert page_response.json()['_links']['self'][
            'href'] == expected_self_link
        #assert page_response.json()['_links']['page'][
            #'href'] == expected_page_link

    def test_channel_pagination_valid_locator_with_limit_no_offset(self):
        # Check for valid locator and limit without offset
        locator = random.randint(1, 10)
        limit = 10
        page_url = channels_url + "?limit=" + \
            str(limit) + "&locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        assert int(page_response.json()['locator']['start']) == locator
        assert int(page_response.json()['locator'][
                   'end']) == limit + locator - 1

    def test_channel_pagination_valid_limit_with_in_range(self):
        # Check for only valid limit in range
        limit = 255  # give max allowable value
        page_url = channels_url + "?limit=" + \
            str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200

        limit = 123  # give max allowable value
        page_url = channels_url + "?limit=" + \
            str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200

    def test_channel_pagination_valid_locator_max_limit_offset(self):
        # Valid locator with max limit and offset
        limit = 59  # give max allowable value
        locator = random.randint(1, 10)
        offset = 2
        page_url = channels_url + "?limit=" + str(limit) + \
            "&locator=" + str(locator) + "&offset=" + str(offset)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        assert int(page_response.json()['locator'][
                   'start']) == locator + offset
        #assert int(page_response.json()['locator'][
        #           'end']) == limit + locator + offset - 1
        expected_self_link = "/channels?" + page_url.split('?')[1]
        expected_page_link = "/channels?limit=" + \
            str(limit) + "&locator=" + (str(limit + locator + offset))
        assert page_response.json()['_links']['self'][
            'href'] == expected_self_link
        # assert page_response.json()['_links']['page'][
        #    'href'] == expected_page_link

    def test_channel_pagination_valid_locator_min_limit_offset(self):
        # Valid locator with min limit and offset
        limit = 1  # give min allowable value
        locator = random.randint(1, 10)
        offset = 2
        page_url = channels_url + "?limit=" + str(limit) + \
            "&locator=" + str(locator) + "&offset=" + str(offset)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 200
        # Since limit=1, start and end is same.
        assert int(page_response.json()['locator'][
                   'start']) == locator + offset
        assert int(page_response.json()['locator'][
                   'end']) == limit + locator + offset - 1


class TestPlannerPaginationErrorCode:

    def test_channel_pagination_valid_offset_without_value_error_400(self):
        # Error Scenario no offset value
        page_url = channels_url + "?offset="
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_offset_with_uppercase_error_400(self):
        # upper case OFFSET with correct value
        page_url = channels_url + "?OFFSET=0"
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_invalid_offset_less_than_zero_error_400(self):
        # Negative offset value without locator
        offset = -1
        page_url = channels_url + "?offset=" + \
            str(offset)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_invalid_offset_greater_than_total_error_400(self):
        # Offset greater than the total value
        channel_response = call_ref_url('get', channels_url)

        offset = channel_response.json()['total']
        page_url = channels_url + "?offset=" + \
            str(offset)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_invalid_limit_out_of_range_error_400(self):
        # Limit out of range
        limit = 256
        page_url = channels_url + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

        limit = 300
        page_url = channels_url + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

        limit = 0
        page_url = channels_url + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_invalid_limit_zero_or_negative_range_error_400(self):
        # zero, negative limit values
        limit = -1
        page_url = channels_url + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

        limit = 0
        page_url = channels_url + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

        limit = -150
        page_url = channels_url + "?limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_limit_with_uppercase_error_400(self):
        # Limit in upper case
        page_url = channels_url + "?LIMIT=10"
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_offset_invalid_limit_negative_integer_error_400(self):
        # Valid offset and negative limit
        channel_response = call_ref_url('get', channels_url)

        offset = channel_response.json()['total'] - 1
        limit = -1
        page_url = channels_url + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_offset_invalid_limit_positive_integer_error_400(self):
        # valid offset and out of range limit
        channel_response = call_ref_url('get', channels_url)

        offset = channel_response.json()['total'] - 1
        limit = 256
        page_url = channels_url + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_locator_invalid_limit_no_offset(self):
        # Valid locator and limit exceed the range and no offset
        limit = 256
        locator = 2
        page_url = channels_url + "?locator=" + str(locator) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_locator_invalid_limit_with_positive_offset(self):
        # Valid locator with Limit exceeding the boundary with positive offset
        limit = 256
        locator = 2
        offset = 2
        page_url = channels_url + "?locator=" + str(locator) + \
            "&limit=" + str(limit) + "&offset=" + str(offset)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_locator_invalid_limit_with_negative_offset(self):
        # Valid locator with limit exceeding the range and negative offset
        limit = 256
        locator = 2
        offset = -12
        page_url = channels_url + "?locator=" + str(locator) + \
            "&limit=" + str(limit) + "&offset=" + str(offset)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_offset_invalid_limit_string_error_400(self):
        # Valid offset and strings in limit
        channel_response = call_ref_url('get', channels_url)

        offset = channel_response.json()['total'] - 1
        limit = "jhfjksdhfkjsdhfjkhfjkasdh"
        page_url = channels_url + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_limit_invalid_offset_negative_integer_error_400(self):
        # Valid limit and negative offset
        channel_response = call_ref_url('get', channels_url)

        limit = channel_response.json()['total'] - 1
        offset = -1
        page_url = channels_url + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_invalid_locator_error_400(self):
        # Negative locator without offset
        locator = -1
        page_url = channels_url + "?locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

        locator = total_count
        page_url = channels_url + "?locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_locator_without_value_error_400(self):
        # Locator without any value specified
        page_url = channels_url + "?locator="
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_invalid_locator_with_offset(self):
        # Invalid locator with  valid offset
        locator = 98798798899
        offset = 3
        page_url = channels_url + "?locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_locator_uppercase_error_400(self):
        # Upper case locator
        page_url = channels_url + "?LOCATOR="
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_limit_invalid_offset_string_error_400(self):
        # Valid limit and string offset
        channel_response = call_ref_url('get', channels_url)

        limit = channel_response.json()['total'] - 1
        offset = "sdfkjhsdjkfhsdjkfhsdjkfh"
        page_url = channels_url + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_limit_invalid_offset_positive_integer_error_400(self):
        # Valid limit and invalid offset
        channel_response = call_ref_url('get', channels_url)

        limit = channel_response.json()['total'] - 1
        offset = channel_response.json()['total']
        page_url = channels_url + "?offset=" + str(offset) + \
            "&limit=" + str(limit)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400

    def test_channel_pagination_valid_locator_offset_out_of_range(self):
        # valid locator with offset exceeding boundary
        locator = 2
        offset = total_count + 1
        page_url = channels_url + "?offset=" + str(offset) + \
            "&locator=" + str(locator)
        page_response = call_ref_url('get', page_url)
        assert page_response.status_code == 400
