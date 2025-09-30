/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : VWS
*  Task/Module Name    : MH_VWS
*  File Name           : vws_ref_error.h
*  Author              : Maudhuri Gautam
*  Originated          :
*
*  Description         : This file holds all error code related info common
*                      for ref module of both service provider and data provider
******************************************************************************/
#ifndef VWS_REF_ERROR_H_
#define VWS_REF_ERROR_H_

#define HTTP_STATUS_CODE_100    (100)
#define HTTP_STATUS_CODE_200    (200)
#define HTTP_STATUS_CODE_201    (201)
#define HTTP_STATUS_CODE_202    (202)
#define HTTP_STATUS_CODE_204    (204)
#define HTTP_STATUS_CODE_302    (302)
#define HTTP_STATUS_CODE_303    (303)
#define HTTP_STATUS_CODE_400    (400)
#define HTTP_STATUS_CODE_401    (401)
#define HTTP_STATUS_CODE_403    (403)
#define HTTP_STATUS_CODE_404    (404)
#define HTTP_STATUS_CODE_405    (405)
#define HTTP_STATUS_CODE_408    (408)
#define HTTP_STATUS_CODE_409    (409)
#define HTTP_STATUS_CODE_429    (429)
#define HTTP_STATUS_CODE_500    (500)
#define HTTP_STATUS_CODE_502    (502)
#define HTTP_STATUS_CODE_503    (503)
#define HTTP_STATUS_CODE_510    (510)
#define HTTP_STATUS_CODE_599    (599)


/* Error IDs -Start */
#define HTTP_204_ERROR_ID_NO_CONTENT                                    "NO_CONTENT_TO_SHOW"
#define HTTP_400_ERROR_ID_BAD_REQUEST                                   "BAD_REQUEST"
#define HTTP_400_ERROR_ID_CHANNEL_ID_CONTENT_INSTANCE_MISSING           "CHANNEL_ID_CONTENT_INSTANCE_MISSING"
#define HTTP_400_ERROR_ID_CHANNEL_ID_NOT_AVAILABLE                      "CHANNEL_ID_NOT_AVAILABLE"
#define HTTP_400_ERROR_ID_INSTANCE_ID_NOT_AVAIABLE                      "INSTANCE_ID_NOT_AVAILABLE"
#define HTTP_400_ERROR_ID_TRANSCODING_PROFILE_INVALID                   "TRANSCODING_PROFILE_INVALID"
#define HTTP_400_ERROR_ID_BAD_REQUEST_FORMAT_DISK                       "BAD_REQUEST_FORMAT_DISK"
#define HTTP_400_ERROR_ID_BAD_REQUEST_FACTORY_RESET                     "BAD_REQUEST_FACTORY_RESET"
#define HTTP_400_ERROR_ID_BAD_REQUEST_PIN_FORMAT_ERROR                  "BAD_REQUEST_PIN_FORMAT_ERROR"

#define HTTP_400_ERROR_ID_STANDBY_INVALID_MODE                          "INVALID_STANDBY_MODE"
#define HTTP_400_ERROR_ID_STANDBY_INVALID_START_TIME                    "INVALID_STANDBY_START_TIME"
#define HTTP_400_ERROR_ID_STANDBY_INVALID_END_TIME                      "INVALID_STANDBY_END_TIME"
#define HTTP_400_ERROR_ID_STANDBY_INVALID_WARNING_PERIOD                "INVALID_STANDBY_WARNING_PERIOD"
#define HTTP_400_ERROR_ID_STANDBY_INVALID_INACTIVE_PERIOD               "INVALID_STANDBY_INACTIVE_PERIOD"
#define HTTP_400_ERROR_ID_STANDBY_EQUAL_START_END_TIME                  "STANDBY_START_END_TIME_EQUAL"
#define HTTP_400_ERROR_ID_STANDBY_OPERATING_INACTIVE_PERIOD_CONFLICT    "STANDBY_OPERATING_INACTIVE_PERIOD_CONFLICT"
#define HTTP_400_ERROR_ID_STANDBY_INACTIVITY_WARNING_PERIOD_CONFLICT    "STANDBY_INACTIVITY_WARNING_PERIOD_CONFLICT"

