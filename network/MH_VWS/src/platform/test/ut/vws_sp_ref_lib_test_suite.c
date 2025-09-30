#include "vws_test_internal.h"
#include "type.h"
#include <fcntl.h>

/************** PATH *************/
#define REF_LIB_BOOKINGS_URL                                "/agg/library/bookings/PEL:PVR://64"
#define REF_LIB_SERIES_DELETE_PROGID_URL                    "/agg/library/bookings/PEL:PVR://64/season"
#define REF_LIB_SERIES_DELETE_SIGNUPID_URL                  "/agg/library/bookings/GCL:seriesid://303~signupid://6~~/season"
#define REF_LIB_TBR_RECURRENCE_DELETE_SIGNUPID_URL          "/agg/library/bookings/GCL:seriesid://0~signupid://6~~/season"
#define REF_LIB_BOOKINGS_INVALID_URL                        "/agg/libraryxxx/bookings/PEL:PVR://64"
#define REF_LIB_BOOK_URL                                    "/agg/library/bookings"
#define REF_LIB_TRANSCODE_BOOK_URL                          "/agg/library/transcodebookings"
#define REF_LIB_TRANSCODE_BOOK_INVALID_URL                  "/agg/library/xyz"
#define REF_LIB_REMINDER_URL                                "/agg/library/reminders"
#define REF_LIB_TRANSCODE_DELETE_URL                        "/agg/library/transcodebookings/PEL%3APVR%3A%2F%2F3221225473"
#define REF_LIB_TRANSCODE_DELETE_INVALID_URL                "/agg/library/xyz/PEL%3APVR%3A%2F%2F3221225473"
#define REF_LIB_TRANSCODE_DELETE_MISSING_IDENTIFIER_URL     "/agg/library/transcodebookings/"
#define REF_LIB_PLANNER_URL                                 "/agg/library/planner"
#define REF_LIB_STOP_RECORD_URL                             "/agg/library/bookings/recordingState/inProgress/PEL:PVR://64"
#define REF_LIB_DELETE_REMINDER_URL                         "/agg/library/reminders/PEL%3APVR%3A%2F%2F2235"
#define REF_LIB_SERIES_DELETE_PROGID_WITH_REMINDER_URL      "/agg/library/reminders/PEL%3APVR%3A%2F%2F2235/season"
#define REF_LIB_SERIES_DELETE_SIGNUPID_WITH_REMINDER_URL    "/agg/library/reminders/GCL:seriesid://303~signupid://6~~/season"
#define REF_LIB_REMINDER_INVALID_URL                        "/agg/libraryxxx/reminders/PEL%3APVR%3A%2F%2F2235"
#define REF_LIB_PAUSE_PDL_URL                               "/agg/library/bookings/downloadingState/inProgress/PEL:PVR://64"
#define REF_LIB_RETAIN_BOOKING_INVALID_URL                  "/agg/library/bookings/PEL:PVR://64/INVALID_PATH"
#ifdef ENABLE_SYNC_AND_GO
#define REF_LIB_UPDATE_QUEUE_POS_VALID_URL                  "/agg/library/transcodebookings/PEL:PVR://3221225478/queuePosition"
#define REF_LIB_UPDATE_QUEUE_POS_INVALID_URL                "/agg/library/transcodeBook/PEL:PVR://3221225478/queuePosition"
#endif

#define REF_LIB_SERIES_TRANSCODE_DELETE_SIGNUPID_URL        \
                "/agg/library/transcodebookings/GCL:seriesid://303~signupid://3221225478~~/season"
#define REF_LIB_SERIES_TRANSCODE_DELETE_TRANSID_URL        \
                    "/agg/library/transcodebookings/PEL:PVR://3221225478/season"

/************** QUERY *************/
#define REF_LIB_SERIES_DELETE_OPTION_SEASON             "deleteSeasonOption=season"
#define REF_LIB_SERIES_DELETE_OPTION_BOOKINGS           "deleteSeasonOption=seasonBookings"

#define REF_LIB_SERIES_TRANSCODE_DELETE_OPTION_SEASON     "deleteTranscodeSeasonOption=season"
#define REF_LIB_SERIES_TRANSCODE_DELETE_OPTION_BOOKINGS   "deleteTranscodeSeasonOption=seasonBookings"
#define REF_LIB_SERIES_TRANSCODE_DELETE_OPTION_INVALID    "deleteTranscodeSeasonOption=INVALID"

/************** PAYLOAD *************/
#define REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM     "{ \
                                        \"contentInstanceId\":\"dvb://a603.1.1f4;405C~dvb://a603.1.1f4;405C\",  \
                                        \"bookingType\":\"event\"  \
                                    }"
#define REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM_WITH_COLON "{ \"contentInstanceId\":\"1:1234567890000\", \"bookingType\":\"event\" }"
#define REF_LIB_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM     "{  \
                                        \"contentInstanceId\":\"dvb://a603.1.1f4;405C~dvb://a603.1.1f4;405C\",  \
                                        \"bookingType\":\"event\",  \
                                        \"conflictDetectOption\":\"none\"}"
#define REF_LIB_BOOKING_PAYLOAD_WITH_WRONG_BOOKING_TYPE     "{  \
                                            \"contentInstanceId\":\"dvb://a603.1.1f4;405C~dvb://a603.1.1f4;405C\",  \
                                            \"bookingType\":\"schedule\"  \
                                        }"
#define REF_LIB_BOOKING_PAYLOAD_WITH_WRONG_CONTENT_ID     "{  \
                                            \"contentInstanceId\":\"xxx://a603.1.1f4;405C~yyy://a603.1.1f4;405C\",  \
                                            \"bookingType\":\"schedule\"  \
                                        }"
#define REF_LIB_BOOKING_PAYLOAD_WITH_OUT_CONTENT_ID     "{ \"bookingType\":\"event\" }"


#define REF_LIB_TBR_BOOKING_PAYLOAD_MANDATORY_PRM     "{ \
                                        \"bookingType\":\"manual\",  \
                                        \"startDateTime\":\"2018-06-17T13:50:00Z\", \
                                        \"endDateTime\":\"2018-06-17T14:00:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.69\" \
                                    }"

#define REF_LIB_TBR_ONCE_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM     "{ \
                                        \"bookingType\":\"manual\",  \
                                        \"startDateTime\":\"2018-06-17T17:00:00Z\", \
                                        \"endDateTime\":\"2018-06-17T18:00:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.65\", \
                                        \"conflictDetectOption\" :\"none\", \
                                        \"recurrance\" :\"single\"}"

#define REF_LIB_TBR_RECURRENCE_DAILY_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM     "{ \
                                        \"bookingType\":\"manual\",  \
                                        \"startDateTime\":\"2018-06-17T15:50:00Z\", \
                                        \"endDateTime\":\"2018-06-17T18:40:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.65\", \
                                        \"conflictDetectOption\" :\"none\", \
                                        \"recurrance\" :\"day\"}"

#define REF_LIB_TBR_RECURRENCE_WEEKLY_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM     "{ \
                                        \"bookingType\":\"manual\",  \
                                        \"startDateTime\":\"2018-06-17T18:50:00Z\", \
                                        \"endDateTime\":\"2018-06-17T19:20:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.65\", \
                                        \"conflictDetectOption\" :\"none\", \
                                        \"recurrance\" :\"week\"}"

#define REF_LIB_TBR_RECURRENCE_WEEKEND_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM     "{ \
                                        \"bookingType\":\"manual\", \
                                        \"startDateTime\":\"2018-06-17T13:50:00Z\", \
                                        \"endDateTime\":\"2018-06-17T14:00:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.65\", \
                                        \"conflictDetectOption\" :\"none\", \
                                        \"recurrance\" :\"weekend\"}"

#define REF_LIB_TBR_RECURRENCE_MON_TO_FRI_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM     "{ \
                                        \"bookingType\":\"manual\", \
                                        \"startDateTime\":\"2018-05-17T13:50:00Z\", \
                                        \"endDateTime\":\"2018-05-17T14:00:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.65\", \
                                        \"conflictDetectOption\" :\"none\", \
                                        \"recurrance\" :\"weekday\"}"

