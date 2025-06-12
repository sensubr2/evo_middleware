/*
    Copyright (c) NDS Limited 2016

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef _AVCU_CLIENT_TEST_CDM_COMMON_CLI_SVR_H_
#define _AVCU_CLIENT_TEST_CDM_COMMON_CLI_SVR_H_

/* Helper function for create decrypter test */
typedef struct
{
    char *      data;       /* data string                                                  */
    uint32_t    len;        /* size of data                                                 */
    uint8_t     result;     /* pass = 0, fail = 1. results ored together to chk pass/fail   */
    uint8_t     behaviour;  /* special behaviour (eg wrt last values returned by the test)  */
} AVCU_CDM_TEST_DATA_LEN_RESULT;

typedef struct
{
    char *      data;       /* license_req string (generate_key response frm mw)            */
    uint32_t    len;        /* size license_req                                             */
    AVCU_CDM_API_EventType eventType;   /* generate_key response event_type                 */

    char *      mkupdt_data;  /* license_response string (key_update req to mw)             */
    uint32_t    mkupdt_len;   /* size of license_response                                   */
    AVCU_CDM_API_EventType mkupdt_eventType;   /* update_key response event type                   */
} AVCU_CDM_TEST_EXPECTED_DATA;


/* AVCU_CDM_TEST_USE_STRLEN is used to defer calling strlen() at runtime, as calling strlen() during compile time does not work */
#define AVCU_CDM_TEST_USE_STRLEN                        0xFFFFFFFF
#define AVCU_CDM_TEST_FIND_LEN(len, data)               (((len) == AVCU_CDM_TEST_USE_STRLEN) ? (strlen(data) + 1) : (len))

#define AVCU_TEST_CDM_INITIALIZE_ARR_WITH_STRING_LEN(arr, data_name_in_struct, len_name_in_struct)  \
{                                                                                                   \
    uint32_t idx;                                                                                   \
    for(idx = 0; idx < sizeof(arr)/sizeof(arr[0]); idx++)                                           \
    {                                                                                               \
        if(arr[idx].len_name_in_struct == AVCU_CDM_TEST_USE_STRLEN)                                 \
        {                                                                                           \
            arr[idx].len_name_in_struct = strlen(arr[idx].data_name_in_struct) + 1;                 \
        }                                                                                           \
    }                                                                                               \
}

/* For Decrypter tests */
/* ========== AVCU_CDM_API_CreateDecrypterInstance() / AVCU_CDM_API_MediaKeyClose() / AVCU_CDM_API_MediaKeyRemove ========== */
#define AVCU_CDM_TEST_INVALID_DECRYPTER_HANDLE          (~0)

#define AVCU_CDM_CDD_NUM_KEYS                           5
#define AVCU_CDM_CDD_NUM_INITDATA                       8
#define AVCU_CDM_CDD_NUM_APPDATA                        5

// AVCU_CDM_TEST_DATA_LEN_RESULT.result
#define AVCU_CDM_TEST_PASS                              0
#define AVCU_CDM_TEST_FAIL                              1

// AVCU_CDM_TEST_DATA_LEN_RESULT.data/len
#define AVCU_CDM_TEST_EMPTY_STRING                      ""
#define AVCU_CDM_TEST_EMPTY_STRING_LEN                  0
#define AVCU_CDM_TEST_NULL_STRING                       NULL
#define AVCU_CDM_TEST_NULL_STRING_LEN                   0
#define AVCU_CDM_TEST_LARGE_DATA                        "large data 255b 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 22345678"
#define AVCU_CDM_TEST_LARGE_DATA_LEN                    255     /* strlen(AVCU_CDM_TEST_LARGE_DATA) */
#define AVCU_CDM_TEST_VLARGE_DATA                       "v large data 1341b 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890v large data 457b 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890v large data 457b 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 8234567890 9234567890 0234567890 1234567890 2234567890 3234567890 4234567890 5234567890 6234567890 7234567890 "
#define AVCU_CDM_TEST_VLARGE_DATA_LEN                   1341     /* strlen(AVCU_CDM_TEST_VLARGE_DATA) */

