import requests
import json
import logging
from content_utils import *
from utils import *
from library_utils import *

global SERVICE_ARR,TOTAL_DURATION_HRS,DELAY_BETWEEN_REQUESTS

"""
Edit this array to your requirement.
"""
#,'dvb://ac.2.4'
SERVICE_ARR=['dvb://ac.1.1']

"""
Total number of hours for which events need to be recorded.
"""
TOTAL_DURATION_HRS = 168

"""
Bookings up to this value are booked for recording.
"""
MAX_ALLOWED = 1000

"""
delay between each booking request in seconds.
"""
DELAY_BETWEEN_REQUESTS = 1

logging.basicConfig(filename='bulk_booking.log', filemode='w', level=logging.DEBUG)

@pytest.mark.bulk_booking
def test_perform_bulk_booking():
    print "\nPlease see 'bulk_booking.log' for booking status\n"
    logging.info('========================================================================')
    logging.info('START')
    logging.info('========================================================================')
    logging.info('Performing Bulk Booking for '+str(TOTAL_DURATION_HRS)+' hours, services:')
    logging.info(str(SERVICE_ARR))

    data = get_schedule_from_cmdc(SERVICE_ARR, TOTAL_DURATION_HRS)
    success_counter = 0
    failure_counter = 0
    error_messages = ["Failed Bookings:\n"]
    for service in data.keys():
        for content in data[service]:
            if success_counter+failure_counter > MAX_ALLOWED:
                logging.warn("Stopping further bookings, reached max booking limit : "+str(MAX_ALLOWED))
            body = {
                "contentInstanceId": content,
                "bookingType": "event"}
            response = call_ref_url('post', make_booking_url(),body)
            if (response.status_code != 201):
                error_messages.append(str(response.status_code)+" : "+str(content)+"\n")
                failure_counter += 1
            else:
                success_counter += 1
            sleep(DELAY_BETWEEN_REQUESTS)

    if failure_counter == 0:
        error_messages.append("None\n")

    logging.info("Success count : "+str(success_counter))
    logging.info("Failure count : "+str(failure_counter))
    logging.info("".join(error_messages))
    logging.info('========================================================================')
    logging.info('END')
    logging.info('========================================================================')