#define REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE   "{  \
                                        \"startDateTime\":\"2018-06-17T13:50:00Z\", \
                                        \"endDateTime\":\"2018-06-17T14:00:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.65\", \
                                        \"recurrance\" :\"week\"}"

#define REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_CHANNEL_ID     "{  \
                                        \"bookingType\":\"manual\" ,\
                                        \"startDateTime\":\"2018-06-17T13:50:00Z\", \
                                        \"endDateTime\":\"2018-06-17T14:00:00Z\", \
                                        \"recurrance\" :\"week\" \
                                        }"

#define REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_STARTDATETIME     "{ \
                                        \"bookingType\":\"manual\", \
                                        \"endDateTime\":\"2018-06-17T14:00:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.65\", \
                                        \"recurrance\" :\"week\" \
                                        }"

#define REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_ENDDATETIME      "{ \
                                        \"bookingType\":\"manual\", \
                                        \"startDateTime\":\"2018-06-17T14:00:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.73\", \
                                        \"recurrance\" :\"weekend\" \
                                        }"

#define REF_LIB_TBR_BOOKING_PAYLOAD_WITH_INVALID_DURATION    "{ \
                                        \"bookingType\":\"manual\",  \
                                        \"startDateTime\":\"2018-06-17T09:50:00Z\", \
                                        \"endDateTime\":\"2018-06-17T08:00:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.73\", \
                                        \"recurrance\" :\"week\" \
                                        }"

#define REF_LIB_TBR_BOOKING_PAYLOAD_WITH_SAME_START_AND_END_DATE_TIME    "{ \
                                        \"bookingType\":\"manual\",  \
                                        \"startDateTime\":\"2018-06-17T09:50:00Z\", \
                                        \"endDateTime\":\"2018-06-17T09:50:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.73\", \
                                        \"recurrance\" :\"week\" \
                                        }"

#define REF_LIB_TBR_BOOKING_PAYLOAD_WITH_INVALID_RECURRANCE   "{ \
                                        \"bookingType\":\"manual\",  \
                                        \"startDateTime\":\"2018-06-17T12:50:00Z\", \
                                        \"endDateTime\":\"2018-06-17T13:00:00Z\", \
                                        \"channelId\" :\"dvb://a2.29.71\", \
                                        \"recurrance\":\"xxx\" \
                                    }"

#define REF_LIB_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE     "{ \"contentInstanceId\":\"dvb://a603.1.1f4;405C~dvb://a603.1.1f4;405C\" }"
#define REF_LIB_TRANSCODE_BOOKING_PAYLOAD                       "{ \"bookingType\":\"event\",\
                                                                   \"bookingId\":\"PEL:PVR://1\",\
                                                                   \"transcodeProfileId\":\"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps\"\
                                                                 }"
#define REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_BOOKING_TYPE_VOD                       "{ \"bookingType\":\"vod\",\
                                                                   \"bookingId\":\"PEL:PVR://1\",\
                                                                   \"transcodeProfileId\":\"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps\"\
                                                                 }"
#define REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_OUT_BOOKING_ID   "{ \"bookingType\":\"event\",\
                                                                   \"transcodeProfileId\":\"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps\"\
                                                                 }"
#define REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITHOUT_BOOKING_TYPE   "{ \"bookingId\":\"PEL:PVR://1\",\
                                                                    \"transcodeProfileId\":\"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps\"\
                                                                }"
#define REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_WRONG_PROFILE_ID   "{ \"bookingType\":\"event\",\
                                                                    \"bookingId\":\"PEL:PVR://1\",\
                                                                    \"transcodeProfileId\":\"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x72_25FPS_16X9_2048Kbps\"\
                                                                    }"
#define REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_AUDIO            "{ \"bookingType\":\"event\",\
                                                                   \"bookingId\":\"PEL:PVR://1\",\
                                                                   \"transcodeProfileId\":\"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps\",\
                                                                   \"audioLanguages\":[\"eng\"]\
                                                                 }"
#define REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_AUDIOS           "{ \"bookingType\":\"event\",\
                                                                   \"bookingId\":\"PEL:PVR://1\",\
                                                                   \"transcodeProfileId\":\"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps\",\
                                                                   \"audioLanguages\":[\"eng\",\"swe\",\"fin\"]\
                                                                 }"
#define REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_INVALID_AUDIO    "{ \"bookingType\":\"event\",\
                                                                   \"bookingId\":\"PEL:PVR://1\",\
                                                                   \"transcodeProfileId\":\"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps\",\
                                                                   \"audioLanguages\":[\"123\",\"sw\",\"finn\"]\
                                                                 }"
#define REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_WRONG_AUDIO_PARAM_NAME    "{ \"bookingType\":\"event\",\
                                                                            \"bookingId\":\"PEL:PVR://1\",\
                                                                            \"transcodeProfileId\":\"Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps\",\
                                                                            \"aduioLanugage\":[\"eng\",\"swe\",\"fin\"]\
                                                                          }"
#define REF_LIB_SEASON_BOOKING_PAYLOAD_WITH_WRONG_CONTENT_ID     "{  \
                                            \"contentInstanceId\":\"xxx://a603.1.1f4;405C\",  \
                                            \"bookingType\":\"season\"  \
                                        }"
#define REF_LIB_SEASON_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM     "{  \
                                        \"contentInstanceId\":\"dvb://a603.1.1f4;405C~dvb://a603.1.1f4;405C\",  \
                                        \"bookingType\":\"season\",  \
                                        \"conflictDetectOption\":\"none\"}"
#define REF_LIB_SEASON_BOOKING_PAYLOAD_MANDATORY_PRM     "{ \
                                        \"contentInstanceId\":\"dvb://a603.1.1f4;405C~dvb://a603.1.1f4;405C\",  \
                                        \"bookingType\":\"season\"  \
                                    }"
#define REF_LIB_UPDATE_BOOKING_PROPERTIES_PAYLOAD_VALID "{\"op\" : \"replace\",\"bookingProperties\" : [ {\"keep\" : true} ]}"

#ifdef ENABLE_SYNC_AND_GO
#define REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_VALID     "{ \
                                        \"queuePosition\":5  \
                                    }"

#define REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_INVALID     "{ \
                                        \"queuePos\":5  \
                                    }"

#define REF_LIB_SERIES_TRANSCODE_BOOKING_VALID_PAYLOAD  "{ \
    \"bookingType\": \"season\", \
    \"bookingId\": \"GCL:seriesid://452~signupid://3~~\", \
    \"transcodeProfileId\": \"Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps\", \
    \"audioLanguages\": [\"mor\"], \
    \"subtitleLanguages\": [\"sub\"]\
}"

#define REF_LIB_SERIES_TRANSCODE_BOOKING_INVALID_PAYLOAD  "{ \
    \"bookingType\": \"season\", \
    \"bookingId\": \"PEL:PVR://1\", \
    \"transcodeProfileId\": \"Profile_AVC_BP_L4_AAC_ADTS_HE_720x576_25FPS_16X9_2048Kbps\", \
    \"audioLanguages\": [\"mor\"], \
    \"subtitleLanguages\": [\"sub\"]\
}"

#endif

#define REF_LIB_VOD_BOOKING_PAYLOAD_WITH_ALL_DATA     "{  \
                                        \"contentInstanceId\": \"TITL2020160516000000~ODMD1601010001651798\", \
                                        \"bookingType\":\"vod\", \
                                        \"conflictDetectOption\" :\"none\", \
                                        \"targetDevices\": [\"427622472700\"], \
                                        \"vodBooking\":{ \
                                            \"title\": \"VOD Booking\", \
                                            \"media\":[{\"uri\":\"http://s3-ap-southeast-1.amazonaws.com/chandravod/stage/poster/IVPSTB_STB_16A5B_p_IVP_LAND_432x243_2018723_85853.webp\"}], \
                                            \"parentalRating\": {\"name\":\"NAME\", \"value\": 123}, \
                                            \"duration\": 299998, \
                                            \"synopsis\": {\"short\":\"Russian Free cartoon_Short\", \"long\":\"Russian Free cartoon_Long\"}, \
                                            \"audioLanguages\":[\"Lang1\", \"Lang2\"], \
                                            \"genres\": [{\"name\":\"genre1\"}], \
                                            \"productionYear\":2018, \
                                            \"credits\":[{}] \
                                            } \
                                        }"

