import json
from utils import *
from channel_utils import make_get_services_url

"""
Contains utils for below features
1. planner
2. planner filters
3. booking
"""
filter_query = "embed=eventBooking&recordingContentState=complete&limit=255"


def make_base_library_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/agg/library
    """
    return make_base_url() + str("/agg/library")


def make_booking_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/agg/library/bookings
    """
    return make_base_library_url() + str("/bookings")


def make_booking_url_with_conflict():
    """
    argument: none
    return: http://<stb_ip>:<port>/agg/library/bookings
    """
    return make_base_library_url() + str("/bookings")+ str("?conflictResponseType=content")


def make_reminder_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/agg/library/reminders
    """
    return make_base_library_url() + str("/reminders")


def make_planner_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/agg/library/planner
    """
    return make_base_library_url() + str("/planner")


def make_delete_url(booking_id):
    """
    argument: booking_id
    return: http://<stb_ip>:<port>/agg/library/bookings/<service id>
                    e.g.:PEL:PVR://9
    """
    return make_booking_url() + "/" + str(booking_id)


def make_stop_url(booking_id):
	"""
	arguement: booking_id
	return: http://<stb_ip>:<port>/agg/library/bookings/<booking_id>
					e.g.: PEL:PVR://20
	"""
	return make_booking_url() + "/recordingState/inProgress/" + str(booking_id)
	
	
def make_pdl_delete_url(booking_id):
    """
    argument: booking_id
    return: http://<stb_ip>:<port>/agg/library/bookings/downloadingState/inProgress/<service id>
                    e.g.:PEL:PVR://9
    """
    return make_booking_url() + "/agg/library/bookings/downloadingState/inProgress/" + str(booking_id)


"""
Change Name to make_planner_filter_url
"""


def make_booking_filter_url(filter_query):
    """
    argument: filter_query
    return: http://<stb_ip>:<port>/agg/library/planner?<filter_query>
    """
    return make_planner_url() + "?" + str(filter_query)


def list_booking_ids_from_planner(response_data):
    """
    argument: response_data
    return: list of ids (array)
    description: get the list of id from planner json response
    """
    listofids = []
    for i in response_data["content"]:
        listofids.append(i["id"])
    return listofids


def list_PVR_booking_ids_from_planner(response_data):
    """
    argument: response_data
    return: list of ids (array)
    description: get the list of id from planner json response
    """
    listofids = []
    for i in response_data["content"]:
        if i['source'] == 'pvr':
            listofids.append(i["id"])
    return listofids


def get_payload_recordings(count, recordings):
    """
    argument: count, recordings
    return: payload (array)
    description: Get the payloads list for recordings
    """
    payload = []
    data = []
    for i in range(count):
        # payload data
        data.append({'id': recordings[i],
                     'playerstate': {'position': 1}})
        # Encode the data to create a JSON payload
        payload.append(json.dumps(data[i]))
    return payload


def make_get_PDL_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/pps/households/123/pdl?filter:state=DOWNLOADED
    """
    return make_base_url() + str("/pps/households/123/pdl?filter:state=DOWNLOADED")


def make_get_XPUSH_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/pps/households/123/catalog?filter:type=PUSH-RECORDING&filter:state=RECORDED
    """
    return make_base_url() + \
        str("/pps/households/123/catalog?filter:type=PUSH-RECORDING&filter:state=RECORDED")


def make_planner_filter_season_url():
    return make_planner_url() + "?" + "embed=seasonBooking&bookingType=season"


def get_payload_recordings_with_duration(minDuration):
    """
    argument: minDuration
    return: payload (array)
    description: Get the list of payloads of recordings with more than specified duration
    """
    payload = []
    data = []

    recordings = get_recordings_duration(minDuration)
    totalRec = len(recordings)
    for i in range(totalRec):
        # payload data
        duration = recordings[i]["content"]["duration"]
        data.append({'id': recordings[i]["id"],
                     'playerstate': {'position': 1}, 'duration': duration})
        # Encode the data to create a JSON payload
        payload.append(json.dumps(data[i]))
    return payload


def get_recordings_duration(minimumDuration):
    """
    argument: minimumDuration
    return: resordings (array)
    description: Get the list of recordings with more than specified duration.
                            minimumDuration - in time format "%H:%M:%S"
    """
    recordings = []
    print len(recordings)
    isDurationOptional = False if minimumDuration == "" or minimumDuration == "*" else True
    if(isDurationOptional):
        minDur_time = time.strptime(minimumDuration, "%H:%M:%S")
        minDur_in_secs = minDur_time.tm_hour * 60 * 60 + \
            minDur_time.tm_min * 60 + minDur_time.tm_sec
    try:
        r = call_ref_url("get", make_booking_filter_url(filter_query))
    except requests.exceptions.RequestException as e:
        print e
        sys.exit(1)
    if r.status_code == 200:
        allRec = r.json()
        count = len(allRec["content"])
        duration = ""
        for i in range(count):
            try:
                duration = allRec["content"][i]["content"]["duration"]
            except KeyError as e:
                print "did not find duration."
                continue
            if isDurationOptional:
                if duration >= minDur_in_secs:
                    recordings.append(allRec["content"][i])
            else:
                recordings.append(allRec["content"][i])
        return recordings