#define AVCU_CDM_TEST_MEDIAKEYSYSTEM_RIGHT_KEY          "org.w3.clearkey"
#define AVCU_CDM_TEST_MEDIAKEYSYSTEM_RIGHT_KEY_LEN      15      /* strlen(AVCU_CDM_TEST_MEDIAKEYSYSTEM_RIGHT_KEY)       */
#define AVCU_CDM_TEST_MEDIAKEYSYSTEM_KEY_WITH_SPACES    "  org.w3.clearkey  "
#define AVCU_CDM_TEST_MEDIAKEYSYSTEM_KEY_WITH_SPACES_LEN 19     /* strlen(AVCU_CDM_TEST_MEDIAKEYSYSTEM_KEY_WITH_SPACES) */
#define AVCU_CDM_TEST_MEDIAKEYSYSTEM_WRONG_KEY          "xyz abc"
#define AVCU_CDM_TEST_MEDIAKEYSYSTEM_WRONG_KEY_LEN      7       /* sizeof(AVCU_CDM_TEST_MEDIAKEYSYSTEM_WRONG_KEY)       */

extern uint8_t AVCU_CDM_TEST_INITDATA_1[];
#define AVCU_CDM_TEST_INITDATA_1_LEN                    64

extern uint8_t AVCU_CDM_TEST_INITDATA_2[];
#define AVCU_CDM_TEST_INITDATA_2_LEN                    336

extern uint8_t AVCU_CDM_TEST_INITDATA_3[];
#define AVCU_CDM_TEST_INITDATA_3_LEN                    364

// this has the same key as AVCU_CDM_TEST_INITDATA_1
extern uint8_t AVCU_CDM_TEST_INITDATA_4[];
#define AVCU_CDM_TEST_INITDATA_4_LEN                    192

extern uint8_t AVCU_CDM_TEST_INITDATA_5_VLARGE[];
#define AVCU_CDM_TEST_INITDATA_5_VLARGE_LEN             1360

extern uint8_t AVCU_CDM_TEST_INITDATA_6_VVLARGE[];
#define AVCU_CDM_TEST_INITDATA_6_VVLARGE_LEN            17000


#define AVCU_CDM_TEST_LICENSE_REQUEST_1  TO_STRING(\
{\n\
\t"kids":\t["LwVHf8JLtPrv_GUXFW2v-A==", "0DdtU9od-Bh5L3xbv0Xf-A=="],\n\
\t"type":\t1\n\
})
#define AVCU_CDM_TEST_LICENSE_REQUEST_1_LEN             AVCU_CDM_TEST_USE_STRLEN     /* 78 */

#define AVCU_CDM_TEST_LICENSE_REQUEST_2  TO_STRING(\
{\n\
\t"kids":\t["0DdtU9od-Bh5L3xbv0Xf-A==", "MwVHf8JLtPrv2GUXFW2v-A==", "MDdtU9odeBh5L3xbv0Xf-A==", "MwVHf8JLtPrv2GUXFW3v-A==", "MwVHf8JLtPrv2GUXFW4v-A==", "MwVHf8JLtPrv2GUXFW5v-A==", "MwVHf8JLtPrv2GUXFW6v-A==", "MwVHf8JLtPrv2GUXFW7v-A==", "MwVHf8JLtPrv2GUXFW8v-A=="],\n\
\t"type":\t1\n\
}\
)
#define AVCU_CDM_TEST_LICENSE_REQUEST_2_LEN             AVCU_CDM_TEST_USE_STRLEN     /* 250 */

#define AVCU_CDM_TEST_LICENSE_REQUEST_2B  TO_STRING(\
{\n\
\t"kids":\t["MwVHf8JLtPrv2GUXFW2v-A==", "MDdtU9odeBh5L3xbv0Xf-A==", "MwVHf8JLtPrv2GUXFW3v-A==", "MwVHf8JLtPrv2GUXFW4v-A==", "MwVHf8JLtPrv2GUXFW5v-A==", "MwVHf8JLtPrv2GUXFW6v-A==", "MwVHf8JLtPrv2GUXFW7v-A==", "MwVHf8JLtPrv2GUXFW8v-A=="],\n\
\t"type":\t1\n\
}\
)
#define AVCU_CDM_TEST_LICENSE_REQUEST_2B_LEN             AVCU_CDM_TEST_USE_STRLEN     /* 234 */


