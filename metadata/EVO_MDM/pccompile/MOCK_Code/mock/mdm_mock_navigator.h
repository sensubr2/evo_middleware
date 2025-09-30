
#ifndef __INC_MDM_MOCK_NAV__
#define __INC_MDM_MOCK_NAV__

#define MDM_TEST_NAV_RESPONSE_HANDLE                    10

#define MDM_TEST_NAV_NO_CONTENT_INSTANCE_DELIEVERY      3

#define MDM_TEST_NAV_PLAYBACK_URL                       "ara://20.201.66.30/file.ts"


/* Navigator MetaData */
#define MDM_TEST_RECORD_START_DATETIME                  0x4EC114E

#define MDM_TEST_BOOKING_TIME                           0xB0031E

#define MDM_TEST_RES_SIZE                               0x4EC515E

#define MDM_TEST_RECORD_DURATION                        0x4EC04DD5

#define MDM_TEST_LAST_PLAYBACK_POS                      0x1A51114E

#define MDM_TEST_REC_EXCEPTION                          0x4ECECE61

#define MDM_TEST_DOWNLOAD_EXCEPTION_CODE                0xD034C0DE

#define MDM_TEST_DISK_ESTIMATED_SIZE                    0xD155512E

#define MDM_TEST_NAV_OFFER_ID                           0xD034D0C

#define MDM_TEST_BOOKING_DISK_QUOTA_NAME                "BOOKING_DISK_QUOTA_NAME"

#define MDM_TEST_CONTENT_URI                            "file://download_url"

#define MDM_TEST_REPORTED_VIEWED                            "1:0xD155512E"

#define MDM_TEST_SIGNUP_CRID_INFO                       "SIGNUP_CRID_INFO"

#define MDM_TEST_OPPV_OPCODE                            "OPPV_OPCODE"

#define MDM_TEST_NAV_EPG_INFO_BITS                      "EPG_INFO_BITS:01110101"

#define MDM_TEST_NAV_TITLE                              "TITLE:Om Shanti Om"

#define MDM_TEST_CONTENT_IDENTIFIER                     "PEM:~dad_2~XPRG:12345" /* MRDVR */
//#define MDM_TEST_CONTENT_IDENTIFIER                     "LEL:DVB://222.11.5.4"  /* Local MRDVR */

#define MDM_TEST_CHANNEL_IDENTIFIER                     "LSL:DVB://222.11.5"


void MDM_Test_Nav_Callback(NAV_BROWSE_NOTIFY_TYPE nav_notify_type);


typedef struct _TEST_NAV_PROPERTIES_
{
    NAV_PARAM_FILTER_TYPE       filter_type;
    NAV_UBYTE                   prop_string[50];
}TEST_NAV_PROPERTIES;


#endif  /* __INC_MDM_MOCK_NAV__ */