#define REF_LIB_VOD_BOOKING_PAYLOAD_WITH_OUT_CONTENT_ID     "{  \
                                        \"bookingType\":\"vod\", \
                                        \"conflictDetectOption\" :\"none\", \
                                        \"targetDevices\": [\"427622472700\"], \
                                        \"vodBooking\":{ \
                                            \"title\": \"VOD Booking\", \
                                            \"media\":[{\"uri\":\"http://s3-ap-southeast-1.amazonaws.com/chandravod/stage/poster/IVPSTB_STB_16A5B_p_IVP_LAND_432x243_2018723_85853.webp\"}], \
                                            \"parentalRating\": {\"name\":\"NAME\", \"value\": 123}, \
                                            \"duration\": 299998, \
                                            \"synopsis\": {\"short\":\"Russian Free cartoon_Short\", \"long\":\"Russian Free cartoon_Long\"}, \
                                            \"audioLanguages\":[\"Lang1\", \"Lang2\"], \
                                            \"genres\": [{\"name\":\"genre1\"}], \
                                            \"productionYear\":2018, \
                                            \"credits\":[{}] \
                                            } \
                                        }"

#define REF_LIB_VOD_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE     "{  \
                                        \"contentInstanceId\": \"TITL2020160516000000~ODMD1601010001651798\", \
                                        \"conflictDetectOption\" :\"none\", \
                                        \"targetDevices\": [\"427622472700\"], \
                                        \"vodBooking\":{ \
                                            \"title\": \"VOD Booking\", \
                                            \"media\":[{\"uri\":\"http://s3-ap-southeast-1.amazonaws.com/chandravod/stage/poster/IVPSTB_STB_16A5B_p_IVP_LAND_432x243_2018723_85853.webp\"}], \
                                            \"parentalRating\": {\"name\":\"NAME\", \"value\": 123}, \
                                            \"duration\": 299998, \
                                            \"synopsis\": {\"short\":\"Russian Free cartoon_Short\", \"long\":\"Russian Free cartoon_Long\"}, \
                                            \"audioLanguages\":[\"Lang1\", \"Lang2\"], \
                                            \"genres\": [{\"name\":\"genre1\"}], \
                                            \"productionYear\":2018, \
                                            \"credits\":[{}] \
                                            } \
                                        }"


/**
 *  Unit test cases for "/agg/library/bookings" uri patterns of the REF apis.
 *
 * "bookings" uri patterns:
 *------------------------
 * url pattern 1 : DELETE: "/agg/library/bookings/{booking_id}"
 *
 */

static void resetCallbackDefaults();