#define HTTP_400_ERROR_ID_EXCEEDS_ACTIVE_TUNER_AVAILABILITY             "EXCEEDS_ACTIVE_TUNER_AVAILABILITY"
#define HTTP_400_ERROR_ID_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT            "EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT"
#define HTTP_400_ERROR_ID_FRONTEND_CONFIG_FAILED                        "FRONTEND_CONFIG_FAILED"
#define HTTP_400_ERROR_ID_EXCEEDS_MAXIMUM_PROFILE_SUPPORT               "EXCEEDS_MAXIMUM_PROFILE_SUPPORT"

#define HTTP_401_ERROR_ID_NOT_ENTITLED                                  "NOT_ENTITLED"
#define HTTP_401_ERROR_ID_GEO_LOCATION_ERROR                            "GEO_LOCATION_ERROR"

#define HTTP_403_ERROR_ID_PIN_INVALID                                   "FORBIDDEN_REASON_PIN_INVALID"
#define HTTP_403_ERROR_ID_PIN_MAX_RETRIES_EXCEEDED                      "FORBIDDEN_REASON_PIN_MAX_RETRIES_EXCEEDED"
#define HTTP_403_ERROR_ID_PIN_FORMAT_ERROR                              "FORBIDDEN_REASON_PIN_FORMAT_ERROR"
#define HTTP_403_ERROR_ID_QUOTA_LIMIT_REACHED                           "FORBIDDEN_REASON_QUOTA_LIMIT_REACHED"
#define HTTP_403_ERROR_ID_BOOKING_NOT_AUTHORIZED                        "FORBIDDEN_REASON_BOOKING_NOT_AUTHORIZED"
#define HTTP_403_ERROR_ID_RECORDING_NOT_AUTHORIZED                      "FORBIDDEN_REASON_RECORDING_NOT_AUTHORIZED"
#define HTTP_403_ERROR_ID_CHANNEL_NOT_AUTHORIZED                        "FORBIDDEN_REASON_CHANNEL_NOT_AUTHORIZED"
#define HTTP_403_ERROR_ID_DISK_SPACE_NOT_AVAILABLE                      "FORBIDDEN_REASON_DISK_SPACE_NOT_AVAILABLE"
#define HTTP_403_ERROR_ID_RESOURCE_ALREADY_EXIST                        "FORBIDDEN_REASON_RESOURCE_ALREADY_EXIST"
#define HTTP_403_ERROR_ID_METADATA_MISSING                              "FORBIDDEN_REASON_METADATA_MISSING"
#define HTTP_403_ERROR_ID_SYSTEM_NOT_READY                              "FORBIDDEN_REASON_SYSTEM_NOT_READY"
#define HTTP_403_ERROR_ID_INTERNAL_SERVER_ERROR                         "FORBIDDEN_REASON_INTERNAL_SERVER_ERROR"
#define HTTP_403_ERROR_ID_NOT_SUBSCRIBED                                "FORBIDDEN_REASON_NOT_SUBSCRIBED"
#define HTTP_403_ERROR_ID_PVR_NOT_SUBSCRIBED                            "FORBIDDEN_REASON_PVR_NOT_SUBSCRIBED"
#define HTTP_403_ERROR_ID_TIME_NOT_AVAILABLE                            "FORBIDDEN_REASON_TIME_NOT_AVAILABLE"
#define HTTP_403_ERROR_ID_MAX_BOOKINGS_REACHED                          "FORBIDDEN_REASON_MAX_BOOKINGS_REACHED"
#define HTTP_403_ERROR_ID_PURCHASE_REQUIRED                             "FORBIDDEN_REASON_PURCHASE_REQUIRED"
#define HTTP_403_ERROR_ID_STORAGE_NOT_AVAILABLE                         "FORBIDDEN_REASON_STORAGE_NOT_AVAILABLE"
#define HTTP_403_ERROR_ID_OPERATION_NOT_SUPPORTED                       "FORBIDDEN_REASON_OPERATION_NOT_SUPPORTED"
#define HTTP_403_ERROR_ID_CONTENT_NOT_AVAILABLE                         "FORBIDDEN_REASON_CONTENT_NOT_AVAILABLE"
#define HTTP_403_ERROR_ID_CA_ERROR                                      "FORBIDDEN_REASON_CA_ERROR"
#define HTTP_403_ERROR_ID_CARD_NOT_PAIRED                               "FORBIDDEN_REASON_CARD_NOT_PAIRED"
#define HTTP_403_ERROR_ID_CARD_NOT_INSERTED                             "FORBIDDEN_REASON_CARD_NOT_INSERTED"
#define HTTP_403_ERROR_ID_MAX_STREAMING_SESSIONS_REACHED                "FORBIDDEN_REASON_MAX_STREAMING_SESSIONS_REACHED"
#define HTTP_403_ERROR_ID_MAX_TRANSFER_SESSIONS_REACHED                 "FORBIDDEN_REASON_MAX_TRANSFER_SESSIONS_REACHED"
#define HTTP_403_ERROR_ID_TRANSCODING_NOT_ALLOWED_BY_CONTENT_PROVIDER   "FORBIDDEN_REASON_TRANSCODING_NOT_ALLOWED_BY_CONTENT_PROVIDER"
#define HTTP_403_ERROR_ID_HDD_DISCONNECTED                              "FORBIDDEN_REASON_HDD_DISCONNECTED"