#define AVCU_CDM_TEST_LICENSE_REQUEST_3  TO_STRING(\
{\n\
\t"kids":\t["LwVHf8JLtPrv2GUXFW2v-A==", "0DdtU9od-Bh5L3xbv0Xf-A==", "0DdtU9od-Bh5L3xbv1Xf-A==", "MwVHf8JLtPrv2GUXFW2v-A=="],\n\
\t"type":\t1\n\
})
#define AVCU_CDM_TEST_LICENSE_REQUEST_3_LEN             AVCU_CDM_TEST_USE_STRLEN     /* 104 */

// removed common kids added already by above initdata by previous loop
#define AVCU_CDM_TEST_LICENSE_REQUEST_3B  TO_STRING(\
{\n\
\t"kids":\t["LwVHf8JLtPrv2GUXFW2v-A==", "0DdtU9od-Bh5L3xbv1Xf-A=="],\n\
\t"type":\t1\n\
})
#define AVCU_CDM_TEST_LICENSE_REQUEST_3B_LEN             AVCU_CDM_TEST_USE_STRLEN     /* 104 */

#define AVCU_CDM_TEST_LICENSE_REQUEST_4  TO_STRING(\
{\n\
\t"kids":\t["LwVHf8JLtPrv_GUXFW2v-A==", "0DdtU9od-Bh5L3xbv0Xf-A=="],\n\
\t"type":\t1\n\
})
#define AVCU_CDM_TEST_LICENSE_REQUEST_4_LEN             AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_LICENSE_REQUEST_4A  TO_STRING(\
{\n\
\t"kids":\t["LwVHf8JLtPrv_GUXFW2v-A=="],\n\
\t"type":\t1\n\
})
#define AVCU_CDM_TEST_LICENSE_REQUEST_4A_LEN            AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_LICENSE_REQUEST_5_VLARGE  TO_STRING(\
{\n\
\t"kids":\t["MxVHf8JLtPrv2GUXFW2v-A==", "MEdtU9odeBh5L3xbv0Xf-A==", "MxVHf8JLtPrv2GUXFW3v-A==", "MyVHf8JLtPrv2GUXFW4v-A==", "MzVHf8JLtPrv2GUXFW5v-A==", "M0VHf8JLtPrv2GUXFW6v-A==", "M1VHf8JLtPrv2GUXFW7v-A==", "M2VHf8JLtPrv2GUXFW8v-A=="],\n\
\t"type":\t1\n\
}\
)
#define AVCU_CDM_TEST_LICENSE_REQUEST_5_VLARGE_LEN      AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_LICENSE_REQUEST_6_VVLARGE  TO_STRING(\
{\n\
\t"kids":\t["LwVHf8JLtPrv_GUXFW2v-A==", "0DdtU9od-Bh5L3xbv0Xf-A=="],\n\
\t"type":\t1\n\
})
#define AVCU_CDM_TEST_LICENSE_REQUEST_6_VVLARGE_LEN     AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_APPDATA_1                         "app data small"
#define AVCU_CDM_TEST_APPDATA_1_LEN                     14      /* strlen(AVCU_CDM_TEST_APPDATA_1)                      */
#define AVCU_CDM_TEST_APPDATA_2_LARGE                   AVCU_CDM_TEST_LARGE_DATA
#define AVCU_CDM_TEST_APPDATA_2_LARGE_LEN               AVCU_CDM_TEST_LARGE_DATA_LEN
#define AVCU_CDM_TEST_APPDATA_3_VLARGE                  AVCU_CDM_TEST_VLARGE_DATA
#define AVCU_CDM_TEST_APPDATA_3_VLARGE_LEN              AVCU_CDM_TEST_VLARGE_DATA_LEN