CU_TestInfo ref_lib_test_suites[] = { {
        "01 - REF BOOKINGS DELETE - Request Process API -- delete a booking",
        Test_01_01_REF_LIB}, {
        "02 - REF DEVICES PLAYOUT - Request Process API -- invalid booking id",
        Test_01_02_REF_LIB}, {
        "03 - REF DEVICES PLAYOUT - Request Process API -- wrong url",
        Test_01_03_REF_LIB}, {
        "04 - REF BOOKINGS POST - Request Process API -- mandatory param missing(contentInstanceId)",
        Test_01_04_REF_LIB},{
        "05 - REF BOOKINGS POST - Request Process API -- mandatory param missing(bookingType)",
        Test_01_05_REF_LIB},{
        "06 - REF BOOKINGS POST - Request Process API -- invalid path",
        Test_01_06_REF_LIB},{
        "07 - REF BOOKINGS POST - Request Process API -- invalid bookingtype value",
        Test_01_07_REF_LIB},{
        "08 - REF BOOKINGS POST - Request Process API -- valid info",
        Test_01_08_REF_LIB},{
        "09 - REF BOOKINGS POST - Request Process API -- valid info and optional params",
        Test_01_09_REF_LIB},{
        "10 - REF REMINDERS POST - Request Process API -- valid info",
        Test_01_10_REF_LIB},{
        "11 - REF REMINDERS POST - Request Process API -- mandatory param missing(contentInstanceId)",
        Test_01_11_REF_LIB},{
        "12 - REF REMINDERS POST - Request Process API -- mandatory param missing(bookingType)",
        Test_01_12_REF_LIB},{
        "13 - REF REMINDERS POST - Request Process API -- invalid path",
        Test_01_13_REF_LIB},{
        "14 - REF REMINDERS POST - Request Process API -- invalid bookingtype value",
        Test_01_14_REF_LIB},{
        "15 - REF REMINDERS POST - Request Process API -- invalid content id value",
        Test_01_15_REF_LIB},{
        "16 - REF REMINDERS POST - Request Process API -- invalid method",
        Test_01_16_REF_LIB},
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        {"17 - REF BOOKINGS POST - Request Process API -- transcode booking",
        Test_01_17_REF_LIB},
#endif
        {"18 - REF BOOKINGS POST - Request Process API -- transcode booking without booking id",
        Test_01_18_REF_LIB},{
        "19 - REF REMINDERS POST - Request Process API -- not future event",
        Test_01_19_REF_LIB},{
        "20 - REF TRANSCODE BOOKINGS DELETE - Request Process API -- delete a transcode item",
        Test_01_20_REF_LIB},{
        "21 - REF TRANSCODE BOOKINGS DELETE - Request Process API -- delete a transcode item using wrong method",
        Test_01_21_REF_LIB},{
        "22 - REF TRANSCODE BOOKINGS DELETE - Request Process API -- delete a transcode item using wrong url",
        Test_01_22_REF_LIB},{
        "23 - REF TRANSCODE BOOKINGS DELETE - Request Process API -- delete a transcode item without content identifier",
        Test_01_23_REF_LIB},{
        "24 - REF TRANSCODE BOOKINGS DELETE - Request Process API -- delete a transcode item without response call back method",
        Test_01_24_REF_LIB}, {
        "25 - REF REMINDER - Request Process API -- method not allowed",
        Test_01_25_REF_LIB},
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        {"26 - REF BOOKINGS POST - Request Process API -- transcode booking with audio",
        Test_01_26_REF_LIB},{
        "27 - REF BOOKINGS POST - Request Process API -- transcode booking with audios",
        Test_01_27_REF_LIB},
#endif
        {"28 - REF BOOKINGS POST - Request Process API -- transcode booking with invalid audio",
        Test_01_28_REF_LIB},
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        {"29 - REF BOOKINGS POST - Request Process API -- transcode booking with wrong audioLanguages param name",
        Test_01_29_REF_LIB},
#endif
        {"30 - REF TRANSCODE BOOKINGS POST - Request Process API -- transcode booking using wrong method",
        Test_01_30_REF_LIB},{
        "31 - REF TRANSCODE BOOKINGS POST - Request Process API -- transcode booking using wrong end point",
        Test_01_31_REF_LIB},{
        "32 - REF TRANSCODE BOOKINGS POST - Request Process API -- transcode booking without booking type",
        Test_01_32_REF_LIB},{
        "33 - REF TRANSCODE BOOKINGS POST - Request Process API -- transcode booking using wrong transcode profile id",
        Test_01_33_REF_LIB},{
        "34 - REF UPDATE BOOKING PROPERTIES - Request Process API -- update booking properties.",
        Test_01_34_REF_LIB},{
        "34.1 - REF BOOKING POST - Request Process API -- valid info contentInstanceId with COLON",
        Test_01_35_REF_LIB},{
        "35 - REF PLANNER POST - Request Process API -- method not allowed",
        TEST_02_01_REF_LIB_PLANNER},{
        "36 - REF PLANNER PUT - Request Process API -- method not allowed",
        TEST_02_02_REF_LIB_PLANNER},{
        "37 - REF PLANNER DELETE - Request Process API -- method not allowed",
        TEST_02_03_REF_LIB_PLANNER},{
        "38 - REF SEASON BOOKINGS POST - Request Process API -- wrong contentInstanceId",
        Test_03_01_REF_LIB_Season_Booking},{
        "39 - REF SEASON BOOKINGS POST - Request Process API -- optional params",
        Test_03_02_REF_LIB_Season_Booking},{
        "40 - REF SEASON BOOKINGS POST - Request Process API -- valid info",
        Test_03_03_REF_LIB_Season_Booking},        {
        "41 - REF SEASON BOOKINGS DELETE - Request Process API -- valid Series deletion - based on prog id",
        Test_04_01_REF_LIB},{
        "42 - REF SEASON BOOKINGS DELETE - Request Process API -- valid Series deletion - based on signup id",
        Test_04_02_REF_LIB},{
        "43 - REF STOP RECORD DELETE - Request Process API -- validate stop recording",
        Test_05_01_REF_LIB},{
        "44 - REF DELETE REMINDER WITH INVALID PARAMS - Request Process API -- validate invalid input parameters",
        Test_06_01_REF_LIB},{
        "45 - REF DELETE REMINDER WITH INVALID URL - Request Process API -- validate invalid URL path parameters",
        Test_06_02_REF_LIB},{
        "46 - REF DELETE REMINDER WITH INVALID METHOD - Request Process API -- validate invalid method",
        Test_06_03_REF_LIB},{
        "47 - REF PAUSE PDL DELETE - Request Process API -- validate pause PDL asset",
        Test_07_01_REF_LIB},
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        {"48 - REF BOOKINGS POST - Request Process API -- transcode booking with booking type as vod",
        Test_07_02_REF_LIB},
#endif
        {"49 - REF Delete records and retain bookings PUT - Request Process API -- delete recordings with true",
        Test_08_01_REF_LIB},{
        "50 - REF Delete records and retain bookings PUT - Request Process API -- delete recordings with false",
        Test_08_02_REF_LIB},{
        "51 - REF Delete records and retain bookings PUT - Request Process API -- invalid path",
        Test_08_03_REF_LIB},{
        "52 - REF Delete records and retain bookings PUT - Request Process API -- invalid method",
        Test_08_04_REF_LIB},
#ifdef ENABLE_SYNC_AND_GO
        {"53 - REF Update Transcode Queue Position - Valid Test",
        Test_09_01_REF_LIB},
        {"54 - REF Update Transcode Queue Position - Invalid Path",
        Test_09_02_REF_LIB},
        {"55 - REF Update Transcode Queue Position - Invalid Payload",
        Test_09_03_REF_LIB},
        {"56 - REF Update Transcode Queue Position - Invalid Method Type",
        Test_09_04_REF_LIB},
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        {"57 - REF Series Transcode Bookings - Valid Test",
        Test_09_05_REF_LIB},
        {"58 - REF Series Transcode Bookings - Invalid Payload",
        Test_09_06_REF_LIB},
        {"59 - REF Series Transcode Delete - Valid Series Id Test ",
        Test_09_07_REF_LIB},
        {"60 - REF Series Transcode Delete - Invalid Method ",
        Test_09_08_REF_LIB},
        {"61 - REF Series Transcode Delete - Valid Transcode with Season",
        Test_09_09_REF_LIB},
        {"62 - REF Series Transcode Delete - Valid Transcode with Season Bookings",
        Test_09_10_REF_LIB},
        {"63 - REF Series Transcode Delete - Invalid query ",
        Test_09_11_REF_LIB},
#endif
#endif
        {"64 - REF TBR Bookings POST - Request Process API -- mandatory param missing (startDateTime)",
        Test_10_01_REF_LIB_TBR},
        {"65 - REF TBR Bookings POST - Request Process API -- mandatory param missing (endDateTime)",
        Test_10_02_REF_LIB_TBR},
        {"66 - REF TBR bookings POST - Request Process API -- mandatory param missing (channelId)",
        Test_10_03_REF_LIB_TBR},
        {"67 - REF TBR bookings POST - Request Process API -- mandatory param missing (bookingType)",
        Test_10_04_REF_LIB_TBR},
        {"68 - REF TBR bookings POST - Request Process API -- Invalid duration",
        Test_10_05_REF_LIB_TBR},
        {"69 - REF TBR bookings POST - Request Process API -- Invalid recurrance",
        Test_10_06_REF_LIB_TBR},
        {"70 - REF TBR bookings POST - Request Process API -- Same start and end date time",
        Test_10_07_REF_LIB_TBR},
        {"71 - REF TBR bookings POST - Request Process API -- Valid info and optional params recurrence (single)",
        Test_10_08_REF_LIB_TBR},
        {"72 - REF TBR bookings POST - Request Process API -- Valid info and optional params recurrence (daily)",
        Test_10_09_REF_LIB_TBR},
        {"73 - REF TBR Bookings POST - Request Process API -- Valid info and optional params recurrence (weekly)",
        Test_10_10_REF_LIB_TBR},
        {"74 - REF TBR Bookings POST - Request Process API -- Valid info and optional params recurrence (every weekend) ",
        Test_10_11_REF_LIB_TBR},
        {"75 - REF TBR Bookings POST - Request Process API -- Valid info and optional params recurrence (every mon_to_fri)",
        Test_10_12_REF_LIB_TBR},
        {"76 - REF TBR Bookings POST - Request Process API -  Valid info and mandatory params ",
        Test_10_13_REF_LIB_TBR},
        {"77 - REF TBR Bookings DELETE - Request Process API -- Delete TBR Once ",
        Test_10_14_REF_LIB_TBR},
        {"78 - REF TBR Bookings DELETE - Request Process API -- Delete TBR recurrance (weekly/daily/weekend/weekday)",
        Test_10_15_REF_LIB_TBR},
        {"79 - REF VOD Bookings POST - Request Process API -- mandatory param missing (contentInstanceId)",
        Test_11_01_REF_LIB_VOD},
        {"80 - REF VOD Bookings POST - Request Process API -- mandatory param missing (bookingType)",
        Test_11_02_REF_LIB_VOD},
        {"81 - REF VOD Bookings POST - Request Process API -- Valid info and mandatory params",
        Test_11_03_REF_LIB_VOD},
        CU_TEST_INFO_NULL
};

static bool isCallbackCalled = false;
static int *user_test_data;
static int http_status_code;
static char mydata[50] = "MyData";

static void SPCallback(void *userData, uint32_t httpCode, int32_t respSize,
        const char* contentType,
        bool completed, const char *additionalHeader, const char *respBuffer,
        uint32_t respBufferSize,
        bool redirect)
{
    isCallbackCalled = true;
    user_test_data = (int *) userData;
    http_status_code = httpCode;
}

static void resetCallbackDefaults()
{
    isCallbackCalled = false;
    user_test_data = NULL;
    http_status_code = 0;
    DPPEvent_API_setFutureEvent(TRUE);
}

static int init_ref_lib_test_suite()
{
    return 0;
}

static int clean_ref_lib_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_ref_lib_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ REF Library: Basic]",
            init_ref_lib_test_suite, clean_ref_lib_test_suite,
            ref_lib_test_suites};
    return &this_suit_info;
}

/* Test invalid input parameters */
void Test_01_01_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_BOOKINGS_URL,
            strlen(REF_LIB_BOOKINGS_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Passing Invalid request params */
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(NULL)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }
    resetCallbackDefaults();

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }
    resetCallbackDefaults();
}

/* Test invalid URL / path parameters */
void Test_01_02_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_BOOKINGS_URL,
            strlen(REF_LIB_BOOKINGS_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
    resetCallbackDefaults();

    /*invalid path 2*/
    test_param.path = REF_LIB_BOOKINGS_INVALID_URL;
    test_param.path_length = strlen(REF_LIB_BOOKINGS_INVALID_URL);
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: invalid URL path.");
    }
    resetCallbackDefaults();
}

/* Test invalid HTTP method - unsupported method */
void Test_01_03_REF_LIB(void)
{
    /* Implementation support is for DELETE and not for GET */
    VWSS_SP_REQUEST_PARAMS request_params = {"GET", REF_LIB_BOOKINGS_URL,
            strlen(REF_LIB_BOOKINGS_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_GET};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || 405 != http_status_code)
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }
    resetCallbackDefaults();
}