#define HTTP_404_ERROR_ID_RESOURCE_NOT_FOUND                            "RESOURCE_NOT_FOUND"

#define HTTP_405_ERROR_ID_METHOD_NOT_ALLOWED                            "METHOD_NOT_ALLOWED"

#define HTTP_409_ERROR_ID_CONFLICT_DETECTED                             "CONFLICT_DETECTED"

#define HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR                         "INTERNAL_SERVER_ERROR"
#define HTTP_500_ERROR_ID_NETWORK_TYPE_ERROR                            "NETWORK_TYPE_ERROR"
#define HTTP_500_ERROR_ID_CONCURENCY_LIMIT_EXCEEDED                     "CONCURENCY_LIMIT_EXCEEDED"
#define HTTP_500_ERROR_ID_SESSION_RECREATION_REQUIRED                   "SESSION_RECREATION_REQUIRED"
#define HTTP_500_ERROR_ID_FORMAT_FAILED                                 "INTERNAL_SERVER_ERROR_FORMAT_FAILED"
#define HTTP_500_ERROR_ID_RESET_FACTORY_FAILED                          "INTERNAL_SERVER_ERROR_RESET_FACTORY"
/* Error IDs -End */

/* Error Texts - Start */
#define HTTP_204_ERROR_TEXT_NO_CONTENT                                  "The server has successfully fulfilled the request and that there is no additional content to send in the response payload body"
#define HTTP_400_ERROR_TEXT_BAD_REQUEST                                 "The server is unable to process this request because a required parameter is either missing or malformed"
#define HTTP_400_ERROR_TEXT_CHANNEL_ID_CONTENT_INSTANCE_MISSING         "Cannot create PlaySession due to missing 'channelId' or 'contentInstanceId' in the request"
#define HTTP_400_ERROR_TEXT_CHANNEL_ID_NOT_AVAILABLE                    "The requested channel id is not recognized by  the system"
#define HTTP_400_ERROR_TEXT_INSTANCE_ID_NOT_AVAILABLE                   "The requested instance id is not recognized by the system"
#define HTTP_400_ERROR_TEXT_TRANSCODING_PROFILE_INVALID                 "The Transcoding Profile is incorrect"
#define HTTP_400_ERROR_TEXT_FORMAT_DISK_BAD_PARAM                       "Format Disk failed because of wrong path/payload"
#define HTTP_400_ERROR_TEXT_FACTORY_RESET_BAD_PARAM                     "Factory Reset failed because of wrong/unnecessary path/payload"
#define HTTP_400_ERROR_TEXT_BAD_REQUEST_PIN_FORMAT_ERROR                "The entered PIN does not meet required format.PIN length exceeds max allowed length"

