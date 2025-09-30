import json
import requests


def planner_future_bookings(stb_ip, port, filter=""):

    limit = 255
    timeinsec = 5
    items_found = []

    base_url = "http://" + str(stb_ip) + ":" + str(port)
    base_planner_url = str(base_url) + "/agg/library/planner"

    print "\nFILTER query: %s " % filter

    if filter:
        first_page_url = base_planner_url + \
            "?limit=" + str(limit) + '&' + str(filter)

        planner_response = requests.get(first_page_url, timeout=timeinsec)
        
        if (planner_response.status_code == 200):
            for items in planner_response.json()['content']:
                items_found.append(items['id'])
            current_count = len(planner_response.json()['content'])

            while (1):
                if(planner_response.json()['_links'].has_key('page')):
                    last_item = items_found[-1]['id']
                    page_url = base_url + str(
                        planner_response.json()['_links']['page']['href'])

                    planner_response = requests.get(
                        page_url, timeout=timeinsec)

                    if planner_response.status_code == 200:
                        for items in planner_response.json()['content']:
                            if last_item == items['id']:
                                continue
                            else:
                                items_found.append(items['id'])
                                current_count += 1
                else:
                    break

    return items_found


def cleanup_future_bookings(stb_ip, port, ids):
    timeinsec = 5
    base_url = "http://" + str(stb_ip) + ":" + str(port)
    base_booking_url = str(base_url) + "/agg/library/bookings/"

    print "\nDEBUG: ********* I am in cleanup booking function *********\n"

    if len(ids) != 0:
        for i in ids:
            print "Delete id: " + str(i)
            response = requests.delete(
                base_booking_url + str(i), timeout=timeinsec)
            assert response.status_code == 200