/* Event booking with mandatory param(Content Id) missing */
void Test_01_04_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_WITH_OUT_CONTENT_ID, strlen(REF_LIB_BOOKING_PAYLOAD_WITH_OUT_CONTENT_ID),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_04_REF_LIB UT Failed !!!! Reason: Mandatory param validation not taken care");
    }
    resetCallbackDefaults();
}

/* Event booking with mandatory param(Booking Type) missing */
void Test_01_05_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE, strlen(REF_LIB_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_05_REF_LIB UT Failed !!!! Reason: Mandatory param validation not taken care");
    }
    resetCallbackDefaults();
}

/* Event booking with invalid path */
void Test_01_06_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOKINGS_INVALID_URL, strlen(REF_LIB_BOOKINGS_INVALID_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE, strlen(REF_LIB_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_06_REF_LIB UT Failed !!!! Reason: Path Validation validation not taken care");
    }
    resetCallbackDefaults();
}

/* Event booking with invalid bookingtype value */
void Test_01_07_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_WITH_WRONG_BOOKING_TYPE, strlen(REF_LIB_BOOKING_PAYLOAD_WITH_WRONG_BOOKING_TYPE),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_07_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event booking with valid info */
void Test_01_08_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM, strlen(REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_08_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event booking with valid info and optional params */
void Test_01_09_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM, strlen(REF_LIB_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_09_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event reminder with valid info */
void Test_01_10_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_REMINDER_URL, strlen(REF_LIB_REMINDER_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM, strlen(REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_10_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event reminder with mandatory param(Content Id) missing */
void Test_01_11_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_REMINDER_URL, strlen(REF_LIB_REMINDER_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_WITH_OUT_CONTENT_ID, strlen(REF_LIB_BOOKING_PAYLOAD_WITH_OUT_CONTENT_ID),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_11_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event reminder with mandatory param(booking type) missing */
void Test_01_12_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_REMINDER_URL, strlen(REF_LIB_REMINDER_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE, strlen(REF_LIB_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_12_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event reminder with invalid path */
void Test_01_13_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOKINGS_INVALID_URL, strlen(REF_LIB_BOOKINGS_INVALID_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM, strlen(REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_13_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event reminder with invalid booking type */
void Test_01_14_REF_LIB(void)
{
     VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_REMINDER_URL, strlen(REF_LIB_REMINDER_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_WITH_WRONG_BOOKING_TYPE, strlen(REF_LIB_BOOKING_PAYLOAD_WITH_WRONG_BOOKING_TYPE),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_14_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event reminder with invalid content id */
void Test_01_15_REF_LIB(void)
{
     VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_REMINDER_URL, strlen(REF_LIB_REMINDER_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_WITH_WRONG_CONTENT_ID, strlen(REF_LIB_BOOKING_PAYLOAD_WITH_WRONG_CONTENT_ID),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_15_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event reminder with invalid method */
void Test_01_16_REF_LIB(void)
{
     VWSS_SP_REQUEST_PARAMS request_params = {"XXX",
                REF_LIB_REMINDER_URL, strlen(REF_LIB_REMINDER_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM, strlen(REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM),
                (void *) mydata, SPCallback};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_16_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
/* Transcode booking */
void Test_01_17_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (400 != http_status_code))
    {
        CU_FAIL(
                "Test_01_17_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}
#endif

/* Transcode booking without booking id */
void Test_01_18_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_OUT_BOOKING_ID, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_OUT_BOOKING_ID),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (400 != http_status_code))
    {
        CU_FAIL(
                "Test_01_18_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}


/* Event reminder with a non future event */
void Test_01_19_REF_LIB(void)
{
     VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_REMINDER_URL, strlen(REF_LIB_REMINDER_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM, strlen(REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM),
                (void *) mydata, SPCallback, HTTP_POST};
    /* Make it a non future event */
    DPPEvent_API_setFutureEvent(FALSE);

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_19_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Transcode deletion */
void Test_01_20_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_TRANSCODE_DELETE_URL,
            strlen(REF_LIB_TRANSCODE_DELETE_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_20_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Transcode deletion using wrong method*/
void Test_01_21_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST", REF_LIB_TRANSCODE_DELETE_URL,
            strlen(REF_LIB_TRANSCODE_DELETE_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_21_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Transcode deletion with wrong url*/
void Test_01_22_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_TRANSCODE_DELETE_INVALID_URL,
            strlen(REF_LIB_TRANSCODE_DELETE_INVALID_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_22_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Transcode deletion without content identifer*/
void Test_01_23_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_TRANSCODE_DELETE_MISSING_IDENTIFIER_URL,
            strlen(REF_LIB_TRANSCODE_DELETE_MISSING_IDENTIFIER_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_23_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Transcode deletion without response call back method*/
void Test_01_24_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_TRANSCODE_DELETE_URL,
            strlen(REF_LIB_TRANSCODE_DELETE_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, NULL, HTTP_DELETE};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_24_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* /agg/library/reminders - Unsupported HTTP Method */
void Test_01_25_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_REMINDER_URL, strlen(REF_LIB_REMINDER_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM, strlen(REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM),
                (void *) mydata, SPCallback, HTTP_PUT};
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_25_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
/* Transcode booking with audio language */
void Test_01_26_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_AUDIO, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_AUDIO),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (400 != http_status_code))
    {
        CU_FAIL(
                "Test_01_26_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Transcode booking with multiple audio languages */
void Test_01_27_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_AUDIOS, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_AUDIOS),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (400 != http_status_code))
    {
        CU_FAIL(
                "Test_01_27_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}
#endif

/* Transcode booking with invalid audio languages */
void Test_01_28_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_INVALID_AUDIO, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_INVALID_AUDIO),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_28_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
/* Transcode booking with wrong "audioLanguages" param name */
void Test_01_29_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_WRONG_AUDIO_PARAM_NAME, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_WRONG_AUDIO_PARAM_NAME),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (400 != http_status_code))
    {
        CU_FAIL(
                "Test_01_29_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}
#endif

/* Transcode booking using wrong method*/
void Test_01_30_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD),
                (void *) mydata, SPCallback, HTTP_DELETE};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (405 != http_status_code))
    {
        CU_FAIL(
                "Test_01_30_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Transcode booking using wrong end point*/
void Test_01_31_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_INVALID_URL, strlen(REF_LIB_TRANSCODE_BOOK_INVALID_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (404 != http_status_code))
    {
        CU_FAIL(
                "Test_01_31_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Transcode booking without booking type*/
void Test_01_32_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITHOUT_BOOKING_TYPE, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITHOUT_BOOKING_TYPE),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (400 != http_status_code))
    {
        CU_FAIL(
                "Test_01_32_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Transcode booking with wrong transcode profile id */
void Test_01_33_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_WRONG_PROFILE_ID, strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_WRONG_PROFILE_ID),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (400 != http_status_code))
    {
        CU_FAIL(
                "Test_01_33_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}
/* Update Booking properties of a booked event */
void Test_01_34_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_BOOKINGS_URL, strlen(REF_LIB_BOOKINGS_URL),
                NULL, 0,
                REF_LIB_UPDATE_BOOKING_PROPERTIES_PAYLOAD_VALID, strlen(REF_LIB_UPDATE_BOOKING_PROPERTIES_PAYLOAD_VALID),
                (void *) mydata, SPCallback, HTTP_PUT};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL("Test_01_34_REF_LIB UT Update Booking properties Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Event booking with valid info */
void Test_01_35_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM_WITH_COLON,
                strlen(REF_LIB_BOOKING_PAYLOAD_MANDATORY_PRM_WITH_COLON),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_01_35_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* /agg/library/planner - Invalid HTTP Method POST */
void TEST_02_01_REF_LIB_PLANNER(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_PLANNER_URL, strlen(REF_LIB_PLANNER_URL),
                NULL, 0,
                "", 0,
                (void *) mydata, SPCallback, HTTP_POST};
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_ExecuteRequest(&request_params)))
    {
        CU_FAIL("TEST_02_01_REF_LIB_PLANNER UT Failed !!!! Reason: HTTP Error handling : POST");
    }
    resetCallbackDefaults();
}

/* /agg/library/planner - Invalid HTTP Method PUT */
void TEST_02_02_REF_LIB_PLANNER(void)
{

    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_PLANNER_URL, strlen(REF_LIB_PLANNER_URL),
                NULL, 0,
                "", 0,
                (void *) mydata, SPCallback, HTTP_PUT};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_ExecuteRequest(&request_params)))
    {
        CU_FAIL("TEST_02_02_REF_LIB_PLANNER UT Failed !!!! Reason: HTTP Error handling : PUT");
    }
    resetCallbackDefaults();
}

/* /agg/library/planner - Invalid HTTP Method DELETE */
void TEST_02_03_REF_LIB_PLANNER(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE",
                REF_LIB_PLANNER_URL, strlen(REF_LIB_PLANNER_URL),
                NULL, 0,
                "", 0,
                (void *) mydata, SPCallback, HTTP_DELETE};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_ExecuteRequest(&request_params)))
    {
        CU_FAIL("TEST_02_03_REF_LIB_PLANNER UT Failed !!!! Reason: HTTP Error handling : DELETE");
    }
    resetCallbackDefaults();
}

/*season booking - path validation, booking type validation already done as part of normal booking*/

/*season booking - invalid content id*/
void Test_03_01_REF_LIB_Season_Booking(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_SEASON_BOOKING_PAYLOAD_WITH_WRONG_CONTENT_ID, strlen(REF_LIB_SEASON_BOOKING_PAYLOAD_WITH_WRONG_CONTENT_ID),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL("Test_03_01_REF_LIB_Season_Booking UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/*season booking - with optional param*/
void Test_03_02_REF_LIB_Season_Booking(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_SEASON_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM, strlen(REF_LIB_SEASON_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL("Test_03_02_REF_LIB_Season_Booking UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/*season booking - valid param*/
void Test_03_03_REF_LIB_Season_Booking(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_SEASON_BOOKING_PAYLOAD_MANDATORY_PRM, strlen(REF_LIB_SEASON_BOOKING_PAYLOAD_MANDATORY_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL("Test_03_03_REF_LIB_Season_Booking UT Failed !!!!");
    }
    resetCallbackDefaults();
}


/* Series deletion - based on prog id*/
void Test_04_01_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params_season = {"DELETE", REF_LIB_SERIES_DELETE_PROGID_URL,
            strlen(REF_LIB_SERIES_DELETE_PROGID_URL),
            REF_LIB_SERIES_DELETE_OPTION_SEASON, strlen(REF_LIB_SERIES_DELETE_OPTION_SEASON),
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS request_params_bookings = {"DELETE", REF_LIB_SERIES_DELETE_PROGID_URL,
            strlen(REF_LIB_SERIES_DELETE_PROGID_URL),
            REF_LIB_SERIES_DELETE_OPTION_BOOKINGS, strlen(REF_LIB_SERIES_DELETE_OPTION_BOOKINGS),
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    /* Passing Invalid request params */
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }
    resetCallbackDefaults();

    /* validate series season delete */
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_season)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: series season delete failed");
    }
    resetCallbackDefaults();

    /* validate series bookings delete */
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_bookings)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: series bookings delete failed");
    }
    resetCallbackDefaults();
}


/* Series deletion - based on signup id*/
void Test_04_02_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params_season = {"DELETE", REF_LIB_SERIES_DELETE_SIGNUPID_URL,
            strlen(REF_LIB_SERIES_DELETE_SIGNUPID_URL),
            REF_LIB_SERIES_DELETE_OPTION_SEASON, strlen(REF_LIB_SERIES_DELETE_OPTION_SEASON),
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS request_params_bookings = {"DELETE", REF_LIB_SERIES_DELETE_SIGNUPID_URL,
            strlen(REF_LIB_SERIES_DELETE_SIGNUPID_URL),
            REF_LIB_SERIES_DELETE_OPTION_BOOKINGS, strlen(REF_LIB_SERIES_DELETE_OPTION_BOOKINGS),
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    /* Passing Invalid request params */
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    resetCallbackDefaults();

    /* validate series season delete */
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_season)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: series season delete failed");
    }

    resetCallbackDefaults();

    /* validate series bookings delete */
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_bookings)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: series bookings delete failed");
    }
    resetCallbackDefaults();
}

/* stop recording*/
void Test_05_01_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_STOP_RECORD_URL,
            strlen(REF_LIB_STOP_RECORD_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS request_params_temp = {{0}};

    /* Passing Invalid request params */
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    resetCallbackDefaults();

    /* validate stop record - booked event */
    request_params_temp = request_params;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_temp)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: stop record for booked event is not taken care");
    }

    resetCallbackDefaults();

    /* validate stop record - recording event */
    request_params_temp = request_params;
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_temp)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: stop record for recording event is not taken care");
    }

    resetCallbackDefaults();

    /* validate stop record - recorded event */
    request_params_temp = request_params;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_temp)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: stop record for recorded event is not taken care");
    }

    resetCallbackDefaults();
}

/* Test invalid input parameters */
void Test_06_01_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_DELETE_REMINDER_URL,
            strlen(REF_LIB_DELETE_REMINDER_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS season_delete_request_params = {"DELETE", REF_LIB_SERIES_DELETE_PROGID_WITH_REMINDER_URL,
            strlen(REF_LIB_SERIES_DELETE_PROGID_WITH_REMINDER_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS signup_delete_request_params = {"DELETE", REF_LIB_SERIES_DELETE_SIGNUPID_WITH_REMINDER_URL,
            strlen(REF_LIB_SERIES_DELETE_SIGNUPID_WITH_REMINDER_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};


    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Passing Invalid request params */
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(NULL)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }
    resetCallbackDefaults();

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }
    resetCallbackDefaults();


    /* passing with season which is invalid */
    test_param = season_delete_request_params;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: season delete should be allowed in reminder URL");
    }
    resetCallbackDefaults();

    /* passing with season which is invalid */
    test_param = signup_delete_request_params;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: signup delete should be allowed in reminder URL");
    }
    resetCallbackDefaults();



}

/* Test invalid URL / path parameters */
void Test_06_02_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_DELETE_REMINDER_URL,
            strlen(REF_LIB_DELETE_REMINDER_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* passing with invalid path */
    test_param = request_params;
    test_param.path = NULL;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
    resetCallbackDefaults();

    /*invalid path 2*/
    test_param.path = REF_LIB_REMINDER_INVALID_URL;
    test_param.path_length = strlen(REF_LIB_REMINDER_INVALID_URL);
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: invalid URL path.");
    }
    resetCallbackDefaults();

    /*Validate delete with progid not exists*/
    test_param = request_params;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: resource not exists not validated");
    }

    resetCallbackDefaults();
}


/* Test invalid HTTP method - unsupported method */
void Test_06_03_REF_LIB(void)
{
    /* Implementation support is for DELETE and not for PUT */
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT", REF_LIB_DELETE_REMINDER_URL,
            strlen(REF_LIB_BOOKINGS_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_PUT};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || 405 != http_status_code)
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Method param validation is not taken care");
    }
    resetCallbackDefaults();
}