#define HTTP_400_ERROR_TEXT_STANDBY_INVALID_MODE                        "Entered Standby mode is invalid"
#define HTTP_400_ERROR_TEXT_STANDBY_INVALID_START_TIME                  "Entered start time for auto standby settings is invalid"
#define HTTP_400_ERROR_TEXT_STANDBY_INVALID_END_TIME                    "Entered end time for auto standby settings is invalid"
#define HTTP_400_ERROR_TEXT_STANDBY_INVALID_WARNING_PERIOD              "Entered warning period for auto standby settings is invalid"
#define HTTP_400_ERROR_TEXT_STANDBY_INVALID_INACTIVE_PERIOD             "Entered inactive period for auto standby settings is invalid"
#define HTTP_400_ERROR_TEXT_STANDBY_EQUAL_START_END_TIME                "Same start and end time entered for auto standby settings"
#define HTTP_400_ERROR_TEXT_STANDBY_OPERATING_INACTIVE_PERIOD_CONFLICT  "Operating period entered for auto standby is conflicting with entered inactive period"
#define HTTP_400_ERROR_TEXT_STANDBY_INACTIVITY_WARNING_PERIOD_CONFLICT  "Warning period entered for auto standby is conflicting with entered inactive period"

#define HTTP_400_ERROR_TEXT_EXCEEDS_ACTIVE_TUNER_AVAILABILITY           "Entered active number of tuners are more than supported"
#define HTTP_400_ERROR_TEXT_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT          "Entered number of recordings are more than supported"
#define HTTP_400_ERROR_TEXT_FRONTEND_CONFIG_FAILED                      "Entered frontend config is invalid"
#define HTTP_400_ERROR_TEXT_EXCEEDS_MAXIMUM_PROFILE_SUPPORT             "Entered number of profiles are more than supported"

#define HTTP_401_ERROR_TEXT_NOT_ENTITLED                                "The household is not entitled for the channel or content"
#define HTTP_401_ERROR_TEXT_GEO_LOCATION_ERROR                          "Access not allowed from this device's geographical location"