#define AVCU_CDM_TEST_LICENSE_RESPONSE_1_KIDS_ALL  TO_STRING(\
{\
  "keys":[\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-A==", "kid":"LwVHf8JLtPrv_GUXFW2v-A=="},\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-B==", "kid":"0DdtU9od-Bh5L3xbv0Xf-A=="}\
    ],\
    "type":"temporary"\
})
#define AVCU_CDM_TEST_LICENSE_RESPONSE_1_KIDS_ALL_LEN   AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_ALL  TO_STRING(\
{\
  "keys":[\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-B==", "kid":"0DdtU9od-Bh5L3xbv0Xf-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-A==", "kid":"MwVHf8JLtPrv2GUXFW2v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-B==", "kid":"MDdtU9odeBh5L3xbv0Xf-A=="},\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-C==", "kid":"MwVHf8JLtPrv2GUXFW3v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-D==", "kid":"MwVHf8JLtPrv2GUXFW4v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-E==", "kid":"MwVHf8JLtPrv2GUXFW5v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-F==", "kid":"MwVHf8JLtPrv2GUXFW6v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-G==", "kid":"MwVHf8JLtPrv2GUXFW7v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-H==", "kid":"MwVHf8JLtPrv2GUXFW8v-A=="}\
    ],\
    "type":"temporary"\
})
#define AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_ALL_LEN   AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_LICENSE_RESPONSE_2B_KIDS_ALL  TO_STRING(\
{\
  "keys":[\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-A==", "kid":"MwVHf8JLtPrv2GUXFW2v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-B==", "kid":"MDdtU9odeBh5L3xbv0Xf-A=="},\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-C==", "kid":"MwVHf8JLtPrv2GUXFW3v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-D==", "kid":"MwVHf8JLtPrv2GUXFW4v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-E==", "kid":"MwVHf8JLtPrv2GUXFW5v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-F==", "kid":"MwVHf8JLtPrv2GUXFW6v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-G==", "kid":"MwVHf8JLtPrv2GUXFW7v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-H==", "kid":"MwVHf8JLtPrv2GUXFW8v-A=="}\
    ],\
    "type":"temporary"\
})
#define AVCU_CDM_TEST_LICENSE_RESPONSE_2B_KIDS_ALL_LEN   AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D  TO_STRING(\
{\
  "keys":[\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-A==", "kid":"MwVHf8JLtPrv2GUXFW2v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-B==", "kid":"MDdtU9odeBh5L3xbv0Xf-A=="},\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-C==", "kid":"MwVHf8JLtPrv2GUXFW3v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-D==", "kid":"MwVHf8JLtPrv2GUXFW4v-A=="}\
    ],\
    "type":"temporary"\
})
#define AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D_LEN   AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_E_H  TO_STRING(\
{\
  "keys":[\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-E==", "kid":"MwVHf8JLtPrv2GUXFW5v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-F==", "kid":"MwVHf8JLtPrv2GUXFW6v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-G==", "kid":"MwVHf8JLtPrv2GUXFW7v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-H==", "kid":"MwVHf8JLtPrv2GUXFW8v-A=="}\
    ],\
    "type":"temporary"\
})
#define AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_E_H_LEN   AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_LICENSE_RESPONSE_3_KIDS_ALL  TO_STRING(\
{\
  "keys":[\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-A==", "kid":"LwVHf8JLtPrv2GUXFW2v-A=="},\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-B==", "kid":"0DdtU9od-Bh5L3xbv0Xf-A=="},\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-C==", "kid":"0DdtU9od-Bh5L3xbv1Xf-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-A==", "kid":"MwVHf8JLtPrv2GUXFW2v-A=="}\
    ],\
    "type":"temporary"\
})
#define AVCU_CDM_TEST_LICENSE_RESPONSE_3_KIDS_ALL_LEN   AVCU_CDM_TEST_USE_STRLEN

// removed common kids added already by above initdata by previous loop
#define AVCU_CDM_TEST_LICENSE_RESPONSE_3B_KIDS_ALL  TO_STRING(\
{\
  "keys":[\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-A==", "kid":"LwVHf8JLtPrv2GUXFW2v-A=="},\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-C==", "kid":"0DdtU9od-Bh5L3xbv1Xf-A=="}\
    ],\
    "type":"temporary"\
})
#define AVCU_CDM_TEST_LICENSE_RESPONSE_3B_KIDS_ALL_LEN   AVCU_CDM_TEST_USE_STRLEN

/* same as 1 */
#define AVCU_CDM_TEST_LICENSE_RESPONSE_4_KIDS_ALL  TO_STRING(\
{\
  "keys":[\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-A==", "kid":"LwVHf8JLtPrv_GUXFW2v-A=="},\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-B==", "kid":"0DdtU9od-Bh5L3xbv0Xf-A=="}\
    ],\
    "type":"temporary"\
})
#define AVCU_CDM_TEST_LICENSE_RESPONSE_4_KIDS_ALL_LEN   AVCU_CDM_TEST_USE_STRLEN