/* Pause PDL download*/
void Test_07_01_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_PAUSE_PDL_URL,
            strlen(REF_LIB_PAUSE_PDL_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS request_params_wrong_method = {"PUT", REF_LIB_PAUSE_PDL_URL,
            strlen(REF_LIB_PAUSE_PDL_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_PUT};

    VWSS_SP_REQUEST_PARAMS request_params_temp = {{0}};

    /* Passing Invalid request params */
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    resetCallbackDefaults();

    /* passing with invalid path */
    request_params_temp = request_params;
    request_params_temp.path = NULL;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_temp)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Path param validation is not taken care");
    }
    resetCallbackDefaults();

    /* method validation */
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_wrong_method)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: method param validation is not taken care");
    }
    resetCallbackDefaults();

    /* content not found*/
    request_params_temp = request_params;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_temp)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: content not found is not taken care");
    }
    resetCallbackDefaults();
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
/* Transcode booking for booking type as vod */
void Test_07_02_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_BOOKING_TYPE_VOD,
                strlen(REF_LIB_TRANSCODE_BOOKING_PAYLOAD_WITH_BOOKING_TYPE_VOD),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (400 != http_status_code))
    {
        CU_FAIL(
                "Test_07_02_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}
#endif

/* Delete recordings of a season with deleteRecordings=true */
void Test_08_01_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_SERIES_DELETE_PROGID_URL, strlen(REF_LIB_SERIES_DELETE_PROGID_URL),
                "deleteRecordings=true", strlen("deleteRecordings=true"),
                NULL, 0,
                (void *) mydata, SPCallback, HTTP_PUT};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_08_01_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Delete recordings of a season with deleteRecordings=false */
void Test_08_02_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_SERIES_DELETE_PROGID_URL, strlen(REF_LIB_SERIES_DELETE_PROGID_URL),
                "deleteRecordings=false", strlen("deleteRecordings=false"),
                NULL, 0,
                (void *) mydata, SPCallback, HTTP_PUT};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_08_02_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Delete recordings of a season with invalid path */