def get_recordings_with_texttrack(minimumDuration, channelID):
    """
    argument: minimumDuration, channelID
    return: resording payload
    description: Get the recording payload with more than specified duration and of specified channel.
                minimumDuration - in time format "%H:%M:%S"
    """
    recordings = get_recordings_duration(minimumDuration)
    texttracks_recs = []
    count = len(recordings)
    for i in range(count):
        if recordings[i]["channel"]["id"] == channelID:
            texttracks_rec = recordings[i]
            duration = recordings[i]["content"]["duration"]
            data = {'id': recordings[i]["id"],
                    'playerstate': {'position': 1}, 'duration': duration}
        # Encode the data to create a JSON payload
            payload = json.dumps(data)
            return payload


def get_PDLs_duration(minimumDuration):
    PDLs = []
    minDur_time = time.strptime(minimumDuration, "%H:%M:%S")
    minDur_in_secs = minDur_time.tm_hour * 60 * 60 + \
        minDur_time.tm_min * 60 + minDur_time.tm_sec
    try:
        r = call_ref_url("get", make_get_PDL_url())
    except requests.exceptions.RequestException as e:
        print e
        sys.exit(1)
    assert r.status_code == 200
    allPDLs = r.json()
    count = len(allPDLs["body"])
    duration = ""
    for i in range(count):
        try:
            duration = time.strptime(
                allPDLs["body"][i]["duration"], "%H:%M:%S")
        except KeyError as e:
            print "did not find duration."
            continue

        dur_in_sec = duration.tm_hour * 60 * 60 + \
            duration.tm_min * 60 + duration.tm_sec
        if dur_in_sec >= minDur_in_secs:
            PDLs.append(allPDLs["body"][i])
    return PDLs


def get_payload_PDLs_with_duration(minDuration):
    """
        Get the payloads list for recordings
    """
    payload = []
    data = []

    PDLs = get_PDLs_duration(minDuration)
    totalPDLs = len(PDLs)
    for i in range(totalPDLs):

        duration = time.strptime(PDLs[i]["duration"], "%H:%M:%S")
        dur_in_sec = duration.tm_hour * 60 * 60 + \
            duration.tm_min * 60 + duration.tm_sec
        data.append({'id': PDLs[i]["uri"],
                     'playerstate': {'position': 1}, 'duration': dur_in_sec})

        payload.append(json.dumps(data[i]))
    return payload


def ref_planner_total_count(additional_filter=""):
    """
    argument: refference_schema
    return: dictionary of contents
    Description: parse planner response and return hash of contents
                along with total count compaireson
    """
    offset = 0
    limit = 255
    current_count = 0
    total_found = 0
    planner_dump = {}
    items_found = []

    if additional_filter:
        first_page_url = make_planner_url() + "?offset=" + str(offset) + \
            "&limit=" + str(limit) + '&' + str(additional_filter)
    else:
        first_page_url = make_planner_url() + "?offset=" + str(offset) + \
            "&limit=" + str(limit)

    planner_response = call_ref_url("get", first_page_url)

    if (planner_response.status_code == 200):
        total_found = planner_response.json()['total']
        for items in planner_response.json()['content']:
            items_found.append(items)
        current_count = len(planner_response.json()['content'])

    while (1):
        if(planner_response.json()['_links'].has_key('page')):
#         if('page' in planner_response.json()['_links'].keys()):
            last_item = items_found[-1]['id']
            page_url = make_base_url() + str(
                planner_response.json()['_links']['page']['href'])

            planner_response = call_ref_url("get", page_url)

            if planner_response.status_code == 200:
                for items in planner_response.json()['content']:
                    if last_item == items['id']:
                        continue
                    else:
                        items_found.append(items)
                        current_count += 1
        else:
            break

    if current_count == total_found:
        planner_dump['cout_match'] = True
        planner_dump['item_list'] = items_found
    else:
        planner_dump['cout_match'] = False

    planner_dump['json_total'] = total_found
    planner_dump['count_total'] = current_count

    return planner_dump


