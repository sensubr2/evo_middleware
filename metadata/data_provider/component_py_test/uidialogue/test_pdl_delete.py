import requests
from utils import *
import json
import time
import datetime
from library_utils import make_booking_url, ref_planner_total_count, make_delete_url, make_pdl_delete_url
from utils import get_schema_path, call_ref_url, make_base_url
from conftest import opts as config
from conftest import file_dir as test_home
from conftest import ref_version

def setup_module(module):
	""" setup any state specific to the execution of the given module."""
	print "\n\nThis is pdl booking stop/delete module level setup ..."
	global planner_PDL_listing, ongoing_pdl_response, queued_pdl_response, pdl_progId, planner_response, booked_ids

	booked_ids=[]
	pdl_progId = ["programid://1304798", "programid://19359768", "programid://19359769"]

	body = {
		"contentInstanceId": pdl_progId[0],
		"bookingType": "vod"}

	ongoing_pdl_response = call_ref_url('post', make_booking_url(), body)
	assert ongoing_pdl_response.status_code == 201
	print "Booking successful"
	booked_ids.append(ongoing_pdl_response.json()['id'])

	body = {
		"contentInstanceId": pdl_progId[1],
		"bookingType": "vod"}
	queued_pdl_response = call_ref_url('post', make_booking_url(), body)
	assert queued_pdl_response.status_code == 201
	booked_ids.append(queued_pdl_response.json()['id'])

def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method. Deleting downloaded PDLs
    """
    print "\n\nThis is module level teardown ..."
    
    for i in booked_ids:
        response = call_ref_url('delete', make_delete_url(i))
        if (response.status_code != 200):
            print "WARNING: Delete failed for id: " + str(i)

class Test_PDL_Booking_Stop:

	def test_stop_PDL_downloadState_inProgress(self):
		"""
			Test to check for stopping PDL booking which is in downloading state
		"""
		response = call_ref_url('delete', make_pdl_delete_url(ongoing_pdl_response.json()['id']))
		assert response.status_code == 200


	def test_stop_PDL_downloadState_notStarted(self):
		"""
			Test to check for stopping PDL booking which is not in downloading state
		"""
		response = call_ref_url('delete', make_pdl_delete_url(queued_pdl_response.json()['id']))
		assert response.status_code == 403

	def test_stop_PDL_downloadState_using_invalid_signature(self):
		"""
			Test to check for stopping PDL booking using invalid signature 
		"""
		url = make_base_url() + str("agg/libraryzzz/bookings ")
		assert len(ongoing_pdl_response.json()['id']) > 0
		delete_id = ongoing_pdl_response.json()['id']
		delete_url = str(url) + "/" + str(delete_id)
		rs = call_ref_url("delete", delete_url)
		assert rs.status_code == 400

	def test_stop_PDL_downloadState_using_invalid_method(self):
		"""
			Test to check for stopping PDL booking using invalid method 
		"""
		delete_id = queued_pdl_response.json()['id']
		rs = call_ref_url("options",url+ str(delete_id))
		assert rs.status_code == 405
		rs = call_ref_url("put",url+ str(delete_id))
		assert rs.status_code == 405

	def test_stop_PDL_downloadState_inProgress_using_invalid_id(self):
		"""
			Test to check for stopping PDL booking using invalid id 
		"""
		delete_id = 0
		rs = call_ref_url("delete",make_delete_url(str(delete_id)))
		assert rs.status_code == 404