void Test_08_03_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_RETAIN_BOOKING_INVALID_URL, strlen(REF_LIB_RETAIN_BOOKING_INVALID_URL),
                "deleteRecordings=true", strlen("deleteRecordings=true"),
                NULL, 0,
                (void *) mydata, SPCallback, HTTP_PUT};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (404 != http_status_code))
    {
        CU_FAIL(
                "Test_08_03_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Delete recordings of a season with invalid method */
void Test_08_04_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_SERIES_DELETE_PROGID_URL, strlen(REF_LIB_SERIES_DELETE_PROGID_URL),
                "deleteRecordings=true", strlen("deleteRecordings=true"),
                NULL, 0,
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (405 != http_status_code))
    {
        CU_FAIL(
                "Test_08_04_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

#ifdef ENABLE_SYNC_AND_GO
/* Updating Transcode Queue Postion - Valid Test */
void Test_09_01_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_UPDATE_QUEUE_POS_VALID_URL, strlen(REF_LIB_UPDATE_QUEUE_POS_VALID_URL),
                NULL, 0,
                REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_VALID, strlen(REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_VALID),
                (void *) mydata, SPCallback, HTTP_PUT};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (200 != http_status_code))
    {
        CU_FAIL(
                "Test_09_01_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Updating Transcode Queue Postion - Invalid Path */
void Test_09_02_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_UPDATE_QUEUE_POS_INVALID_URL, strlen(REF_LIB_UPDATE_QUEUE_POS_INVALID_URL),
                NULL, 0,
                REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_VALID, strlen(REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_VALID),
                (void *) mydata, SPCallback, HTTP_PUT};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (404 != http_status_code))
    {
        CU_FAIL(
                "Test_09_02_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Updating Transcode Queue Postion - Invalid Payload */
void Test_09_03_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_UPDATE_QUEUE_POS_VALID_URL, strlen(REF_LIB_UPDATE_QUEUE_POS_VALID_URL),
                NULL, 0,
                REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_INVALID, strlen(REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_INVALID),
                (void *) mydata, SPCallback, HTTP_PUT};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (400 != http_status_code))
    {
        CU_FAIL(
                "Test_09_03_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Updating Transcode Queue Postion - Invalid Method Type */
void Test_09_04_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_UPDATE_QUEUE_POS_VALID_URL, strlen(REF_LIB_UPDATE_QUEUE_POS_VALID_URL),
                NULL, 0,
                REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_VALID, strlen(REF_LIB_UPDATE_QUEUE_POS_PAYLOAD_VALID),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (405 != http_status_code))
    {
        CU_FAIL(
                "Test_09_04_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
void Test_09_05_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_SERIES_TRANSCODE_BOOKING_VALID_PAYLOAD,
                strlen(REF_LIB_SERIES_TRANSCODE_BOOKING_VALID_PAYLOAD),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_09_05_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

void Test_09_06_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_TRANSCODE_BOOK_URL, strlen(REF_LIB_TRANSCODE_BOOK_URL),
                NULL, 0,
                REF_LIB_SERIES_TRANSCODE_BOOKING_INVALID_PAYLOAD,
                strlen(REF_LIB_SERIES_TRANSCODE_BOOKING_INVALID_PAYLOAD),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params))
                || (404 != http_status_code))
    {
        CU_FAIL(
                "Test_09_06_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

void Test_09_07_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE",
                REF_LIB_SERIES_TRANSCODE_DELETE_SIGNUPID_URL,
                    strlen(REF_LIB_SERIES_TRANSCODE_DELETE_SIGNUPID_URL),
                NULL, 0,
                NULL, 0,
                (void *) mydata, SPCallback, HTTP_DELETE};
    SYSTEM_STATUS status = 0;

    status = VWSS_SP_REF_Booking_ProcessRequest(&request_params);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        CU_FAIL(
                "Test_09_07_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

void Test_09_08_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"PUT",
                REF_LIB_SERIES_TRANSCODE_DELETE_SIGNUPID_URL,
                    strlen(REF_LIB_SERIES_TRANSCODE_DELETE_SIGNUPID_URL),
                NULL, 0,
                NULL, 0,
                (void *) mydata, SPCallback, HTTP_PUT};
    SYSTEM_STATUS status = 0;

    status = VWSS_SP_REF_Booking_ProcessRequest(&request_params);
    if (SYSTEM_STATUS_IS_OK(status) && (http_status_code!=405))
    {
        CU_FAIL(
                "Test_09_08_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

void Test_09_09_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE",
                REF_LIB_SERIES_TRANSCODE_DELETE_TRANSID_URL,
                    strlen(REF_LIB_SERIES_TRANSCODE_DELETE_TRANSID_URL),
                REF_LIB_SERIES_TRANSCODE_DELETE_OPTION_SEASON,
                    strlen(REF_LIB_SERIES_TRANSCODE_DELETE_OPTION_SEASON),
                NULL, 0,
                (void *) mydata, SPCallback, HTTP_DELETE};
    SYSTEM_STATUS status = 0;

    status = VWSS_SP_REF_Booking_ProcessRequest(&request_params);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        CU_FAIL(
                "Test_09_09_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

void Test_09_10_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE",
                REF_LIB_SERIES_TRANSCODE_DELETE_TRANSID_URL,
                    strlen(REF_LIB_SERIES_TRANSCODE_DELETE_TRANSID_URL),
                REF_LIB_SERIES_TRANSCODE_DELETE_OPTION_BOOKINGS,
                    strlen(REF_LIB_SERIES_TRANSCODE_DELETE_OPTION_BOOKINGS),
                NULL, 0,
                (void *) mydata, SPCallback, HTTP_DELETE};
    SYSTEM_STATUS status = 0;

    status = VWSS_SP_REF_Booking_ProcessRequest(&request_params);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        CU_FAIL(
                "Test_09_10_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

void Test_09_11_REF_LIB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE",
                REF_LIB_SERIES_TRANSCODE_DELETE_TRANSID_URL,
                    strlen(REF_LIB_SERIES_TRANSCODE_DELETE_TRANSID_URL),
                REF_LIB_SERIES_TRANSCODE_DELETE_OPTION_INVALID,
                    strlen(REF_LIB_SERIES_TRANSCODE_DELETE_OPTION_INVALID),
                NULL, 0,
                (void *) mydata, SPCallback, HTTP_DELETE};
    SYSTEM_STATUS status = 0;

    status = VWSS_SP_REF_Booking_ProcessRequest(&request_params);
    if (SYSTEM_STATUS_IS_OK(status) && (http_status_code!=400))
    {
        CU_FAIL(
                "Test_09_11_REF_LIB UT Failed !!!!");
    }
    resetCallbackDefaults();
}

#endif
#endif

/* TBR booking with mandatory param missing (startDateTime)*/
void Test_10_01_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_STARTDATETIME, strlen(REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_STARTDATETIME),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_10_01_REF_LIB_TBR UT Failed !!!!");
    }
    resetCallbackDefaults();

}

/* TBR booking with mandatory param missing (endDateTime)*/
void Test_10_02_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_ENDDATETIME, strlen(REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_ENDDATETIME),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_10_02_REF_LIB_TBR UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/*TBR booking with mandatory param missing (channelId) */
void Test_10_03_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                    REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                    NULL, 0,
                    REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_CHANNEL_ID, strlen(REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_CHANNEL_ID),
                    (void *) mydata, SPCallback, HTTP_POST};

        if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
        {
            CU_FAIL(
                    "Test_10_03_REF_LIB_TBR UT Failed !!!!");
        }
        resetCallbackDefaults();
}

