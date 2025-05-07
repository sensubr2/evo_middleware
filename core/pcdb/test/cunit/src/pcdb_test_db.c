#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* project include files */
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_test.h"
#include "pcdbif.h"
#define PCDB_MAX_TEST_CASES 63

XUSHORT pcdb_max_testcases = PCDB_MAX_TEST_CASES;
pcdb_test_case_struct gpcdbTestStruct[PCDB_MAX_TEST_CASES] = {
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1003,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3000,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1004,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3001,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_GENRE |
             SEARCH_ENUM_FIELD_REMINDER_STATUS |
             SEARCH_ENUM_FIELD_PDL_CONTENT_TYPE |
             SEARCH_ENUM_FIELD_BOOKING_TYPE |
             SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1005,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3002,
             E_PCDB_RECORD_STATUS_TO_RECORD        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_FED |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1006,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_OPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             0),
            0,
            1294901640,
            0,
            3003,
             E_PCDB_RECORD_STATUS_STARTING_RECORD  ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_END_TIME |
             SEARCH_ENUM_FIELD_RECORD_STATUS |
             SEARCH_ENUM_FIELD_PDL_DOWNLOAD_STATUS |
             SEARCH_ENUM_FIELD_CONTENT_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1007,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_PARAM_TYPE_KEEP |
             0),
            0,
            1294901640,
            0,
            3004,
             E_PCDB_RECORD_STATUS_ENDING_RECORD    ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_PUSH_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_GENRE |
             SEARCH_NUM_FIELD_SUB_GENRE |
             SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1008,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3005,
             E_PCDB_RECORD_STATUS_ENDED            ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_SERIES_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1009,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT |
             PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV |
             PCDB_SEARCH_PROP_FLAG_OPPV | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3006,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_HELP_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_PARENTAL_RATING |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1010,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             0),
            0,
            1294901640,
            0,
            3007,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1011,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_OPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             0),
            0,
            1294901640,
            0,
            3008,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_FED |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1012,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3009,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ENDED           ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_TRAILER_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_ENUM_FIELD_REMINDER_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1013,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             0),
            0,
            1294901640,
            0,
            3010,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_REMINDED    ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_NUM_FIELD_END_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1014,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3011,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_TO_REMIND   ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_REMOTE,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1015,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_OPPV  | 
             PCDB_PARAM_TYPE_KEEP |
             0),
            0,
            1294901640,
            0,
            3012,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_NUM_FIELD_FED |
             SEARCH_NUM_FIELD_PARENTAL_RATING |
             SEARCH_ENUM_FIELD_RECORD_STATUS |
             SEARCH_ENUM_FIELD_CONTENT_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1016,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV |
             PCDB_SEARCH_PROP_FLAG_OPPV | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3013,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1017,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             0),
            0,
            1294901640,
            0,
            3014,
             E_PCDB_RECORD_STATUS_TO_RECORD        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_ENUM_FIELD_PDL_CONTENT_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1018,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV |
             PCDB_SEARCH_PROP_FLAG_OPPV | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3015,
             E_PCDB_RECORD_STATUS_STARTING_RECORD  ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_ENUM_FIELD_PDL_DOWNLOAD_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1019,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             0),
            0,
            1294901640,
            0,
            3016,
             E_PCDB_RECORD_STATUS_ENDING_RECORD    ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_PUSH_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1020,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             0),
            0,
            1294901640,
            0,
            3017,
             E_PCDB_RECORD_STATUS_ENDED            ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_SERIES_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1021,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3018,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_HELP_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_ENUM_FIELD_BOOKING_TYPE |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1022,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_OPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3019,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_GENRE |
             SEARCH_NUM_FIELD_SUB_GENRE |
             SEARCH_ENUM_FIELD_RECORD_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1023,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_OPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             0),
            0,
            1294901640,
            0,
            3020,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1024,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3021,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ENDED           ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_TRAILER_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_FED |
             SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1025,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             0),
            0,
            1294901640,
            0,
            3022,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_REMINDED    ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1026,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_SD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3023,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_TO_REMIND   ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_REMOTE,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_ENUM_FIELD_REMINDER_STATUS |
             SEARCH_ENUM_FIELD_CONTENT_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1027,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3024,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_END_TIME|
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1028,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3025,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1029,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3026,
             E_PCDB_RECORD_STATUS_TO_RECORD        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1030,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3027,
             E_PCDB_RECORD_STATUS_STARTING_RECORD  ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_NUM_FIELD_PARENTAL_RATING |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1031,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3028,
             E_PCDB_RECORD_STATUS_ENDING_RECORD    ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_PUSH_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_GENRE |
             SEARCH_ENUM_FIELD_RECORD_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1032,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3029,
             E_PCDB_RECORD_STATUS_ENDED            ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_SERIES_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1033,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3030,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_HELP_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_ENUM_FIELD_PDL_CONTENT_TYPE |
             SEARCH_ENUM_FIELD_BOOKING_TYPE |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1034,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3031,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1035,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3032,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1036,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3033,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ENDED           ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_TRAILER_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_ENUM_FIELD_CONTENT_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1037,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3034,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_REMINDED    ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_ENUM_FIELD_RECORD_STATUS|
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1038,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3035,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_TO_REMIND   ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_REMOTE,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_SUB_GENRE |
             SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1039,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3036,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_ENUM_FIELD_REMINDER_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1040,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3037,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_FED |
             SEARCH_NUM_FIELD_END_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1041,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3038,
             E_PCDB_RECORD_STATUS_TO_RECORD        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1042,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3039,
             E_PCDB_RECORD_STATUS_STARTING_RECORD  ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1043,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3040,
             E_PCDB_RECORD_STATUS_ENDING_RECORD    ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_PUSH_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_NUM_FIELD_PARENTAL_RATING |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1044,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3041,
             E_PCDB_RECORD_STATUS_ENDED            ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_SERIES_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_ENUM_FIELD_RECORD_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1045,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3042,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_HELP_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1046,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3043,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_GENRE |
             SEARCH_ENUM_FIELD_CONTENT_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1047,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3044,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_ENUM_FIELD_BOOKING_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1048,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3045,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ENDED           ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_TRAILER_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_ENUM_FIELD_PDL_CONTENT_TYPE  |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1049,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3046,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_REMINDED    ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1050,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3047,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_TO_REMIND   ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_REMOTE,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1051,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3048,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_END_TIME |
             SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1052,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3049,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_PARENTAL_RATING |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1053,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3050,
             E_PCDB_RECORD_STATUS_TO_RECORD        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_ENUM_FIELD_PDL_CONTENT_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1054,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3051,
             E_PCDB_RECORD_STATUS_STARTING_RECORD  ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_FED |
             SEARCH_ENUM_FIELD_RECORD_STATUS |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1055,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3052,
             E_PCDB_RECORD_STATUS_ENDING_RECORD    ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_PUSH_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1056,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3053,
             E_PCDB_RECORD_STATUS_ENDED            ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_SERIES_SIGNUP,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1057,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3054,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_HELP_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_ENUM_FIELD_REMINDER_STATUS |
             SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1058,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3055,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_ENUM_FIELD_CONTENT_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1059,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3056,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_DOWNLOADING      ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1060,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3057,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ENDED           ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_TRAILER_VIDEO,
            PCDB_BOOK_TYPE_DOWNLOAD,
            PCDB_BASE_BOOKING_TYPE_DOWNLOAD,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_NUM_FIELD_END_TIME |
             SEARCH_ENUM_FIELD_BOOKING_TYPE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1061,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3058,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_REMINDED    ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_GENRE |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1062,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3059,
            E_PCDB_RECORD_STATUS_ILLEGAL          ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_TO_REMIND   ,
            E_XCONTENT_STATUS_ILLEGAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_REMINDER,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_REMOTE,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_ENUM_FIELD_RECORD_STATUS |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1063,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3060,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1064,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3061,
             E_PCDB_RECORD_STATUS_RECORDING        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_PARTIAL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_EPG,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_SERIES_ID | 
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
    {   NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            1065,
            0,
            ((1 << PCDB_GENRE_SHIFT_BITS) | (2 << PCDB_SUB_GENRE_SHIFT_BITS) | (11 << PCDB_RATING_SHIFT_BITS) | (1 << PCDB_PROPFLAGS_SHIFT_BITS)),
            1294901580,
            1234,
            (PCDB_SEARCH_PROP_FLAG_HD_EVENT  | 
             PCDB_SEARCH_PROP_FLAG_IPPV  | 
             PCDB_SEARCH_PROP_FLAG_IS_VIEWED | 
             PCDB_SEARCH_PROP_FLAG_IS_LOCKED |
             PCDB_PARAM_TYPE_KEEP |
             PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE |
             PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE |
            0),
            0,
            1294901640,
            0,
            3062,
             E_PCDB_RECORD_STATUS_TO_RECORD        ,
            E_PCDB_DOWNLOAD_STATUS_ILLEGAL          ,
            E_PCDB_REMINDER_STATUS_ILLEGAL     ,
            E_XCONTENT_STATUS_ALL,
            PCDB_PDL_CONTENT_TYPE_UNDEF,
            PCDB_BOOK_TYPE_RECORDING,
            PCDB_BASE_BOOKING_TYPE_TIMER,
            PCDB_BOOKING_SOURCE_USER,
               {       
            1234,
            23456,
            1234,
            2345,
            5678,
            1295011800,
            12345,
            87654,
           {1234, 4567},
            1295011800,
            1295011800,
            12345,
            25,
            4,
            19,
            "abc",
            "abc",
            "abdbc"
           },
            "0",
            "X-Men",
            "X-Men",
            0,
            0,
            (SEARCH_STRING_FIELD_EVENT_TITLE |
             SEARCH_STRING_FIELD_SYNOPSIS | 
             SEARCH_ENUM_FIELD_CONTENT_STATUS | 
             SEARCH_ENUM_FIELD_CRITERIA_BITS |
             SEARCH_NUM_FIELD_PROGRAM_ID |
             SEARCH_NUM_FIELD_LOGICAL_CHANNEL |
             SEARCH_NUM_FIELD_START_TIME |
             SEARCH_ENUM_FIELD_RECORD_STATUS |
             SEARCH_ENUM_FIELD_PDL_CONTENT_TYPE |
             SEARCH_ENUM_FIELD_CONTENT_STATUS |
             SEARCH_ENUM_FIELD_BOOKING_SOURCE |
             0) 
         }
    },
};



