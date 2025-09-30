import requests
import json
from utils import *
import collections

"""
Contains utils for below features
1. content instances
2. schedule
"""

def get_contentInstance_resource_url(contentInstanceId):
    """
    argument: contentInstanceId
    return: http://<stb_ip>:<port>/contentInstances/<contentInstanceId>
    """
    return make_base_url() + "/contentInstances/" + contentInstanceId

def make_content_url(region, serviceList, count):
    """
    argument: none
    return: http://<stb_ip>:<port>/cmdc/content?region=<region>&
                    serviceList=<service id list>&count=<count>
    """
    return make_base_url() + "/cmdc/content?region=" + \
        str(region) + "&serviceList=" + str(serviceList) + \
       "&count=" + str(count)

@pytest.fixture(scope="class")
def get_schedule_from_cmdc(service_arr, duration_in_hr=12):
    """
    Function Name: get_schedule_from_cmdc
    Arguments: service_arr,duration_in_hr
    return: the hash of 'service' with value as 'instanceId'
    Description: takes 2 argument.
            arg1: service array
            arg2: time in hour
            get_schema_path
            return: the hash of 'service' with value as 'instanceId'
    """

    epoch_from_time = int(time.mktime(datetime.datetime.now().
                                      timetuple()) * 1000)

    epoch_to_time = int(time.mktime((datetime.datetime.now() +
                                     datetime.timedelta(hours=duration_in_hr)).
                                    timetuple()) * 1000)

    service_instance_list = {}

    cmdc_url = make_base_url() + '/cmdc/services/schedule/' +\
        str(epoch_from_time) + '~' + str(epoch_to_time) +\
        '?region=123&serviceList=' + ",".join(service_arr)
    # Capture all the instanceIds.
    cmdc_response = call_ref_url("get", cmdc_url)
    if (cmdc_response.status_code == 200):
        for service in cmdc_response.json()['services']:
            service_instance_list[service['id']] = []
            for instance in service['contents']:
                service_instance_list[service['id']].\
                    append(instance['instanceId'])

    return service_instance_list

@pytest.fixture(scope="class")
def get_schedule_from_cmdc_season(service_arr, duration_in_hr=12):
    """
    Function Name: get_schedule_from_cmdc_season
    Arguments: service_arr,duration_in_hr
    return: the hash of 'service' with value as 'instanceId'
    Description: takes 2 argument.
            arg1: service array
            arg2: time in hour
            get_schema_path
            return: the hash of 'service' with value as 'instanceId'
    """

    epoch_from_time = int(time.mktime(datetime.datetime.now().
                                      timetuple()) * 1000)

    epoch_to_time = int(time.mktime((datetime.datetime.now() +
                                     datetime.timedelta(hours=duration_in_hr)).
                                    timetuple()) * 1000)

    service_instance_list = {}

    cmdc_url = make_base_url() + '/cmdc/services/schedule/' +\
        str(epoch_from_time) + '~' + str(epoch_to_time) +\
        '?region=123&serviceList=' + ",".join(service_arr)
    # Capture all the instanceIds.
    cmdc_response = call_ref_url("get", cmdc_url)
    if (cmdc_response.status_code == 200):
        for service in cmdc_response.json()['services']:
            service_instance_list[service['id']] = []
            for instance in service['contents']:
                if (instance['groupType'] == 'series'):
                    service_instance_list[service['id']].\
                        append(instance['instanceId'])

    return service_instance_list

def get_series_id_schedule_from_cmdc_season(service_arr, duration_in_hr=12):
    """
    Function Name: get_series_id_schedule_from_cmdc_season
    Arguments: service_arr,duration_in_hr
    return: series ids and contentInstanceIds
    Description: takes 2 argument.
    arg1: service array
    arg2: time in hour
    get_schema_path
    return: series ids and contentInstanceIds
    """

    series_id = []

    epoch_from_time = int(time.mktime(datetime.datetime.now().
    timetuple()) * 1000)

    epoch_to_time = int(time.mktime((datetime.datetime.now() +
    datetime.timedelta(hours=duration_in_hr)).
    timetuple()) * 1000)

    cmdc_url = make_base_url() + '/cmdc/services/schedule/' +\
    str(epoch_from_time) + '~' + str(epoch_to_time) +\
    '?region=123&serviceList=' + ",".join(service_arr)
    # Capture all the seriesId.
    cmdc_response = call_ref_url("get", cmdc_url)
    if (cmdc_response.status_code == 200):
        for service in cmdc_response.json()['services']:
            for instance in service['contents']:
                series_id.append(instance['seriesId'])
    #series_id = list(set(series_id))

    series = collections.OrderedDict()

    for i in series_id:
        for service in cmdc_response.json()['services']:
            series[i] = []
            for instance in service['contents']:
                if (instance['groupType'] == 'series') & (instance['seriesId'] == i):
                    series[i].\
                    append(instance['instanceId'])

    return [series_id, series]