/*TBR booking with mandatory param missing (bookingType) */
void Test_10_04_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                    REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                    NULL, 0,
                    REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE, strlen(REF_LIB_TBR_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE),
                    (void *) mydata, SPCallback, HTTP_POST};

        if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
        {
            CU_FAIL(
                    "Test_10_04_REF_LIB_TBR UT Failed !!!!");
        }
        resetCallbackDefaults();
}


/*TBR booking  with invalid duration */
void Test_10_05_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                    REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                    NULL, 0,
                    REF_LIB_TBR_BOOKING_PAYLOAD_WITH_INVALID_DURATION, strlen(REF_LIB_TBR_BOOKING_PAYLOAD_WITH_INVALID_DURATION),
                    (void *) mydata, SPCallback, HTTP_POST};

        if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
        {
            CU_FAIL(
                    "Test_10_05_REF_LIB_TBR UT Failed !!!!");
        }
        resetCallbackDefaults();
}

/*TBR booking with invalid recurrance */
void Test_10_06_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                    REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                    NULL, 0,
                    REF_LIB_TBR_BOOKING_PAYLOAD_WITH_INVALID_RECURRANCE, strlen(REF_LIB_TBR_BOOKING_PAYLOAD_WITH_INVALID_RECURRANCE),
                    (void *) mydata, SPCallback, HTTP_POST};

        if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
        {
            CU_FAIL(
                    "Test_10_06_REF_LIB_TBR UT Failed !!!!");
        }
        resetCallbackDefaults();
}

/*TBR booking with same start and end date time */
void Test_10_07_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                    REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                    NULL, 0,
                    REF_LIB_TBR_BOOKING_PAYLOAD_WITH_SAME_START_AND_END_DATE_TIME, strlen(REF_LIB_TBR_BOOKING_PAYLOAD_WITH_SAME_START_AND_END_DATE_TIME),
                    (void *) mydata, SPCallback, HTTP_POST};

        if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
        {
            CU_FAIL(
                    "Test_10_07_REF_LIB_TBR UT Failed !!!!");
        }
        resetCallbackDefaults();
}

/*TBR booking with  valid info and optional params recurrence (single) */
void Test_10_08_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                    REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                    NULL, 0,
                    REF_LIB_TBR_ONCE_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM, strlen(REF_LIB_TBR_ONCE_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM),
                    (void *) mydata, SPCallback, HTTP_POST};

        if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
        {
            CU_FAIL(
                    "Test_10_08_REF_LIB_TBR UT Failed !!!!");
        }
        resetCallbackDefaults();
}

/*TBR booking with  valid info and optional params recurrence (daily) */
void Test_10_09_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                    REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                    NULL, 0,
                    REF_LIB_TBR_RECURRENCE_DAILY_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM, strlen(REF_LIB_TBR_RECURRENCE_DAILY_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM),
                    (void *) mydata, SPCallback, HTTP_POST};

        if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
        {
            CU_FAIL(
                    "Test_10_09_REF_LIB_TBR UT Failed !!!!");
        }
        resetCallbackDefaults();
}

/* TBR booking with valid info and optional params recurrence (weekly)*/
void Test_10_10_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_TBR_RECURRENCE_WEEKLY_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM, strlen(REF_LIB_TBR_RECURRENCE_WEEKLY_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_10_10_REF_LIB_TBR UT Failed !!!!");
    }
    resetCallbackDefaults();
}


/* TBR booking with valid info and optional params recurrence (every weekend)*/
void Test_10_11_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_TBR_RECURRENCE_WEEKEND_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM, strlen(REF_LIB_TBR_RECURRENCE_WEEKEND_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_10_11_REF_LIB_TBR UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* TBR booking with valid info and optional params recurrence (every mon_to_fri)*/
void Test_10_12_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_TBR_RECURRENCE_MON_TO_FRI_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM, strlen(REF_LIB_TBR_RECURRENCE_MON_TO_FRI_BOOKING_PAYLOAD_WITH_OPTIONAL_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_10_12_REF_LIB_TBR UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* TBR booking with valid info and mandatory params*/
void Test_10_13_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_TBR_BOOKING_PAYLOAD_MANDATORY_PRM, strlen(REF_LIB_TBR_BOOKING_PAYLOAD_MANDATORY_PRM),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_10_13_REF_LIB_TBR UT Failed !!!!");
    }
    resetCallbackDefaults();
}

/* Delete TBR Once*/
void Test_10_14_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"DELETE", REF_LIB_BOOKINGS_URL,
            strlen(REF_LIB_BOOKINGS_URL),
            NULL, 0,
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Passing Invalid request params */
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(NULL)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }
    resetCallbackDefaults();

    /* passing with invalid callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&test_param)))
    {
        CU_FAIL(
                "VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Callback param validation is not taken care");
    }
    resetCallbackDefaults();

}


/* Delete TBR recurrance (weekly/daily/weekend/weekday)*/
void Test_10_15_REF_LIB_TBR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params_season = {"DELETE", REF_LIB_TBR_RECURRENCE_DELETE_SIGNUPID_URL,
            strlen(REF_LIB_TBR_RECURRENCE_DELETE_SIGNUPID_URL),
            REF_LIB_SERIES_DELETE_OPTION_SEASON, strlen(REF_LIB_SERIES_DELETE_OPTION_SEASON),
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    VWSS_SP_REQUEST_PARAMS request_params_bookings = {"DELETE", REF_LIB_TBR_RECURRENCE_DELETE_SIGNUPID_URL,
            strlen(REF_LIB_TBR_RECURRENCE_DELETE_SIGNUPID_URL),
            REF_LIB_SERIES_DELETE_OPTION_BOOKINGS, strlen(REF_LIB_SERIES_DELETE_OPTION_BOOKINGS),
            NULL, 0, (void *) mydata, SPCallback, HTTP_DELETE};

    /* Passing Invalid request params */
    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }

    resetCallbackDefaults();

    /* validate TBR recurrence delete */
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_season)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: TBR recurrence delete failed");
    }

    resetCallbackDefaults();

    /* validate TBR recurrence bookings delete */
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params_bookings)))
    {
        CU_FAIL("VWSS_SP_REF_Booking_ProcessRequest UT Failed !!!! Reason: TBR recurrence bookings delete failed");
    }
    resetCallbackDefaults();

}


/* VOD booking with mandatory param missing (contentInstanceId)*/
void Test_11_01_REF_LIB_VOD(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_VOD_BOOKING_PAYLOAD_WITH_OUT_CONTENT_ID, strlen(REF_LIB_VOD_BOOKING_PAYLOAD_WITH_OUT_CONTENT_ID),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_11_01_REF_LIB_VOD UT Failed !!!!");
    }
    resetCallbackDefaults();

}

/* VOD booking with mandatory param missing (bookingType)*/
void Test_11_02_REF_LIB_VOD(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_VOD_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE, strlen(REF_LIB_VOD_BOOKING_PAYLOAD_WITH_OUT_BOOKING_TYPE),
                (void *) mydata, SPCallback, HTTP_POST};

    if (SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_11_02_REF_LIB_VOD UT Failed !!!!");
    }
    resetCallbackDefaults();

}

/* VOD booking with all valid parameters*/
void Test_11_03_REF_LIB_VOD(void)
{
    VWSS_SP_REQUEST_PARAMS request_params = {"POST",
                REF_LIB_BOOK_URL, strlen(REF_LIB_BOOK_URL),
                NULL, 0,
                REF_LIB_VOD_BOOKING_PAYLOAD_WITH_ALL_DATA, strlen(REF_LIB_VOD_BOOKING_PAYLOAD_WITH_ALL_DATA),
                (void *) mydata, SPCallback, HTTP_POST};

    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Booking_ProcessRequest(&request_params)))
    {
        CU_FAIL(
                "Test_11_03_REF_LIB_VOD UT Failed !!!!");
    }
    resetCallbackDefaults();

}