#define HTTP_403_ERROR_TEXT_PIN_INVALID                                 "The pin value is incorrect. See data.retriesLeft for the number of remaining attempts"
#define HTTP_403_ERROR_TEXT_PIN_MAX_RETRIES_EXCEEDED                    "An incorrect pin value has been tried too many times. Wait data.timeLeft seconds before retrying"
#define HTTP_403_ERROR_TEXT_PIN_FORMAT_ERROR                            "The newPin supplied does not meet the required PIN format. See data.serverErrorCode for a more specific code and displayMessage for a UI presentable reason string"
#define HTTP_403_ERROR_TEXT_QUOTA_LIMIT_REACHED                         "The household has already got the maximum number of registered devices allowed by the quota"
#define HTTP_403_ERROR_TEXT_BOOKING_NOT_AUTHORIZED                      "The client is not authorized to make the booking"
#define HTTP_403_ERROR_TEXT_RECORDING_NOT_AUTHORIZED                    "The event is not authorized for recording"
#define HTTP_403_ERROR_TEXT_CHANNEL_NOT_AUTHORIZED                      "The channel to which the event belongs is not authorized"
#define HTTP_403_ERROR_TEXT_DISK_SPACE_NOT_AVAILABLE                    "Disk space is not available, increase disk space or delete some of the recordings"
#define HTTP_403_ERROR_TEXT_RESOURCE_ALREADY_EXIST                      "The event is already booked"
#define HTTP_403_ERROR_TEXT_METADATA_MISSING                            "The system cannot find the metadata for the event specified in the booking request"
#define HTTP_403_ERROR_TEXT_SYSTEM_NOT_READY                            "The system is not yet ready to accept requests"
#define HTTP_403_ERROR_TEXT_INTERNAL_SERVER_ERROR                       "Internal server error occurred. Client should retry"
#define HTTP_403_ERROR_TEXT_NOT_SUBSCRIBED                              "The client is not subscribed to this feature"
#define HTTP_403_ERROR_TEXT_PVR_NOT_SUBSCRIBED                          "The client is not subscribed to PVR functionality"
#define HTTP_403_ERROR_TEXT_TIME_NOT_AVAILABLE                          "The system time is not yet set"
#define HTTP_403_ERROR_TEXT_MAX_BOOKINGS_REACHED                        "The maximum number of bookings has been reached"
#define HTTP_403_ERROR_TEXT_PURCHASE_REQUIRED                           "The content needs to be purchased before booking"
#define HTTP_403_ERROR_TEXT_STORAGE_NOT_AVAILABLE                       "Storage not attached for making a booking"
#define HTTP_403_ERROR_TEXT_OPERATION_NOT_SUPPORTED                     "The operation is not supported"
#define HTTP_403_ERROR_TEXT_CONTENT_NOT_AVAILABLE                       "Provided content is either un-available or invalid"
#define HTTP_403_ERROR_TEXT_CA_ERROR                                    "CA Error"
#define HTTP_403_ERROR_TEXT_CARD_NOT_PAIRED                             "Inserted card not paired with the Set Top Box."
#define HTTP_403_ERROR_TEXT_CARD_NOT_INSERTED                           "No card inserted."
#define HTTP_403_ERROR_TEXT_MAX_STREAMING_SESSIONS_REACHED              "The maximum number of supported streaming sessions"
#define HTTP_403_ERROR_TEXT_MAX_TRANSFER_SESSIONS_REACHED               "The maximum number of supported transfer sessions"
#define HTTP_403_ERROR_TEXT_TRANSCODING_NOT_ALLOWED_BY_CONTENT_PROVIDER "Transcoding is not allowed by content provider"
#define HTTP_403_ERROR_TEXT_HDD_DISCONNECTED                          "HDD not connected or mounted properly"

#define HTTP_404_ERROR_TEXT_RESOURCE_NOT_FOUND                        "The server has not found anything matching the Request-URI"

#define HTTP_405_ERROR_TEXT_METHOD_NOT_ALLOWED                        "The request method is not supported"

#define HTTP_409_ERROR_TEXT_CONFLICT_DETECTED                         "Conflicts occured due to Resource available"
#define HTTP_409_ERROR_TEXT_CONFLICT_DETECTED_FOR_CURRENT_REQUEST     "Conflicts occured for the current state of the request"

#define HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR                     "Internal server error"
#define HTTP_500_ERROR_TEXT_NETWORK_TYPE_ERROR                        "It is not possible to play this content on the devices current network"
#define HTTP_500_ERROR_TEXT_CONCURENCY_LIMIT_EXCEEDED                 "There are already the maximum number of devices in the household streaming content"
#define HTTP_500_ERROR_TEXT_SESSION_RECREATION_REQUIRED               "This session is no longer valid, however the client may try to create a new session to consume the content"
#define HTTP_500_ERROR_TEXT_FORMAT_FAILED                             "Format Failed due to internal server error"
#define HTTP_500_ERROR_TEXT_RESET_FACTORY_FAILED                      "Reset Factory due to internal server error"
/* Error Texts - End */

/*Generic response error*/
#define HTTP_500_ERROR_JSON_RESP  "{\"id\": \""HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR"\", \"errors\": [ \""HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR" \"] }"

#endif /* VWS_REF_ERROR_H_ */

