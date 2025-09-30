import pytest
from utils import get_schema_path, call_ref_url
from library_utils import make_booking_url, make_delete_url, make_planner_url
from conftest import elk_endpoint
import os
import nltk


"""
Precondition:
      This script requires atleast prebooking from 2 differnt services
"""


class TestArabicSearch:

    def setup_class(module):
        """ 
            setup any state specific to the execution of the given module.
            Find the arabic title & word to be searched using planner query
            Precondition: Recording of event having arabic title should 
            be available on OSN box
        """
        print "\n\nThis is class level setup ..."
        global arabic_event_id, search_word, search_word1, arabic_title
        arabic_event_id = "dvb://2c.c.6b;6d0"
        nltk.download('punkt')
        response = call_ref_url('get', make_planner_url() + '?limit=255')
        for obj in response.json()['content']:
            if obj['content']['id'] == arabic_event_id:
                arabic_title = obj['content']['episodeTitle']
        search_word = nltk.word_tokenize(arabic_title)[0]
        search_word1 = nltk.word_tokenize(arabic_title)[1]
        print "arabic title:", arabic_title.encode('utf-8') 
        print "search_word:", search_word.encode('utf-8')       

    def teardown_class(module):
        """ 
            teardown any state that was previously setup with a setup_class
            method.
        """
        print "\n\nThis is class level teardown ..."

    def test_arabic_substring_search(self):
        """
            Description: validation of search query with string 
        """
        search_query = '?q=' + search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert all(search_word in i['content']['title'] for i in planner_response.json()['content'])

        assert planner_response.status_code == 200

    def test_arabic_two_sub_string_search(self):
        """
            Description: validation of search query with two strings
        """
        search_query = '?q=' + search_word.encode('utf-8') + " " + search_word1.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert all(search_word in i['content']['title'] for i in planner_response.json()['content'])

        assert planner_response.status_code == 200

    def test_arabic_space_substring_search(self):
        """
                Description: validation search query with space and string
        """
        search_query = '?q=  '+ search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_arabic_more_than_255_characters_search(self):
        """
                Description: validation search query with more than 255 characters
        """

        search_char = arabic_title.encode('utf-8') + arabic_title.encode('utf-8') + arabic_title.encode('utf-8') \
                           + arabic_title.encode('utf-8') + arabic_title.encode('utf-8')
        search_query = '?q=  '+ search_char
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400

    def test_arabic_qns_mark_search(self):
        """
            Description: validation search query with '?' and string
        """
        search_query = '?q=?'+ search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_arabic_underscore_search(self):
        """
                Description: validation search query with underscore and string
        """
        search_query = '?q=_'+ search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_arabic_ampersand_search(self):
        """
                Description: validation search query with '&%' and string
        """
        search_query = '?q=&'+ search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400

    def test_arabic_percent_search(self):
        """
                Description: validation search query with '&%' and string
        """
        search_query = '?q=%'+ search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_arabic_asterisk_search(self):
        """
                Description: validation search query with * and string
        """
        search_query = '?q=*'+ search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 204

    def test_arabic_Not_equal_query(self):
        '''
                Description: validation of search query with not equal with string
        '''
        search_query = '?q!=IA'+ search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400

    def test_arabic_empty_query(self):
        '''
                Description: validation of search query with empty
        '''
        search_query = '?q='
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400

    def test_arabic_greater_than_symbol_query(self):
        '''
                Description: validation of search query with greaterThan symbol with string
        '''
        search_query = '?q>=IA'+ search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400

    def test_arabic_ampersand_delimeter_as_character_query(self):
        '''
                Description: validation of search query with greaterThan symbol with string
        '''
        search_query = '?q=&&'+ search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        assert planner_response.status_code == 400

    def test_arabic_episode_href_link(self):
        """
                Description: Checking for the href link
        """
        search_query = '?q=' + search_word.encode('utf-8')
        planner_response = call_ref_url('get', make_planner_url() + str(search_query))
        for i in planner_response.json()['content']:
            assert i['_links']['episodes']['href'] == "/agg/library/planner?seasonId=181&bookingType=event&sort=-date&q=" + search_word
