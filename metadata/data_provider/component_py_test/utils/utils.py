import requests
import json
import os
import sys
import urlparse
import urllib
from conftest import ref_version
from conftest import file_dir as test_home
from jsonschema import Draft4Validator, RefResolver
from conftest import opts as config
from conftest import num_bookings
from threading import Timer
import datetime
import pytest
import time
region = "123"
from time import sleep
t_timer = 0

"""
[infra code] : URL section
Code section to create all possible URLs
"""

def make_base_ip_port():
    """
    argument: none
    return: <stb_ip>:<port>
    """
    return config['stb']['ip'] + ':' + config['stb']['port']

def make_cmdc_ip_port():
    """
    argument: none
    return: <stb_ip>:<port>
    """
    return config['cmdc']['ip'] + ':' + config['cmdc']['port']

def make_base_url():
    """
    argument: none
    return: http://<stb_ip>:<port>
    """
    return "http://" + str(make_base_ip_port())
def make_base_cmdc_url():
    """
    argument: none
    return: http://<stb_ip>:<port>
    """
    return "http://" + str(make_cmdc_ip_port())    

def set_wait_time(time_in_sec,waitmsg,timer_clbk):
    global t_timer
    t_timer = Timer(time_in_sec,timer_clbk)
    t_timer.start()
    print "\n WAIT TIME IS SET",waitmsg,time.time()

def clear_wait_time():
    if(t_timer!=0):
        t_timer.cancel()
        print "\n WAIT TIME CANCELLED",time.time()

"""
Need to discuss
"""
def make_household_pins_url(household_Id):
    """
    argument: household_Id
    return type: http://<stb_ip>:<port>/household/{householdId}/pins
    """
    return make_base_url() + str("/household/") + household_Id + "/pins"

"""
need to discuss
"""
def make_userprofile_setting_url(profileid):
    return make_base_url()+"/userProfiles/"+str(profileid)+'/settings'

def call_ref_url(method, url, payload=None):
    """
    argument: method, url
    description: take any one of the method ['GET','PUT','POST','DELETE',]
                as argument along with URL. request the url and return the
                response to the caller
    return: JSON response
    """
    timeinsec = 5
    print "\nCall Method: " + str(method) + \
        " :=> Request planner URL: " + str(url)
    if method == "get":
        return requests.get(url,timeout=timeinsec)
    if method == "post":
        if payload is not None:
            return requests.post(url,data=json.dumps(payload),timeout=timeinsec)
        else:
            return requests.post(url,timeout=timeinsec)
    if method == "delete":
        return requests.delete(url,timeout=timeinsec)
    if method == "patch":
        if payload is not None:
            return requests.patch(url,data=json.dumps(payload),timeout=timeinsec)
        else:
            return requests.patch(url,timeout=timeinsec)
    if method == "put":
        if payload is not None:
            return requests.put(url,data=json.dumps(payload),timeout=timeinsec)
        else:
            return requests.put(url,timeout=timeinsec)
#         return requests.put(url,timeout=timeinsec)
    if method == "options":
        return requests.options(url,timeout=timeinsec)

def call_ref_url_without_json_dump(method, url, payload=None):
    """
    argument: method, url
    description: take any one of the method ['GET','PUT','POST','DELETE',]
                as argument along with URL. request the url and return the
                response to the caller
    return: JSON response
    """
    timeinsec = 5
    print "\nCall Method: " + str(method) + \
        " :=> Request planner URL: " + str(url)
    if method == "get":
        return requests.get(url,timeout=timeinsec)
    if method == "post":
        if payload is not None:
            return requests.post(url,payload,timeout=timeinsec)
        else:
            return requests.post(url,timeout=timeinsec)
    if method == "delete":
        return requests.delete(url,timeout=timeinsec)
    if method == "patch":
        if payload is not None:
            return requests.patch(url,payload,timeout=timeinsec)
        else:
            return requests.patch(url,timeout=timeinsec)
    if method == "put":
        if payload is not None:
            return requests.put(url,payload,timeout=timeinsec)
        else:
            return requests.put(url,timeout=timeinsec)
    #         return requests.put(url,timeout=timeinsec)
    if method == "options":
        return requests.options(url,timeout=timeinsec)

"""
[infra code] : Config path section
Code section to create all possible file system config paths
"""


def get_db_path():
    """
    argument: None
    return: <pytest_framework_path>/db
    """
    return str(test_home) + config['ref_paths']['dbPath']


def get_schema_path(file):
    """
    argument: file
    return: <pytest_framework_path>/schemas/<ref_version>/<file>
    """
    return str(test_home) + config['ref_paths']['test_schema_dir'] + \
        str(ref_version) + '/' + str(file)


"""
[infra code] : JSON validation
Code section to validate JSON schema and data
"""


def validate_json_draft4(schema_file, json_ut):
    """
    argument: schema_file, json_response
    return: True / False (boolean)
    description: compare schema and json response. return True on success.
                False on mismatch
    """
    schema = json.load(open(schema_file))
    abs_path = os.path.abspath(os.path.dirname(schema_file))
    uri_path = urlparse.urljoin('file:',
                                urllib.pathname2url(abs_path))
    resolver = RefResolver(uri_path + '/', schema)
    v = Draft4Validator(schema, resolver=resolver)

    is_valid = v.is_valid(json_ut)
    if not is_valid:
        count = 0
        for error in v.iter_errors(json_ut):
            count += 1
            print(count, error.message, "\n\n")

    return is_valid

"""
    TEST Libraries
    Code section for common test libraries.
"""

def is_valid_json(j_data):
    """
    argument: json data
    return: True / False
    """
    try:
        json_object = json.loads(j_data)
    except ValueError as e:
        print "This is not a valid JSON data"
        return False
    return True