#define AVCU_CDM_TEST_LICENSE_RESPONSE_5_VLARGE_KIDS_ALL  TO_STRING(\
{\
  "keys":[\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-A==", "kid":"MxVHf8JLtPrv2GUXFW2v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-B==", "kid":"MEdtU9odeBh5L3xbv0Xf-A=="},\
    {"kty":"oct", "k":"tQ0bJVWb6b0KPL6KtZIy-C==", "kid":"MxVHf8JLtPrv2GUXFW3v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-D==", "kid":"MyVHf8JLtPrv2GUXFW4v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-E==", "kid":"MzVHf8JLtPrv2GUXFW5v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-F==", "kid":"M0VHf8JLtPrv2GUXFW6v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-G==", "kid":"M1VHf8JLtPrv2GUXFW7v-A=="},\
    {"kty":"oct", "k":"tR0bJVWb6b0KPL6KtZIy-H==", "kid":"M2VHf8JLtPrv2GUXFW8v-A=="}\
    ],\
    "type":"temporary"\
})
#define AVCU_CDM_TEST_LICENSE_RESPONSE_5_VLARGE_KIDS_ALL_LEN   AVCU_CDM_TEST_USE_STRLEN


#define AVCU_CDM_TEST_LICENSE_KID_NON_EXISTANT          {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16}

#define AVCU_CDM_TEST_LICENSE_1_KID_SZ                  VGC_DRM_HARDENING_IV_SIZE   /* 16 */
#define AVCU_CDM_TEST_LICENSE_1_KID_1                   {0x2f, 0x05, 0x47, 0x7f, 0xc2, 0x4b, 0xb4, 0xfa, 0xef, 0xfc, 0x65, 0x17, 0x15, 0x6d, 0xaf, 0xf8}
#define AVCU_CDM_TEST_LICENSE_1_KID_2                   {0xd0, 0x37, 0x6d, 0x53, 0xda, 0x1d, 0xf8, 0x18, 0x79, 0x2f, 0x7c, 0x5b, 0xbf, 0x45, 0xdf, 0xf8}
#define AVCU_CDM_TEST_LICENSE_1_KID_NON_EXISTANT        AVCU_CDM_TEST_LICENSE_KID_NON_EXISTANT

#define AVCU_CDM_TEST_LICENSE_2_KID_SZ                  VGC_DRM_HARDENING_IV_SIZE   /* 16 */
#define AVCU_CDM_TEST_LICENSE_2_KID_1                   {0xd0, 0x37, 0x6d, 0x53, 0xda, 0x1d, 0xf8, 0x18, 0x79, 0x2f, 0x7c, 0x5b, 0xbf, 0x45, 0xdf, 0xf8}
#define AVCU_CDM_TEST_LICENSE_2_KID_2                   {0x33, 0x05, 0x47, 0x7f, 0xc2, 0x4b, 0xb4, 0xfa, 0xef, 0xd8, 0x65, 0x17, 0x15, 0x6d, 0xaf, 0xf8}
#define AVCU_CDM_TEST_LICENSE_2_KID_3                   {0x30, 0x37, 0x6d, 0x53, 0xda, 0x1d, 0x78, 0x18, 0x79, 0x2f, 0x7c, 0x5b, 0xbf, 0x45, 0xdf, 0xf8}
#define AVCU_CDM_TEST_LICENSE_2_KID_4                   {0x33, 0x05, 0x47, 0x7f, 0xc2, 0x4b, 0xb4, 0xfa, 0xef, 0xd8, 0x65, 0x17, 0x15, 0x6d, 0xef, 0xf8}
#define AVCU_CDM_TEST_LICENSE_2_KID_5                   {0x33, 0x05, 0x47, 0x7f, 0xc2, 0x4b, 0xb4, 0xfa, 0xef, 0xd8, 0x65, 0x17, 0x15, 0x6e, 0x2f, 0xf8}
#define AVCU_CDM_TEST_LICENSE_2_KID_6                   {0x33, 0x05, 0x47, 0x7f, 0xc2, 0x4b, 0xb4, 0xfa, 0xef, 0xd8, 0x65, 0x17, 0x15, 0x6e, 0x6f, 0xf8}
#define AVCU_CDM_TEST_LICENSE_2_KID_7                   {0x33, 0x05, 0x47, 0x7f, 0xc2, 0x4b, 0xb4, 0xfa, 0xef, 0xd8, 0x65, 0x17, 0x15, 0x6e, 0xaf, 0xf8}
#define AVCU_CDM_TEST_LICENSE_2_KID_8                   {0x33, 0x05, 0x47, 0x7f, 0xc2, 0x4b, 0xb4, 0xfa, 0xef, 0xd8, 0x65, 0x17, 0x15, 0x6e, 0xef, 0xf8}
#define AVCU_CDM_TEST_LICENSE_2_KID_9                   {0x33, 0x05, 0x47, 0x7f, 0xc2, 0x4b, 0xb4, 0xfa, 0xef, 0xd8, 0x65, 0x17, 0x15, 0x6f, 0x2f, 0xf8}
#define AVCU_CDM_TEST_LICENSE_2_KID_NON_EXISTANT        AVCU_CDM_TEST_LICENSE_KID_NON_EXISTANT

#define AVCU_CDM_TEST_IV_1                              {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16}

// AVCU_CDM_TEST_DATA_LEN_RESULT.behaviour
#define AVCU_CDM_TEST_INITDATA_RETURN_NULL_DECRYPTER    0
#define AVCU_CDM_TEST_INITDATA_RETURN_DIFF_DECRYPTER    1
#define AVCU_CDM_TEST_INITDATA_RETURN_SAME_DECRYPTER    2
#define AVCU_CDM_TEST_INITDATA_RETURN_ANY_NON_NULL      3

#define AVCU_CDM_TEST_MEDIAKEY_MAX_LEN_ALLOWED          2048
#define AVCU_CDM_TEST_INITDATA_MAX_LEN_ALLOWED          2048
#define AVCU_CDM_TEST_APPDATA_MAX_LEN_ALLOWED           2048

#define PASS_FAIL_BASED_ON_SZ(max_sz, cur_sz)           ((cur_sz) <= (max_sz) ? AVCU_CDM_TEST_PASS : AVCU_CDM_TEST_FAIL)

#define AVCU_CDM_TEST_AVCU_SESSION_ID_1                 0x12345678
#define AVCU_CDM_TEST_AVCU_SESSION_ID_NULL              0U
#define AVCU_CDM_TEST_AVCU_SESSION_ID_NON_EXISTANT      0x12345000

extern uint8_t AVCU_CDM_TEST_KEY_ID_2[];
#define AVCU_CDM_TEST_KEY_ID_2_LEN  (16)

/* Variables */
extern AVCU_CDM_TEST_DATA_LEN_RESULT mediaKeySystemPosNeg_s[AVCU_CDM_CDD_NUM_KEYS];
extern AVCU_CDM_TEST_DATA_LEN_RESULT initDataPosNeg_s[AVCU_CDM_CDD_NUM_INITDATA];
extern AVCU_CDM_TEST_DATA_LEN_RESULT appDataPosNeg_s[AVCU_CDM_CDD_NUM_APPDATA];
extern AVCU_CDM_TEST_EXPECTED_DATA licenseRequestPosNeg_4_1_s[];
extern AVCU_CDM_TEST_EXPECTED_DATA licenseRequestPosNeg_4_2_s[];
extern bool generatekey_exp_ret_initdata[AVCU_CDM_CDD_NUM_INITDATA];
extern bool mediakeyupdate_exp_ret_initdata[AVCU_CDM_CDD_NUM_INITDATA];

/* Functions */
SYSTEM_STATUS avcuTestCdm_UpdateStringLengths(void);
int avcuTestCdmCheckAll(int first, ...);

#endif /* #ifndef _AVCU_CLIENT_TEST_CDM_COMMON_CLI_SVR_H_ */