def ref_channel_total_count():
    """
    Arguments: none
    return: channel items
    Description: It collects all the channel items from channel url
            and returns it
    """
    channels_items = []
    page_url = make_get_services_url() + "?limit=255"

    channel_response = call_ref_url("get", page_url)

    for items in channel_response.json()['channels']:
            channels_items.append(items)

    return channels_items

@pytest.fixture(scope="class")
def delete_planner_list():
    """
    Arguments: none
    return: void
    Description: collect all booking id from planner and delete all.
                Can be used as a fixture.
    """
    plannerdata = ref_planner_total_count()
    delete_counter = 1
    if len(plannerdata['item_list']) != 0:
        for data in plannerdata['item_list']:
            #             sleep(1)
            os.system('clear')
            # print "INFO: Deleting booking: " + str(data['id'])
            response = call_ref_url('delete', make_delete_url(data['id']))
            if response.status_code != 200:
                print "ERROR: Unable to delete booking: " + str(data['id'])
            else:
                print "INFO: Deleted id counter: " + str(delete_counter)
                delete_counter += 1

    else:
        print "INFO: Planner is already empty."


def get_contentObject_from_planner_list(booking_id, planner_list):
    object_status = {}
    object_status['object_found'] = False
    print "Booking to search: " + str(booking_id)
    for data in planner_list:

        if (str(booking_id) == str(data['id'])):
            object_status['object_found'] = True
            object_status['data'] = data
    return object_status


def make_transcode_booking_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/agg/library/transcodebookings
    """
    return make_base_library_url() + "/transcodebookings"


def make_transcode_booking_listing_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/agg/library/transcodebookings
    """
    return make_planner_url() + "?embed=transcodeBooking&transcodeState=booked,transcoding,completed,suspended,failed"

def make_collapse_filter_season_url(option, bookingtype):
    """
    argument:option,bookingtype
    """
    return make_planner_url() + "?" + "collapse=" + option + \
        "&embed=seasonBooking,eventBooking&bookingType=" + bookingtype


def ref_get_PDLs_for_duration(minimumDuration):
    PDLs = []
    payloads_PDL_url = make_booking_filter_url("bookingType=vod")
    minDur_time = time.strptime(minimumDuration, "%H:%M:%S")
    minDur_in_secs = minDur_time.tm_hour * 60 * 60 + \
        minDur_time.tm_min * 60 + minDur_time.tm_sec
    r = call_ref_url("get", payloads_PDL_url)
    assert r.status_code == 200
    allPDLs = r.json()
    count = len(allPDLs["content"])
    for idx in range(count):
        duration = allPDLs["content"][idx]["content"]["duration"]
        if duration >= minDur_in_secs:
            PDLs.append(allPDLs["content"][idx])
    return PDLs

def delete_season_bookings():
    """
     Deleting existing season bookings and recordings
    """
    season_bookings_url = make_planner_filter_season_url()
    response = call_ref_url("get",season_bookings_url)
    if response.status_code == 200:
        for obj in response.json()['content']:
            booked_season_id = obj['id']
            response_del = call_ref_url('delete',make_delete_url(booked_season_id) + "/season?deleteSeasonOption=season")
            assert response_del.status_code == 200

def delete_season_recordings():
    response_planner = call_ref_url("get",make_planner_url())
    if response_planner.status_code == 200:
        for obj in response_planner.json()['content']:
            if obj.has_key('channel'):
                logical_channel_no = obj['channel']['logicalChannelNumber']
                if logical_channel_no == '200':
                        response = call_ref_url('delete', make_delete_url(obj['id']))
                        assert response.status_code == 200

def delete_reminder_bookings():
    response_planner = call_ref_url("get",make_planner_url() + "?embed=reminderBooking&reminderState=booked")
    if response_planner.status_code == 200:
        for obj in response_planner.json()['content']:
            print "reminders:", obj['id']
            response = call_ref_url('delete', make_reminder_url()+ '/' + (obj['id']))
            assert response.status_code == 200

def delete_ongoing_future_bookings():
    response_planner = call_ref_url("get",make_planner_url() + "?embed=eventBooking&recordingState=notStarted,inProgress")
    if response_planner.status_code == 200:
        for obj in response_planner.json()['content']:
            print "Booked ids:", obj['id']
            response = call_ref_url('delete', make_delete_url(obj['id']))
            assert response.status_code == 200

def delete_transcode_bookings():
    print "Transcode booking deletion"
    response = call_ref_url("get", make_transcode_booking_listing_url())
    if response.status_code == 200:
        for i in response.json()["content"]:
            if "transcodeBookings" in i:
                transcode_id = i["transcodeBookings"][0]["id"]
                transcode_delete_url = make_transcode_booking_url() + "/" + urllib.quote_plus(transcode_id)
                response = call_ref_url("delete", transcode_delete_url)
                assert response.status_code == 200


