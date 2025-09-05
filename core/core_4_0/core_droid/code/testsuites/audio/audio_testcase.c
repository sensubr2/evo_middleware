/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name         : NDS Core-Droid
*  Task/Module Name     : AUDIO
*  File Name            : audio_testcase.c
*  Author               : Manjunath B
*  Originated           : 01/06/2011
*
*  Description          : Audio test cases
*
*************************************************************************/
/* ANSI */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "testsuite.h"

/* Intermodule includes */
#include "apisvm.h"
#include "coredbg.h"
#include "apisienq.h"
#include "apiinit.h"

#include "systemconfig.h"
#include "systemconfig_common.h"

/* Intramodule includes */
#include "audio_testcase.h"


/* MACRO DECLERATIONS */
#define  TEST_AUDIO_INVALID_VALUE         (50) /* Some invalid value */
#define  TEST_AUDIO_START_INDEX            (0) /* Audio languages stating index */
#define  TEST_AUDIO_MAX_SANITY_SCENARIO   (76) /* Audio i/p matrices array count */
#define  TEST_AUDIO_MAX_OVERRIDE_SCENARIO (28) /* Audio override related arrays */

#define TEST_AUDIO_OVERRIDE_FIELD_COUNT 11


/* STRUCTURE & UNION DECLERATIONS */
typedef struct test_audio_sanity_data
{
    AUDIO_PREFERENCE     in_audio_pref;         /* To set audio preference LangOverType / TypeOverLang */
    DOLBYDIGITAL_STATUS  in_dd_status;          /* To set Digital Dolby status */
    ISO639               in_audio_lang_pref1;   /* To set Preference-1 audio lang*/
    ISO639               in_audio_lang_pref2;   /* To set Preference-2 audio lang*/
    ISO639               in_audio_lang_pref3;   /* To set Preference-3 audio lang*/
    LANG_PREF            out_audio_pref;        /* To check the o/p audio preference */
    ISO639               out_audio_lang;        /* To check the o/p audio language */
    AUDIO_COMPONENT_TYPE out_audio_type;        /* To check the o/p audio type */
    USHORT               out_audio_index;       /* To check the o/p audio index */
}TEST_AUDIO_SANITY_DATA;

typedef struct test_audio_override_data
{
    DOLBYDIGITAL_STATUS               in_dd_status;               /* To set Digital Dolby status */
    ISO639                            in_audio_lang_pref1;        /* To set Preference-1 audio lang*/
    COMPONENT_OVERRIDE_SELECTION_TYPE in_override_selection_type; /* To set the override selection type */
    AUDIO_COMPONENT_TYPE              in_audio_type;              /* To set the override component type */
    UBYTE                             in_audio_index;             /* To set the audio index */
    ISO639                            in_override_lang;           /* To override the language */
    STATUS                            status;                     /* Check the o/p status */
    ISO639                            out_audio_lang;             /* Check the o/p audio lang */
    LANG_PREF                         out_audio_pref;             /* Check the o/p audio pref */
    AUDIO_COMPONENT_TYPE              out_audio_type;             /* Check the o/p audio type */
    USHORT                            out_audio_index;            /* To set or check the audio index */
}TEST_AUDIO_OVERRIDE_DATA;

/* STATIC FUNCTIONS DECLERATIONS */
static STATUS DROIDCONFIG_OpenDroidCfgFile(void);

/* ENUMS DECLERATIONS */
/* none */

/* STATIC VARIABLE DECLERATIONS */
/* none */


/*******************************************************************************
*   The below mentioned matrix based on the PMT audio descriptor of Evolution-DBS
*   Servive no - 989
*     1 - "heb" - ac3
*     2 - "eng" - ac3
*     3 - "eng" - mpeg2
*     4 - "fra" - mpeg2
********************************************************************************/

/* GLOBAL VARIABLE DECLERATIONS */
TEST_AUDIO_SANITY_DATA g_test_audio_sanity_data[TEST_AUDIO_MAX_SANITY_SCENARIO]  =
{           /*---------------------------------------------INPUT------------------------------------------------------------*//*--------------------OUTPUT---------------------*/

             /* DD Status==> DD_PREFERRED,  Audio pref==> LanguageOverType */
    /* 00 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      1},
    /* 01 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},      PREF1_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 02 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},      PREF1_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 03 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      1},
    /* 04 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},      PREF2_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 05 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},      PREF2_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 06 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      1},
    /* 07 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      PREF3_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 08 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},      DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO,      0},

             /* DD Status==> DD_PREFERRED,  Audio pref==> TypeOverLang */
    /* 09 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      1},
    /* 10 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},      PREF1_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 11 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},      PREF2_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 12 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      1},
    /* 13 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},      PREF2_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 14 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},      DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 15 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}},      PREF3_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 16 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      1},
    /* 17 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 18 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},      DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO,      0},

             /* DD Status==> DD_NOT_PREFERRED,  Audio pref==> LanguageOverType */
    /* 19 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},  PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 20 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},  PREF1_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 21 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},  PREF1_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 22 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}},  PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 23 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},  PREF2_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 24 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},  PREF2_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 25 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'e', 'n', 'g'}},  PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 26 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'h', 'e', 'b'}},  PREF3_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO,      0},
    /* 27 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},  DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},

             /* DD Status==> DD_NOT_PREFERRED,  Audio pref==> TypeOverLang */
    /* 28 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},  PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 29 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},  PREF2_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 30 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},  PREF1_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 31 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}},  PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 32 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},  DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 33 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},  PREF2_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 34 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}},  PREF3_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 35 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'e', 'n', 'g'}},  PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 36 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'h', 'e', 'b'}},  DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 37 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},  DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},

             /* DD Status==> DD_NEVER,  Audio pref==> LanguageOverType */
    /* 38 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},          PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 39 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},          PREF2_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 40 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},          PREF1_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 41 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}},          PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 42 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 43 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},          PREF2_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 44 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'e', 'n', 'g'}},          PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 45 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'h', 'e', 'b'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 46 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},

             /* DD Status==> DD_NEVER,  Audio pref==> TypeOverLang */
    /* 47 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},          PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 48 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},          PREF2_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 49 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},          PREF1_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 50 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}},          PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 51 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 52 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},          PREF2_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 53 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}},          PREF3_LANG,   {{'f', 'r', 'a'}}, MPEG_TWO_AUDIO, 3},
    /* 54 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'e', 'n', 'g'}},          PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 55 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'h', 'e', 'b'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},
    /* 56 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 2},

             /* DD Status==> DD_ONLY,  Audio pref==> LanguageOverType */
    /* 57 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},           PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 1},
    /* 58 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},           PREF1_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 59 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},           PREF2_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 60 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}},           PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 1},
    /* 61 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},           PREF2_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 62 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},           DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 63 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'e', 'n', 'g'}},           PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 1},
    /* 64 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},           DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 65 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},           DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO, 0},

              /* DD Status==> DD_ONLY,  Audio pref==> TypeOverLang */
    /* 66 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},           PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 1},
    /* 67 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'h', 'e', 'b'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},           PREF1_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 68 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},           PREF2_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 69 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}},           PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 1},
    /* 70 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'h', 'e', 'b'}}, {{'s', 'p', 'a'}},           PREF2_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 71 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},           DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 72 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'h', 'e', 'b'}},           PREF3_LANG,   {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 73 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'e', 'n', 'g'}},           PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 1},
    /* 74 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},           DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO, 0},
    /* 75 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},           DEFAULT_LANG, {{'h', 'e', 'b'}}, AC3_AUDIO, 0}
};


TEST_AUDIO_OVERRIDE_DATA g_test_audio_override_data[TEST_AUDIO_MAX_OVERRIDE_SCENARIO] = { {0} };

/* Below override data is reading from "droid.cfg file. */
#if 0
TEST_AUDIO_OVERRIDE_DATA g_test_audio_override_data[TEST_AUDIO_MAX_OVERRIDE_SCENARIO]  =
{
             /*-----------------------------------------INPUT--------------------------------------------------------------*/   /*------------------------------OUTPUT-----------------------------*/

              /* SelectionType==> COMPONENT_OVERRIDE_SELECTION_BY_TYPE, DD status==> DD_PREFERRED */
    /* 00 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'h', 'e', 'b'}},      OK,               {{'h', 'e', 'b'}}, OVERRIDE_LANG, AC3_AUDIO,      0},
    /* 01 */ {DD_PREFERRED, {{'h', 'i', 'n'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'e', 'n', 'g'}},      OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      1},
    /* 02 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'f', 'r', 'a'}},      AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 03 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'h', 'e', 'b'}},      AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 04 */ {DD_PREFERRED, {{'h', 'i', 'n'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'e', 'n', 'g'}},      OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 2},
    /* 05 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'f', 'r', 'a'}},      OK,               {{'f', 'r', 'a'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 3},

              /* SelectionType==> COMPONENT_OVERRIDE_SELECTION_BY_TYPE, DD status==> DD_ONLY */
    /* 06 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'h', 'e', 'b'}},           OK,               {{'h', 'e', 'b'}}, OVERRIDE_LANG, AC3_AUDIO,      0},
    /* 07 */ {DD_ONLY, {{'h', 'i', 'n'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'e', 'n', 'g'}},           OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      1},
    /* 08 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'f', 'r', 'a'}},           AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 09 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'h', 'e', 'b'}},           AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 10 */ {DD_ONLY, {{'h', 'e', 'b'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'e', 'n', 'g'}},           AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 11 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'f', 'r', 'a'}},           AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},

              /* SelectionType==> COMPONENT_OVERRIDE_SELECTION_BY_TYPE, DD status==> DD_NEVER */
    /* 12 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'h', 'e', 'b'}},          AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 13 */ {DD_NEVER, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'e', 'n', 'g'}},          AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 14 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'f', 'r', 'a'}},          AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 15 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'h', 'e', 'b'}},          AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 16 */ {DD_NEVER, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'e', 'n', 'g'}},          OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 2},
    /* 17 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'f', 'r', 'a'}},          OK,               {{'f', 'r', 'a'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 3},

              /* Override some invalid language */
    /* 18 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,  0, {{'s', 'p', 'a'}},          AUDIO_NOT_IN_USE, {{0}}, PREF1_LANG, NO_AUDIO, 0},

              /* SelectionType==>  COMPONENT_OVERRIDE_SELECTION_BY_INDEX */
    /* 19 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 0, {{0}},                      OK,   {{'h', 'e', 'b'}}, OVERRIDE_LANG, AC3_AUDIO,      0},
    /* 20 */ {DD_PREFERRED, {{'h', 'e', 'b'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 1, {{0}},                      OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      1},
    /* 21 */ {DD_PREFERRED, {{'h', 'e', 'b'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 2, {{0}},                      OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 2},
    /* 22 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 3, {{0}},                      OK,   {{'f', 'r', 'a'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 3},
    /* 23 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 4, {{0}},                      OK,   {{'h', 'e', 'b'}}, OVERRIDE_LANG, AC3_AUDIO,      0},
    /* 24 */ {DD_PREFERRED, {{'h', 'e', 'b'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 0, {{'f', 'r', 'a'}},          OK,   {{'f', 'r', 'a'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 3},
    /* 25 */ {DD_PREFERRED, {{'h', 'e', 'b'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 0, {{'e', 'n', 'g'}},          OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      1},
    /* 26 */ {DD_PREFERRED, {{'h', 'e', 'b'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 1, {{'e', 'n', 'g'}},          OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 2},
    /* 27 */ {DD_PREFERRED, {{'h', 'e', 'b'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 8, {{'e', 'n', 'g'}},          OK,   {{'h', 'e', 'b'}}, OVERRIDE_LANG, AC3_AUDIO,      0}
};
#endif

/*******************************************************************************
*   The below mentioned matrix based on the PMT audio descriptor of Evolution-DBS
*   Servive no - 027
*     1 - "eng" - mpeg2
*     2 - "rus" - mpeg2
*     3 - "eng" - ac3
********************************************************************************/
#if 0
/* GLOBAL VARIABLE DECLERATIONS */
TEST_AUDIO_SANITY_DATA g_test_audio_sanity_data[TEST_AUDIO_MAX_SANITY_SCENARIO]  =
{           /*---------------------------------------------INPUT------------------------------------------------------------*//*--------------------OUTPUT---------------------*/

             /* DD Status==> DD_PREFERRED,  Audio pref==> LanguageOverType */
    /* 00 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 01 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 02 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 03 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF2_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 04 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 05 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      PREF3_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 06 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},

             /* DD Status==> DD_PREFERRED,  Audio pref==> TypeOverLang */
    /* 07 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 08 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 09 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 10 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 11 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 12 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 13 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},

             /* DD Status==> DD_NOT_PREFERRED,  Audio pref==> LanguageOverType */
    /* 14 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 15 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 16 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 17 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF2_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 18 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 19 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      PREF3_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 20 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},

             /* DD Status==> DD_NOT_PREFERRED,  Audio pref==> TypeOverLang */
    /* 21 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 22 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 23 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 24 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF2_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 25 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 26 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      PREF3_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 27 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},

             /* DD Status==> DD_NEVER,  Audio pref==> LanguageOverType */
    /* 28 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 29 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 30 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 31 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF2_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 32 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 33 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      PREF3_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 34 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
             /* DD Status==> DD_NEVER,  Audio pref==> TypeOverLang */
    /* 35 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 36 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 37 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 38 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF2_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 39 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 40 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      PREF3_LANG,   {{'r', 'u', 's'}}, MPEG_TWO_AUDIO, 1},
    /* 41 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},

             /* DD Status==> DD_ONLY,  Audio pref==> LanguageOverType */
    /* 42 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 43 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 44 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 45 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 46 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 47 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 48 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
              /* DD Status==> DD_ONLY,  Audio pref==> TypeOverLang */
    /* 49 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 50 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}}, {{'f', 'r', 'a'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 51 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 52 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 53 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 54 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 55 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
};

TEST_AUDIO_OVERRIDE_DATA g_test_audio_override_data[TEST_AUDIO_MAX_OVERRIDE_SCENARIO]  =
{
             /*-----------------------------------------INPUT--------------------------------------------------------------*/   /*------------------------------OUTPUT-----------------------------*/

              /* SelectionType==> COMPONENT_OVERRIDE_SELECTION_BY_TYPE, DD status==> DD_PREFERRED */
    /* 00 */ {DD_PREFERRED, {{'r', 'u', 's'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'e', 'n', 'g'}},      OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      2},
    /* 01 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'r', 'u', 's'}},      AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 02 */ {DD_PREFERRED, {{'r', 'u', 's'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'e', 'n', 'g'}},      OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 03 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'r', 'u', 's'}},      OK,               {{'r', 'u', 's'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 1},

              /* SelectionType==> COMPONENT_OVERRIDE_SELECTION_BY_TYPE, DD status==> DD_ONLY */
    /* 04 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'e', 'n', 'g'}},      OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      2},
    /* 05 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'r', 'u', 's'}},      AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 06 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'e', 'n', 'g'}},      AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 07 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'r', 'u', 's'}},      AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},

              /* SelectionType==> COMPONENT_OVERRIDE_SELECTION_BY_TYPE, DD status==> DD_NEVER */
    /* 08 */ {DD_NEVER, {{'r', 'u', 's'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'e', 'n', 'g'}},      AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 09 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'r', 'u', 's'}},      AUDIO_NOT_IN_USE, {{0}},             PREF1_LANG,    NO_AUDIO,       0},
    /* 10 */ {DD_NEVER, {{'r', 'u', 's'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'e', 'n', 'g'}},      OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 11 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'r', 'u', 's'}},      OK,               {{'r', 'u', 's'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 1},

              /* Override some invalid language */
    /* 12 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,  0, {{'s', 'p', 'a'}},          AUDIO_NOT_IN_USE, {{0}}, PREF1_LANG, NO_AUDIO, 0},

              /* SelectionType==>  COMPONENT_OVERRIDE_SELECTION_BY_INDEX */
    /* 13 */ {DD_PREFERRED, {{'r', 'u', 's'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 0, {{0}},                      OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 14 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 1, {{0}},                      OK,   {{'r', 'u', 's'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 1},
    /* 15 */ {DD_PREFERRED, {{'r', 'u', 's'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 2, {{0}},                      OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      2},
    /* 16 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 4, {{0}},                      OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 17 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 0, {{'r', 'u', 's'}},          OK,   {{'r', 'u', 's'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 1},
    /* 18 */ {DD_PREFERRED, {{'r', 'u', 's'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 0, {{'e', 'n', 'g'}},          OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 19 */ {DD_PREFERRED, {{'r', 'u', 's'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 1, {{'e', 'n', 'g'}},          OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      2},
    /* 20 */ {DD_PREFERRED, {{'r', 'u', 's'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 8, {{'e', 'n', 'g'}},          OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0}
};
#endif

/*******************************************************************************
*   The below mentioned matrix based on the PMT audio descriptor of Get-Evolution
*   Servive no - 002
*      0 - "eng" - mpeg2
*      1 - "spa" - mpeg2
*      2 - "eng" - ac3
*      3 - "fra" - ac3
********************************************************************************/
#if 0
/* GLOBAL VARIABLE DECLERATIONS */
TEST_AUDIO_DATA g_test_audio_sanity_data[TEST_AUDIO_MAX_SANITY_SCENARIO]  =
{           /*---------------------------------------------INPUT---------------------------------------------------------*//*----------------------OUTPUT-----------------------*/

             /* DD Status==> DD_PREFERRED,  Audio pref==> LanguageOverType */
    /* 00 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 01 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},      PREF1_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO,      3},
    /* 02 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      PREF1_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 03 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 04 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO,      3},
    /* 05 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 06 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 07 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'s', 'p', 'a'}},      PREF3_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 08 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'r', 'u', 's'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},

             /* DD Status==> DD_PREFERRED,  Audio pref==> TypeOverLang */
    /* 09 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},      PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 10 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},      PREF1_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO,      3},
    /* 11 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO,      3},
    /* 12 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 13 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},      PREF2_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO,      3},
    /* 14 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 15 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},      PREF3_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO,      3},
    /* 16 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},      PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 17 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'s', 'p', 'a'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},
    /* 18 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'r', 'u', 's'}},      DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO,      2},

             /* DD Status==> DD_NOT_PREFERRED,  Audio pref==> LanguageOverType */
    /* 19 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},  PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 20 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},  PREF1_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO,      3},
    /* 21 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},  PREF1_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 22 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},  PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 23 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},  PREF2_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO,      3},
    /* 24 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},  PREF2_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 25 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},  PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 26 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},  PREF3_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO,      3},
    /* 27 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'r', 'u', 's'}},  DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},

             /* DD Status==> DD_NOT_PREFERRED,  Audio pref==> TypeOverLang */
    /* 28 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},  PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 29 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},  PREF2_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 30 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},  PREF1_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 31 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},  PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 32 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},  DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 33 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},  PREF2_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 34 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},  PREF3_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 35 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},  PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 36 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},  DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 37 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NOT_PREFERRED, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'r', 'u', 's'}},  DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},

             /* DD Status==> DD_NEVER,  Audio pref==> LanguageOverType */
    /* 38 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},          PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 39 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},          PREF2_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 40 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},          PREF1_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 41 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},          PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 42 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 43 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},          PREF2_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 44 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},          PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 45 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 46 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_NEVER, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'r', 'u', 's'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},

             /* DD Status==> DD_NEVER,  Audio pref==> TypeOverLang */
    /* 47 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},          PREF1_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 48 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},          PREF2_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 49 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},          PREF1_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 50 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},          PREF2_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 51 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 52 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},          PREF2_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 53 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}},          PREF3_LANG,   {{'s', 'p', 'a'}}, MPEG_TWO_AUDIO, 1},
    /* 54 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},          PREF3_LANG,   {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 55 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'f', 'r', 'a'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},
    /* 56 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_NEVER, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'r', 'u', 's'}},          DEFAULT_LANG, {{'e', 'n', 'g'}}, MPEG_TWO_AUDIO, 0},

             /* DD Status==> DD_ONLY,  Audio pref==> LanguageOverType */
    /* 57 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},           PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 58 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},           PREF1_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO, 3},
    /* 59 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},           PREF2_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO, 3},
    /* 60 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},           PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 61 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},           PREF2_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO, 3},
    /* 62 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},           DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 63 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},           PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 64 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'s', 'p', 'a'}},           DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 65 */ {AUDIO_LANGUAGE_PREFERRED_OVER_TYPE, DD_ONLY, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'r', 'u', 's'}},           DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO, 2},

              /* DD Status==> DD_ONLY,  Audio pref==> TypeOverLang */
    /* 66 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'e', 'n', 'g'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},           PREF1_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 67 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'f', 'r', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},           PREF1_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO, 3},
    /* 68 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},           PREF2_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO, 3},
    /* 69 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'e', 'n', 'g'}}, {{'r', 'u', 's'}},           PREF2_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 70 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'f', 'r', 'a'}}, {{'r', 'u', 's'}},           PREF2_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO, 3},
    /* 71 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'r', 'u', 's'}},           DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 72 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'s', 'p', 'a'}}, {{'f', 'r', 'a'}},           PREF3_LANG,   {{'f', 'r', 'a'}}, AC3_AUDIO, 3},
    /* 73 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'e', 'n', 'g'}},           PREF3_LANG,   {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 74 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'s', 'p', 'a'}},           DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO, 2},
    /* 75 */ {AUDIO_TYPE_PREFERRED_OVER_LANGUAGE, DD_ONLY, {{'i', 't', 'a'}}, {{'r', 'u', 's'}}, {{'r', 'u', 's'}},           DEFAULT_LANG, {{'e', 'n', 'g'}}, AC3_AUDIO, 2}
};


TEST_AUDIO_OVERRIDE g_test_audio_override_data[TEST_AUDIO_MAX_OVERRIDE_SCENARIO]  =
{
             /*-------------------------------------------INPUT-----------------------------------------------------------*//*------------------------------OUTPUT-------------------------------*/

              /* SelectionType==> COMPONENT_OVERRIDE_SELECTION_BY_TYPE, DD status==> DD_PREFERRED */
    /* 00 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'f', 'r', 'a'}},  OK,               {{'f', 'r', 'a'}}, OVERRIDE_LANG, AC3_AUDIO,      3},
    /* 01 */ {DD_PREFERRED, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'e', 'n', 'g'}},  OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      2},
    /* 02 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'s', 'p', 'a'}},  AUDIO_NOT_IN_USE, {{'e', 'n', 'g'}}, PREF1_LANG,    NO_AUDIO,       0},
    /* 03 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'f', 'r', 'a'}},  AUDIO_NOT_IN_USE, {{'e', 'n', 'g'}}, PREF1_LANG,    NO_AUDIO,       0},
    /* 04 */ {DD_PREFERRED, {{'s', 'p', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'e', 'n', 'g'}},  OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 05 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'s', 'p', 'a'}},  OK,               {{'s', 'p', 'a'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 1},

              /* SelectionType==> COMPONENT_OVERRIDE_SELECTION_BY_TYPE, DD status==> DD_ONLY */
    /* 06 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'f', 'r', 'a'}},       OK,               {{'f', 'r', 'a'}}, OVERRIDE_LANG, AC3_AUDIO,      3},
    /* 07 */ {DD_ONLY, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'e', 'n', 'g'}},       OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      2},
    /* 08 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'s', 'p', 'a'}},       AUDIO_NOT_IN_USE, {{'e', 'n', 'g'}}, PREF1_LANG,    NO_AUDIO,       0},
    /* 09 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'f', 'r', 'a'}},       AUDIO_NOT_IN_USE, {{'e', 'n', 'g'}}, PREF1_LANG,    NO_AUDIO,       0},
    /* 10 */ {DD_ONLY, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'e', 'n', 'g'}},       AUDIO_NOT_IN_USE, {{'f', 'r', 'a'}}, PREF1_LANG,    NO_AUDIO,       0},
    /* 11 */ {DD_ONLY, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'s', 'p', 'a'}},       AUDIO_NOT_IN_USE, {{'e', 'n', 'g'}}, PREF1_LANG,    NO_AUDIO,       0},

              /* SelectionType==> COMPONENT_OVERRIDE_SELECTION_BY_TYPE, DD status==> DD_NEVER */
    /* 12 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'f', 'r', 'a'}},      AUDIO_NOT_IN_USE, {{'e', 'n', 'g'}}, PREF1_LANG,    NO_AUDIO,       0},
    /* 13 */ {DD_NEVER, {{'s', 'p', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'e', 'n', 'g'}},      AUDIO_NOT_IN_USE, {{'s', 'p', 'a'}}, PREF1_LANG,    NO_AUDIO,       0},
    /* 14 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,      0, {{'s', 'p', 'a'}},      AUDIO_NOT_IN_USE, {{'e', 'n', 'g'}}, PREF1_LANG,    NO_AUDIO,       0},
    /* 15 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'f', 'r', 'a'}},      AUDIO_NOT_IN_USE, {{'e', 'n', 'g'}}, PREF1_LANG,    NO_AUDIO,       0},
    /* 16 */ {DD_NEVER, {{'s', 'p', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'e', 'n', 'g'}},      OK,               {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 17 */ {DD_NEVER, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, MPEG_TWO_AUDIO, 0, {{'s', 'p', 'a'}},      OK,               {{'s', 'p', 'a'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 1},

              /* Override some invalid language */
    /* 18 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_TYPE, AC3_AUDIO,  0, {{'r', 'u', 's'}},      AUDIO_NOT_IN_USE, {{'e', 'n', 'g'}}, PREF1_LANG, NO_AUDIO,     0},

              /* SelectionType==>  COMPONENT_OVERRIDE_SELECTION_BY_INDEX */
    /* 19 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 3, {0},                    OK,   {{'f', 'r', 'a'}}, OVERRIDE_LANG, AC3_AUDIO,      3},
    /* 20 */ {DD_PREFERRED, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 2, {0},                    OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      2},
    /* 21 */ {DD_PREFERRED, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 0, {0},                    OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 22 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 1, {0},                    OK,   {{'s', 'p', 'a'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 1},
    /* 23 */ {DD_PREFERRED, {{'e', 'n', 'g'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 4, {0},                    OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 24 */ {DD_PREFERRED, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 0, {{'s', 'p', 'a'}},      OK,   {{'s', 'p', 'a'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 1},
    /* 25 */ {DD_PREFERRED, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 0, {{'e', 'n', 'g'}},      OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0},
    /* 26 */ {DD_PREFERRED, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 1, {{'e', 'n', 'g'}},      OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, AC3_AUDIO,      2},
    /* 27 */ {DD_PREFERRED, {{'f', 'r', 'a'}}, COMPONENT_OVERRIDE_SELECTION_BY_INDEX, AC3_AUDIO, 8, {{'e', 'n', 'g'}},      OK,   {{'e', 'n', 'g'}}, OVERRIDE_LANG, MPEG_TWO_AUDIO, 0}
};
#endif

/* STATIC FUNCTION DECLERATIONS */
/*  none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/* none */


/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */
/*******************************************************************************
*
*  Function Name   : Test_AUDIO_SanityScenarios()
*
*  Description     : Test to check the output audio language, audio type & audio
*                    index when passing the all type of i/p audio matrices.
*
*                 [Steps]:
*                    1)Get the x-connection of the current service.
*                    2)set the Audio preference as LanguageOverType/TypeOverLang
*                    3)set & Enquire the digital dolby status
*                    4)Set & Enquire the pref-1, pref-2, pref-3 languages
*                    5)Enquire the current audio index, current audio type &
*                      current audio language
*
*                 [PASS CRITERIA] : current audio lang, aduio type & audio index
*                           should match with array index o/p parameter.
*
*  Parameters      : [IN] array_index - Array index value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS Test_AUDIO_SanityScenarios(USHORT array_index)
{
    STATUS              status     = NOT_OK;
    STATUS              ret_status = NOT_OK;
    XCONNECTION         xconnection = 0;
    DOLBYDIGITAL_STATUS dd_status;
    ISO639              get_lang;
    USHORT              audio_index;
    LANG_PREF           audio_pref;
    USHORT              audio_type = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_AUDIO_SanityScenarios",
    "INPUT VALUES, array_index[%d]==>audio_pref=[%d], dd_status=[%d], PREF1_LANG=[%c%c%c], PREF2_LANG=[%c%c%c], PREF3_LANG=[%c%c%c]",
    array_index,
    g_test_audio_sanity_data[array_index].in_audio_pref,
    g_test_audio_sanity_data[array_index].in_dd_status,
    g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[0],
    g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[1],
    g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[2],
    g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[0],
    g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[1],
    g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[2],
    g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[0],
    g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[1],
    g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[2]));

    do
    {
        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APIGetXConnectionByType, array_index=[%d]==> status=%d, xconnection=%d",
            array_index, status, xconnection));
            break;
        }

        /* API to set the Audio preference as LanguageOverType / TypeOverLang */
        status = APISetCoreConfigParam(SELECT_AUDIO_PREFERENCE,
                                      (void *)g_test_audio_sanity_data[array_index].in_audio_pref);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!! APISetCoreConfigParam, array_index=[%d]==> status=[%d], in_audio_pref=[%d]",
            array_index, status, g_test_audio_sanity_data[array_index].in_audio_pref));
            break;
        }

        /* API to set the digital dolby status */
        status = APISetDolbyDigitalEnableStatus(g_test_audio_sanity_data[array_index].in_dd_status);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!! APISetDolbyDigitalEnableStatus, array_index=[%d]==> status=[%d], in_dd_status=[%d]",
            array_index, status, g_test_audio_sanity_data[array_index].in_dd_status));
            break;
        }

        /* Enquire the digital dolby status */
        status = APIGetDolbyDigitalEnableStatus(&dd_status);
        if((OK != status) || (dd_status != g_test_audio_sanity_data[array_index].in_dd_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APIGetDolbyDigitalEnableStatus, array_index=[%d]==> status=[%d], in_dd_status=[%d], dd_status=[%d]",
            array_index, status, g_test_audio_sanity_data[array_index].in_dd_status, dd_status));
            break;
        }

        /* API to set the preference-1 language */
        status = APISetAudioPreferenceLanguage(PREF1_LANG,
                                               &(g_test_audio_sanity_data[array_index].in_audio_lang_pref1));
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APISetAudioPreferenceLanguage [PREF1_LANG], array_index=[%d]==> status=[%d], in_audio_lang_pref1=[%c%c%c]",
            array_index, status, g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[0],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[1],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[2]));
            break;
        }

        /* API to set the preference-2 language */
        status = APISetAudioPreferenceLanguage(PREF2_LANG,
                                               &(g_test_audio_sanity_data[array_index].in_audio_lang_pref2));
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APISetAudioPreferenceLanguage [PREF2_LANG], array_index=[%d]==> status=[%d], in_audio_lang_pref2=[%d]",
            array_index, status, g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[0],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[1],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[2]));
            break;
        }

        /* API to set the preference-3 language */
        status = APISetAudioPreferenceLanguage(PREF3_LANG,
                                               &(g_test_audio_sanity_data[array_index].in_audio_lang_pref3));
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APISetAudioPreferenceLanguage [PREF3_LANG], array_index=[%d]==> status=[%d]. in_audio_lang_pref3=[%d]",
            array_index, status, g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[0],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[1],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[2]));
            break;
        }

        /* To initialise the get_lang */
        memset(&get_lang, 0, sizeof(get_lang));

        /* Enquire the preferece-1 language */
        status = APIEnquireAudioPreferenceLanguage(PREF1_LANG, &get_lang);
        if((OK != status) ||
           (get_lang.lang[0] != g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[0]) ||
           (get_lang.lang[1] != g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[1]) ||
           (get_lang.lang[2] != g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[2]))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APIEnquireAudioPreferenceLanguage - PREF1_LANG, array_index=[%d]==> status=[%d], in_lang=[%c%c%c], get_lang=[%c%c%c]",
            array_index, status, g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[0],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[1],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref1.lang[2],
                                 get_lang.lang[0], get_lang.lang[1], get_lang.lang[2]));
            break;
        }

        /* To initialise the get_lang */
        memset(&get_lang, 0, sizeof(get_lang));

        /* Enquire the preference-2 language */
        status = APIEnquireAudioPreferenceLanguage(PREF2_LANG, &get_lang);
        if((OK != status) ||
           (get_lang.lang[0] != g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[0]) ||
           (get_lang.lang[1] != g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[1]) ||
           (get_lang.lang[2] != g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[2]))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APIEnquireAudioPreferenceLanguage - PREF2_LANG, array_index=[%d]==> status=[%d], in_lang=[%c%c%c], get_lang=[%c%c%c]",
            array_index, status, g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[0],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[1],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref2.lang[2],
                                 get_lang.lang[0], get_lang.lang[1], get_lang.lang[2]));
            break;
        }

        /* To initialise the get_lang */
        memset(&get_lang, 0, sizeof(get_lang));

        /* Enquire the preference-3 language */
        status = APIEnquireAudioPreferenceLanguage(PREF3_LANG, &get_lang);
        if((OK != status) ||
           (get_lang.lang[0] != g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[0]) ||
           (get_lang.lang[1] != g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[1]) ||
           (get_lang.lang[2] != g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[2]))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APIEnquireAudioPreferenceLanguage, PREF3_LANG, array_index=[%d]==> status=[%d], in_lang=[%c%c%c], get_lang=[%c%c%c]",
            array_index, status, g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[0],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[1],
                                 g_test_audio_sanity_data[array_index].in_audio_lang_pref3.lang[2],
                                 get_lang.lang[0], get_lang.lang[1], get_lang.lang[2]));
            break;
        }

        /* To initialise the get_lang */
        memset(&get_lang, 0, sizeof(get_lang));

        /* waiting to set the input audio languages */
        OSTimeDly(150);

        /* API to get the current audio language and its prefernce & compare
           with expected preference and expected audio lang */
        status = APIEnquireCurrentAudioLanguage(&audio_pref,
                                                &get_lang, xconnection);
        if((OK != status) ||
           (audio_pref != g_test_audio_sanity_data[array_index].out_audio_pref) ||
           (get_lang.lang[0] != g_test_audio_sanity_data[array_index].out_audio_lang.lang[0]) ||
           (get_lang.lang[1] != g_test_audio_sanity_data[array_index].out_audio_lang.lang[1]) ||
           (get_lang.lang[2] != g_test_audio_sanity_data[array_index].out_audio_lang.lang[2]))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APIEnquireCurrentAudioLanguage, array_index=[%d]==> status=[%d], audio_pref=[%d] out_lang=[%c%c%c] Lang=[%c%c%c]",
            array_index, status, audio_pref,
            g_test_audio_sanity_data[array_index].out_audio_lang.lang[0],
            g_test_audio_sanity_data[array_index].out_audio_lang.lang[1],
            g_test_audio_sanity_data[array_index].out_audio_lang.lang[2],
            get_lang.lang[0], get_lang.lang[1], get_lang.lang[2]));
            break;
        }

        /* API to enquire the current audio type(AC3 or MPEG2) & compare with the
           expected audio_type */
        status = APIEnquireCurrentAudioType(&audio_type, xconnection);
        if((OK != status) ||
           ((AUDIO_COMPONENT_TYPE)audio_type != g_test_audio_sanity_data[array_index].out_audio_type))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APIEnquireCurrentAudioType, array_index=[%d]==> status=[%d], out_audio_type=[%d], audio_type=[%d]",
            array_index, status, g_test_audio_sanity_data[array_index].out_audio_type, audio_type));
            break;
        }

         /* Enquire the current audio array_index & compare with expected o/p */
        status = APIEnquireCurrentAudioIndex(xconnection, &audio_index);
        if((OK != status) || (audio_index != g_test_audio_sanity_data[array_index].out_audio_index))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_SanityScenarios",
            "!!!!!APIEnquireCurrentAudioIndex, array_index=[%d]==> status=[%d], out_audio_idex=[%d], audio_index=[%d]",
            array_index, status, g_test_audio_sanity_data[array_index].out_audio_index, audio_index));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_AUDIO_SanityScenarios", "--- TESTCASE PASSED, array_index=[%d]", array_index));

    }while(FALSE);

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_AUDIO_SanityScenarios",
    "EXPECTED VALUES, array_index=[%d]==> audio_pref=[%d], Lang=[%c%c%c], Lang_Type=[%d], audio_index=[%d]",
    array_index,
    g_test_audio_sanity_data[array_index].out_audio_pref,
    g_test_audio_sanity_data[array_index].out_audio_lang.lang[0],
    g_test_audio_sanity_data[array_index].out_audio_lang.lang[1],
    g_test_audio_sanity_data[array_index].out_audio_lang.lang[2],
    g_test_audio_sanity_data[array_index].out_audio_type,
    g_test_audio_sanity_data[array_index].out_audio_index));

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_AUDIO_SanityScenarios",
    "ACTUAL VALUES,   array_index=[%d]==> audio_pref=[%d], Lang=[%c%c%c], Lang_Type=[%d], audio_index=[%d]",
    array_index, audio_pref, get_lang.lang[0], get_lang.lang[1], get_lang.lang[2],
    audio_type, audio_index));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : Test_AUDIO_OverrideTestcases()
*
*  Description     : Test to check the output audio language, audio type & audio
*                    array_index when overide the audio lang.
*
*                  [Steps]:
*                    1)Get the x-connection of the current service
*                    2)Set the Audio preference as LanguageOverType / TypeOverLang
*                    3)Set & Enquire the digital dolby status
*                    4)Set & Enquire the preference-1 language
*                    5)Override the lang declared in the array array_index.
*                    6)Get the current audio language and its prefernce & compare
*                      with expected preference and expected audio lang
*                    7)Enquire the current audio type(AC3 or MPEG2) & compare
*                      with the expected audio_type
*                    8)Enquire the current audio array_index & compare with expected
*                      output
*
*                  [PASS CRITERIA] : Override audio lang, aduio type & audio array_index
*                           should match with array array_index o/p parameter.
*
*  Parameters      : [IN] array_index ==> Array array_index value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS Test_AUDIO_OverrideTestcases(USHORT array_index)
{
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    XCONNECTION         xconnection;
    ISO639              get_lang;
    LANG_PREF           audio_pref;
    DOLBYDIGITAL_STATUS dd_status;
    USHORT              audio_index;
    USHORT              audio_type;
    COMPONENT_OVERRIDE_SELECTION_INFO override_info;
	
	status = DROIDCONFIG_OpenDroidCfgFile();
    if (status != OK)
    {
      DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Test_AUDIO_OverrideTestcases",
      "DROIDCONFIG_GetTestData failed, status=[%d]. Marking test case as FAILED.", status));
      return NOT_OK;
    }
	
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_AUDIO_OverrideTestcases",
    "INPUT VALUES, array_index=[%d]==>dd_status=[%d], selection_type=[%d], audio_type=[%d], audio_index=[%d], OVERRIDE_LANG=[%c%c%c]",
    array_index,
    g_test_audio_override_data[array_index].in_dd_status,
    g_test_audio_override_data[array_index].in_override_selection_type,
    g_test_audio_override_data[array_index].in_audio_type,
    g_test_audio_override_data[array_index].in_audio_index,
    g_test_audio_override_data[array_index].in_override_lang.lang[0],
    g_test_audio_override_data[array_index].in_override_lang.lang[1],
    g_test_audio_override_data[array_index].in_override_lang.lang[2]));

    do
    {
        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!!APIGetXConnectionByType - FAILED, array_index=[%d]==> status=%d, xconnection=%d",
            array_index, status, xconnection));
            break;
        }

        /* API to set the Audio preference as LanguageOverType / TypeOverLang */
        status = APISetCoreConfigParam(SELECT_AUDIO_PREFERENCE,
                                      (void *)AUDIO_LANGUAGE_PREFERRED_OVER_TYPE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!! APISetCoreConfigParam - FAILED, array_index=[%d]==> status=[%d]",
            array_index, status));
            break;
        }

        /* API to set the dolby status */
        status = APISetDolbyDigitalEnableStatus(g_test_audio_override_data[array_index].in_dd_status);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!! APISetDolbyDigitalEnableStatus - FAILED, array_index=[%d]==> status=[%d], in_dd_status=[%d]",
            array_index, status, g_test_audio_override_data[array_index].in_dd_status));
            break;
        }

        /* Enquire the dolby status */
        status = APIGetDolbyDigitalEnableStatus(&dd_status);
        if((OK != status) ||
           (dd_status != g_test_audio_override_data[array_index].in_dd_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!!APIGetDolbyDigitalEnableStatus - FAILED, array_index=[%d]==> status=[%d], in_dd_status=[%d], dd_status=[%d]",
            array_index, status, g_test_audio_override_data[array_index].in_dd_status, dd_status));
            break;
        }

        /* API to set the preference-1 language */
        status = APISetAudioPreferenceLanguage(PREF1_LANG,
                                               &(g_test_audio_override_data[array_index].in_audio_lang_pref1));
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!!APISetAudioPreferenceLanguage [PREF1_LANG] - FAILED, array_index=[%d]==> status=[%c%c%c]",
            array_index, status, g_test_audio_override_data[array_index].in_audio_lang_pref1.lang[0],
                                 g_test_audio_override_data[array_index].in_audio_lang_pref1.lang[1],
                                 g_test_audio_override_data[array_index].in_audio_lang_pref1.lang[2]));
            break;
        }

        /* To initialise the get_lang */
        memset(&get_lang, 0, sizeof(get_lang));

        /* waiting to set the input audio language */
        OSTimeDly(150);

        /* Enquire the current audio language & check with expected o/p */
        status = APIEnquireCurrentAudioLanguage(&audio_pref,
                                                &get_lang, xconnection);
        if((OK != status) ||
           (PREF1_LANG != audio_pref) ||
           (get_lang.lang[0] != g_test_audio_override_data[array_index].in_audio_lang_pref1.lang[0]) ||
           (get_lang.lang[1] != g_test_audio_override_data[array_index].in_audio_lang_pref1.lang[1]) ||
           (get_lang.lang[2] != g_test_audio_override_data[array_index].in_audio_lang_pref1.lang[2]))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!!APIEnquireCurrentAudioLanguage - FAILED, array_index=[%d]==> status=[%d], audio_pref=[%d] out_lang=[%c%c%c] Lang=[%c%c%c]",
            array_index, status, audio_pref,
            g_test_audio_override_data[array_index].in_audio_lang_pref1.lang[0],
            g_test_audio_override_data[array_index].in_audio_lang_pref1.lang[1],
            g_test_audio_override_data[array_index].in_audio_lang_pref1.lang[2],
            get_lang.lang[0], get_lang.lang[1], get_lang.lang[2]));
            break;
        }

        override_info.comp_type              = CT_AUDIO;
        override_info.comp_override_sel_type = g_test_audio_override_data[array_index].in_override_selection_type;

        /* Initialising audio_type value for first 18 testcases(array idexes)
           and  initialising the audio_index type for remaining testacses(array indexes)*/
        if(array_index <= 18)
        {
            override_info.value.audio_comp_type = g_test_audio_override_data[array_index].in_audio_type;
        }
        else
        {
            override_info.value.index = g_test_audio_override_data[array_index].in_audio_index;
        }

        /* Override the array array_index i/p lang */
        status = APISelectOverrideLanguage(&g_test_audio_override_data[array_index].in_override_lang,
                                           &override_info);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!! APISelectOverrideLanguage - FAILED, status=[%d], in_override_lang[%c%c%c]",
            status, g_test_audio_override_data[array_index].in_override_lang.lang[0],
                    g_test_audio_override_data[array_index].in_override_lang.lang[1],
                    g_test_audio_override_data[array_index].in_override_lang.lang[2]));
            break;
        }

        /* To initialise the get_lang */
        memset(&get_lang, 0, sizeof(get_lang));

        /* waiting to set the override audio language */
        OSTimeDly(150);

        /* API to get the current audio language and its prefernce & compare
           with expected preference and expected audio lang */
        status = APIEnquireCurrentAudioLanguage(&audio_pref,
                                                &get_lang, xconnection);
        if(status != g_test_audio_override_data[array_index].status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!!APIEnquireCurrentAudioLanguage - FAILED, array_index=[%d]==> status=[%d]",
            array_index, status));
            break;
        }

        if(OK == status)
        {
            if((audio_pref != g_test_audio_override_data[array_index].out_audio_pref) ||
               (get_lang.lang[0] != g_test_audio_override_data[array_index].out_audio_lang.lang[0]) ||
               (get_lang.lang[1] != g_test_audio_override_data[array_index].out_audio_lang.lang[1]) ||
               (get_lang.lang[2] != g_test_audio_override_data[array_index].out_audio_lang.lang[2]))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_AUDIO_OverrideTestcases",
                "!!!!! APIEnquireCurrentAudioLanguage - FAILED, array_index=[%d], audio_pref=[%d], out_lang=[%c%c%c] Lang=[%c%c%c]",
                array_index, audio_pref,
                g_test_audio_override_data[array_index].out_audio_lang.lang[0],
                g_test_audio_override_data[array_index].out_audio_lang.lang[1],
                g_test_audio_override_data[array_index].out_audio_lang.lang[2],
                get_lang.lang[0], get_lang.lang[1], get_lang.lang[2]));
                break;
            }
        }

        /* API to enquire the current audio type(AC3 or MPEG2) & compare with the
           expected audio_type */
        status = APIEnquireCurrentAudioType(&audio_type, xconnection);
        if((status != g_test_audio_override_data[array_index].status) ||
           ((AUDIO_COMPONENT_TYPE)audio_type != g_test_audio_override_data[array_index].out_audio_type))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!!APIEnquireCurrentAudioType - FAILED, array_index=[%d]==> status=[%d], out_audio_type=[%d], audio_type=[%d]",
            array_index, status, g_test_audio_override_data[array_index].out_audio_type, audio_type));
            break;
        }

        /* Enquire the current audio array_index & compare with expected o/p */
        status = APIEnquireCurrentAudioIndex(xconnection, &audio_index);
        if((status != g_test_audio_override_data[array_index].status) ||
           (audio_index != g_test_audio_override_data[array_index].out_audio_index))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_OverrideTestcases",
            "!!!!!APIEnquireCurrentAudioIndex - FAILED, array_index=[%d]==> status=[%d], in_audio_idex=[%d], audio_index=[%d]",
            array_index, status, g_test_audio_override_data[array_index].out_audio_index, audio_index));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_AUDIO_OverrideTestcases","--- TESTCASE PASSED, array_index=[%d]", array_index));

    }while(FALSE);

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_AUDIO_OverrideTestcases",
    "EXPECTED VALUES, array_index=[%d]==> audio_pref=[%d], Lang=[%c%c%c], Lang_Type=[%d], audio_index=[%d]",
    array_index,
    g_test_audio_override_data[array_index].out_audio_pref,
    g_test_audio_override_data[array_index].out_audio_lang.lang[0],
    g_test_audio_override_data[array_index].out_audio_lang.lang[1],
    g_test_audio_override_data[array_index].out_audio_lang.lang[2],
    g_test_audio_override_data[array_index].out_audio_type,
    g_test_audio_override_data[array_index].out_audio_index));

     DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_AUDIO_OverrideTestcases",
    "ACTUAL VALUES,   array_index=[%d]==> audio_pref=[%d], Lang=[%c%c%c], Lang_Type=[%d], audio_index=[%d]",
    array_index, audio_pref, get_lang.lang[0], get_lang.lang[1], get_lang.lang[2],
    audio_type, audio_index));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : Test_AUDIO_GetAudioLangs()
*
*  Description     : Function to get language description of the current service
*
*                  [Steps]:
*                    1)Get the x-connection and service reference of the
*                      current service
*                    2)APINumAudioLangs  to counts the number of audio langs in
*                      the PMT for a specified service on a given xconnection
*                    3)APIGetAudioLangDescEx to get the lang desc for all langs
*                      of the current service
*
*                 [PASSED criteria] - APIGetAudioLangDescEx should return OK.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS Test_AUDIO_GetAudioLangs(ISO639 *desc_lang, AUDIO_COMPONENT_TYPE *desc_type)
{
    STATUS         status         = OK;
    STATUS         ret_status     = NOT_OK;
    XCONNECTION    xconnection;
    SERVICE_REF    service_ref    = {0};
    SERVICE_STATUS service_status = SS_SERVICE_UNAVAILABLE;
    USHORT         language_count = 0;
    AUDIO_DESC_EX  *descriptor    = NULL;
    USHORT         count = 0, loop_count;

    do
    {
        if((NULL == desc_lang) || (NULL == desc_type))
        {
            break;
        }
        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_GetAudioLangs",
            "!!!!!APIGetXConnectionByType - FAILED, status=%d, xconnection=%d",
            status, xconnection));
            break;
        }

         /* API to get the service reference */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                         xconnection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_GetAudioLangs",
            "!!!!! APICurrentServiceStatus - FAILED, status=[%d]", status));
            break;
        }

        /* API to set the dolby status */
        status = APISetDolbyDigitalEnableStatus(DD_PREFERRED);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_GetAudioLangs",
            "!!!!! APISetDolbyDigitalEnableStatus - FAILED, status=[%d]", status));
            break;
        }

        /* API to counts the number of audio langs in the PMT for a specified
           service on a given xconnection.*/
        status = APINumAudioLangs(&service_ref, &language_count, xconnection);
        if((OK != status) || (language_count == 0))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_GetAudioLangs",
            "!!!!! APINumAudioLangs - FAILED, status=[%d], language_count=[%d]",
            status, language_count));
            break;
        }

        /* memory allocation to get desc for all langs of the current service */
        descriptor = APIMalloc(sizeof(AUDIO_DESC_EX) * language_count);
        if(NULL == descriptor)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_GetAudioLangs", "!!!!! Memory allocation FAILED"));
            break;
        }

        /* API to get the lang desc for all langs of the current service */
        status = APIGetAudioLangDescEx(xconnection, &service_ref,
                                       TEST_AUDIO_START_INDEX,
                                       &language_count, descriptor);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_AUDIO_GetAudioLangs",
            "!!!!! APIGetAudioLangDescEx - FAILED, status=[%d]", status));
            break;
        }
        /* Assigning the langauge & type present in the PMT to the desc_type & desc_lang */
        if(language_count == 1)
        {
            *desc_lang = descriptor[0].lang;
            *desc_type = descriptor[0].type;
            ret_status = OK;
        }
        else
        {
            for(count = 0; count < language_count; count++)
            {
                for(loop_count = (count + 1); loop_count < language_count; loop_count++)
                {
                    if((descriptor[count].lang.lang[0] == descriptor[loop_count].lang.lang[0]) &&
                       (descriptor[count].lang.lang[1] == descriptor[loop_count].lang.lang[1]) &&
                       (descriptor[count].lang.lang[2] == descriptor[loop_count].lang.lang[2]))
                    {
                        break;
                    }
                    if(loop_count == (language_count - 1))
                    {
                        *desc_lang = descriptor[count].lang;
                        *desc_type = descriptor[count].type;
                        ret_status = OK;
                    }
                }
                if(OK == ret_status)
                {
                    break;
                }
                if(count == (language_count - 1))
                {
                    *desc_lang = descriptor[0].lang;
                    *desc_type = AC3_AUDIO;
                    ret_status = OK;
                }
            }
        }

    }while(FALSE);

    if(NULL != descriptor)
    {
        /* API to free the allocated memory */
        APIFree(descriptor);
    }

    return(ret_status);
}



        /******************************************************************
        *               API Level Testcases
        *******************************************************************/

/*******************************************************************************
*
*  Function Name   : AUDIO_101_GetNumOfAudioLangs()
*
*  Description     : Test to get the number of audio langs present in the current
*                    service by passing all valid params
*
*                  [Steps]:
*                    1)Get the x-connection and service reference of the
*                      current service
*                    2)Get the number of audio languages in the current service
*                      using APINumAudioLangs
*                  [PASS Criteria] : APINumAudioLangs shall return the status
*                    OK & language_count should be more than 0
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_101_GetNumOfAudioLangs()
{
    STATUS         ret_status     = NOT_OK;
    STATUS         status         = NOT_OK;
    XCONNECTION    xconnection    = 0;
    SERVICE_REF    service_ref    = {0};
    SERVICE_STATUS service_status = SS_SERVICE_UNAVAILABLE;
    USHORT         language_count = 0;

    do
    {
        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_101_GetNumOfAudioLangs",
            "!!!!! APIGetXConnectionByType - FAILED, status=[%d]", status));
            break;
        }

        /* API to get the service reference */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                         xconnection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_101_GetNumOfAudioLangs",
            "!!!!! APICurrentServiceStatus - FAILED, status=[%d]", status));
            break;
        }

        /* API to counts the number of audio langs in the PMT for a specified
           service on a given xconnection.*/
        status = APINumAudioLangs(&service_ref, &language_count, xconnection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_101_GetNumOfAudioLangs",
            "!!!!! TESTCASE FAILED, status=[%d], language_count=[%d]",
            status, language_count));
            break;
        }
        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_101_GetNumOfAudioLangs", "--- TESTCASE PASSED"));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : AUDIO_102_GetNumOfAudioLangsForNullParam()
*
*  Description     : Testcase to test the number of audio langs present in the
*                    service by passing NULL service_ref & NULL lang_count
*
*                  [Steps]:
*                    1)Get the x-connection and service reference of the
*                      current service
*                    2)Get the number of audio languages of the current service
*                      using APINumAudioLangs by passing NULL params.
*
*                  [PASS Criteria] : APINumAudioLangs shall return the status
*                    ERROR
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_102_GetNumOfAudioLangsForNullParam()
{
    STATUS         ret_status     = NOT_OK;
    STATUS         status         = NOT_OK;
    XCONNECTION    xconnection    = 0;
    SERVICE_REF    service_ref    = {0};
    SERVICE_STATUS service_status = SS_SERVICE_UNAVAILABLE;
    USHORT         language_count = 0;

    do
    {
        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_102_GetNumOfAudioLangsForNullParam",
            "!!!!! APIGetXConnectionByType - FAILED, status=[%d]", status));
            break;
        }

         /* API to get the service reference */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                         xconnection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_102_GetNumOfAudioLangsForNullParam",
            "!!!!! APICurrentServiceStatus - FAILED, status=[%d]", status));
            break;
        }

        /* API to counts the number of audio langs in the PMT for a specified
           service on a given xconnection by Passing NULL service reference */
        status = APINumAudioLangs(NULL, &language_count, xconnection);
        if(ERROR != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_102_GetNumOfAudioLangsForNullParam",
            "!!!!! APINumAudioLangs - FAILED [serice_ref = NULL], status=[%d]",
            status));
            break;
        }

        /* API to counts the number of audio langs in the PMT for a specified
           service on a given xconnection by Passing NULL o/p pointer */
        status = APINumAudioLangs(&service_ref, NULL, xconnection);
        if(ERROR != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_102_GetNumOfAudioLangsForNullParam",
            "!!!!! APINumAudioLangs - FAILED [language count=NULL], status=[%d]",
            status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_102_GetNumOfAudioLangsForNullParam", "--- TESTCASE PASSED"));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : AUDIO_103_SetAndEnquireAudioLang()
*
*  Description     : Testcase to set the audio preference langages by passing all
*                    valid params.
*
*                   [Steps]:
*                    1) Set audio languages to all preferences using
*                       APISetAudioPreferenceLanguage
*                    2) Enquire the audio langs to the all prefernces by passing
*                       all valid params
*
*                   [PASS Criteria] : get_lang & desc_lang should
*                    match for all preferences
*
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_103_SetAndEnquireAudioLang()
{
    STATUS    status     = NOT_OK;
    STATUS    ret_status = NOT_OK;
    LANG_PREF lang_pref;
    ISO639    get_lang;
    ISO639    desc_lang;
    AUDIO_COMPONENT_TYPE desc_type;

    /* Local func to get the audio languages found in the current service */
    status = Test_AUDIO_GetAudioLangs(&desc_lang, &desc_type);
    if(OK == status)
    {
        for(lang_pref = PREF1_LANG; lang_pref < DEFAULT_LANG; lang_pref++)
        {
            /* API to set the languages according to their preference */
            status = APISetAudioPreferenceLanguage(lang_pref, &desc_lang);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "AUDIO_103_SetAndEnquireAudioLang",
                "!!!!! APISetAudioPreferenceLanguage - FAILED, status=[%d], LANG_PREF=[%d]",
                status, lang_pref));
                ret_status = NOT_OK;
                break;
            }

            /* Enquire the audio language present in the particular preference */
            status = APIEnquireAudioPreferenceLanguage(lang_pref, &get_lang);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "AUDIO_103_SetAndEnquireAudioLang",
                "!!!!! APIEnquireAudioPreferenceLanguage - FAILED, status=[%d], LANG_PREF=[%d]",
                status, lang_pref));
                ret_status = NOT_OK;
                break;
            }
            if((get_lang.lang[0] != desc_lang.lang[0]) ||
               (get_lang.lang[1] != desc_lang.lang[1]) ||
               (get_lang.lang[2] != desc_lang.lang[2]))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "AUDIO_103_SetAndEnquireAudioLang",
                "!!!!!!get_lang & desc_lang comparision FAILED, get_lang=[%c%c%c] LANG_PREF=[%d]",
                get_lang.lang[0], get_lang.lang[1], get_lang.lang[2], lang_pref));
                ret_status = NOT_OK;
                break;
            }
            ret_status = OK;

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_103_SetAndEnquireAudioLang", "---PASSED, LANG_PREF=[%d]",
            lang_pref));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_103_SetAndEnquireAudioLang",
        "!!!!!Test_Audio_GetLanguages - FAILED, status=%d, ret_status=%u",
        status, ret_status));
    }

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : AUDIO_104_SetAndEnquireAudioLangForInvalidParam()
*
*  Description     : Testcase to set & Enquire the audio prefernce langs for
*                    invalid LANG_PREF & NULL language
*
*                 [Steps]:
*                    1)Call Test_Audio_GetLanguages function to get the languages
*                      found in the current service
*                    2)Set the audio language by passing invalid audio preference
*                    3)Set the audio language by passing the NULL language
*                    4)Enquire the current audio languae by passing invalid audio
*                      preference
*                    5)Enquire the current audio lang for NULL o/p parameter
*
*                 [PASS Criteria] : APISetAudioPreferenceLanguage &
*                    APIEnquireAudioPreferenceLanguage should return ERROR for
*                    invalid  param & ILLEGAL_PARAMETER for NULL param.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_104_SetAndEnquireAudioLangForInvalidParam()
{
    STATUS status     = NOT_OK;
    STATUS ret_status = NOT_OK;
    ISO639 get_lang;
    ISO639 desc_lang;
    AUDIO_COMPONENT_TYPE desc_type;

    do
    {
        /* Local func to get the audio languages found in the current service */
        status = Test_AUDIO_GetAudioLangs(&desc_lang, &desc_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_104_SetAndEnquireAudioLangForInvalidParam",
            "!!!!!Test_Audio_GetLanguages - FAILED, status=%d", status));
            break;
        }

        /* API to set the audio language by passing invalid audio preference */
        status = APISetAudioPreferenceLanguage((LANG_PREF)TEST_AUDIO_INVALID_VALUE,
                                               &desc_lang);
        if(ERROR != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_104_SetAndEnquireAudioLangForInvalidParam",
            "!!!!! APISetAudioPreferenceLanguage - FAILED [invalid LANG_PREF], status=[%d]",
            status));
            break;
        }

        /* set the audio language by passing the NULL language */
        status = APISetAudioPreferenceLanguage(PREF1_LANG, NULL);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_104_SetAndEnquireAudioLangForInvalidParam",
            "!!!!! APISetAudioPreferenceLanguage - FAILED [NULL Lang], status=[%d]",
            status));
            break;
        }

        /* Enquire the current audio languae by passing invalid audio preference */
        status = APIEnquireAudioPreferenceLanguage((LANG_PREF)TEST_AUDIO_INVALID_VALUE,
                                                   &get_lang);
        if(ERROR != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_104_SetAndEnquireAudioLangForInvalidParam",
            "!!!!! APIEnquireAudioPreferenceLanguage - FAILED [invalid LANG_PREF], status=[%d]",
            status));
            break;
        }

        /* Enquire the current audio lang for NULL o/p parameter */
        status = APIEnquireAudioPreferenceLanguage(PREF1_LANG, NULL);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_104_SetAndEnquireAudioLangForInvalidParam",
            "!!!!! APIEnquireAudioPreferenceLanguage - FAILED [NULL lang], status=[%d]",
            status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_104_SetAndEnquireAudioLangForInvalidParam", "--- TESTCASE PASSED"));

    }while(FALSE);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : AUDIO_105_EnquireCurrentAudioType()
*
*  Description     : Testcase to enquire the current audio type by passing all
*                    valid params
*
*                [Steps]:
*                    1)Call Test_Audio_GetLanguages function to get the languages
*                      found in the current service
*                    2)APIGetXConnectionByType to get the x-connection of the
*                      current service
*                    3)APISetCoreConfigParam to set the audio prefernce as
*                      "language over type"
*                    4)Set the AC3 supportive language to the pref-1 using the
*                      API APISetAudioPreferenceLanguage, & Enquire the same using
*                      the API APIEnquireCurrentAudioLanguage.
*                    5)APIEnquireCurrentAudioType to enquire the current audio
*                      type by passing all valid params
*
*                 [PASS Criteria] : The audio_type should match with desc_type
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_105_EnquireCurrentAudioType()
{
    STATUS      status     = NOT_OK;
    STATUS      ret_status = NOT_OK;
    XCONNECTION xconnection;
    LANG_PREF   audio_pref;
    USHORT      audio_type;
    ISO639      get_lang;
    ISO639      desc_lang;
    AUDIO_COMPONENT_TYPE desc_type;

    do
    {
        /* Local func to get the audio languages found in the current service */
        status = Test_AUDIO_GetAudioLangs(&desc_lang, &desc_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_105_EnquireCurrentAudioType",
            "!!!!!Test_Audio_GetLanguages - FAILED, status=%d", status));
            break;
        }

        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_105_EnquireCurrentAudioType",
            "!!!!!APIGetXConnectionByType - FAILED,  status=%d", status));
            break;
        }

        /* API to set the Audio preference as Language Over Type */
        status = APISetCoreConfigParam(SELECT_AUDIO_PREFERENCE,
                                      (void *)AUDIO_LANGUAGE_PREFERRED_OVER_TYPE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_105_EnquireCurrentAudioType",
            "!!!!!APISetCoreConfigParam - FAILED, status=%d", status));
            break;
        }

        /* API to set the lang to preference-1 */
        status = APISetAudioPreferenceLanguage(PREF1_LANG, &desc_lang);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_105_EnquireCurrentAudioType",
            "!!!!!APISetAudioPreferenceLanguage - FAILED, status=%d, set_lang=%c%c%c",
            status, desc_lang.lang[0], desc_lang.lang[1], desc_lang.lang[2]));
            break;
        }

        /* waiting to set the input audio languages */
        OSTimeDly(150);

        /* Enquire the preference-1 lang */
        status = APIEnquireCurrentAudioLanguage(&audio_pref, &get_lang,
                                                xconnection);
        if((OK != status) || (PREF1_LANG != audio_pref) ||
           (get_lang.lang[0] != desc_lang.lang[0])      ||
           (get_lang.lang[1] != desc_lang.lang[1])      ||
           (get_lang.lang[2] != desc_lang.lang[2]))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_105_EnquireCurrentAudioType",
            "!!!!!APIEnquireCurrentAudioLanguage FAILED, status=[%d], lang=%c%c%c",
            status, get_lang.lang[0], get_lang.lang[1], get_lang.lang[2]));
            break;
        }

        /* Enquire the current audio type by passing all valid params */
        status = APIEnquireCurrentAudioType(&audio_type, xconnection);
        if((OK != status) ||
           (desc_type != (AUDIO_COMPONENT_TYPE)audio_type))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_105_EnquireCurrentAudioType",
            "!!!!!APIEnquireCurrentAudioType - FAILED, status=[%d], in_audio_type=[%d], audio_type=[%d]",
            status, desc_type, audio_type));
            ret_status = NOT_OK;
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_105_EnquireCurrentAudioType", "--- TESTCASE PASSED"));

    }while(FALSE);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : AUDIO_106_EnquireCurrentAudioTypeNullParam()
*
*  Description     : Testcase to enquire the current audio type by passing NULL
*                    audio_type parameter
*
*                 [Steps]:
*                    1)Call Test_Audio_GetLanguages function to get the languages
*                      found in the current service
*                    2)APIGetXConnectionByType to get the x-connection of the
*                      current service
*                    3)APISetCoreConfigParam to set the audio prefernce as
*                      "language over type"
*                    4)Set the AC3 supportive language to the pref-1 using the
*                      API APISetAudioPreferenceLanguage, & Enquire the same using
*                      the API APIEnquireCurrentAudioLanguage.
*                    5)APIEnquireCurrentAudioType to enquire the current audio
*                      type by passing NULL param.
*
*                 [PASS Criteria] : APIEnquireCurrentAudioType should return
*                    ILLEGAL_PARAMETER for the NULL param.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_106_EnquireCurrentAudioTypeNullParam()
{
    STATUS      status     = NOT_OK;
    STATUS      ret_status = NOT_OK;
    XCONNECTION xconnection;
    LANG_PREF   audio_pref;
    ISO639      get_lang;
    ISO639      desc_lang;
    AUDIO_COMPONENT_TYPE desc_type;

    do
    {
        /* Local func to get the audio languages found in the current service */
        status = Test_AUDIO_GetAudioLangs(&desc_lang, &desc_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_106_EnquireCurrentAudioTypeNullParam",
            "!!!!!Test_Audio_GetLanguages - FAILED, status=%d", status));
            break;
        }

        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_106_EnquireCurrentAudioTypeNULLParam",
            "!!!!!APIGetXConnectionByType - FAILED,  status=%d", status));
            break;
        }

        /* API to set the Audio preference as Language Over Type */
        status = APISetCoreConfigParam(SELECT_AUDIO_PREFERENCE,
                                      (void *)AUDIO_LANGUAGE_PREFERRED_OVER_TYPE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_106_EnquireCurrentAudioTypeNULLParam",
            "!!!!!APISetCoreConfigParam - FAILED, status=%d", status));
            break;
        }

        /* API to set the lang to preference-1 */
        status = APISetAudioPreferenceLanguage(PREF1_LANG, &desc_lang);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_106_EnquireCurrentAudioTypeNULLParam",
            "!!!!!APISetAudioPreferenceLanguage - FAILED, status=%d", status));
            break;
        }

        /* waiting to set the input audio languages */
        OSTimeDly(150);

        /* Enquire the current audio lang & its pref */
        status = APIEnquireCurrentAudioLanguage(&audio_pref, &get_lang,
                                                xconnection);
        if((OK != status) || (PREF1_LANG != audio_pref) ||
           (get_lang.lang[0] != desc_lang.lang[0])      ||
           (get_lang.lang[1] != desc_lang.lang[1])      ||
           (get_lang.lang[2] != desc_lang.lang[2]))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_106_EnquireCurrentAudioTypeNULLParam",
            "!!!!!APIEnquireCurrentAudioLanguage - FAILED, status=[%d], pref=[%d], lang=%c%c%c",
            status, audio_pref, get_lang.lang[0], get_lang.lang[1], get_lang.lang[2]));
            break;
        }

        /* Enquire the current audio type by passing NULL audio_type param */
        status = APIEnquireCurrentAudioType(NULL, xconnection);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_106_EnquireCurrentAudioTypeNULLParam",
            "!!!!!APIEnquireCurrentAudioType - FAILED, status=[%d]", status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_106_EnquireCurrentAudioTypeNULLParam", "--- TESTCASE PASSED"));

    }while(FALSE);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : AUDIO_107_EnquireCurrentAudioLangNULLParam()
*
*  Description     : Testacse to enquire the current audio language by passing
*                    NULL param
*
*                  [Steps]:
*                    1)Call Test_Audio_GetLanguages function to get the languages
*                      found in the current service
*                    2)APISetCoreConfigParam to set the audio prefernce as
*                      "language over type"
*                    3)APIGetXConnectionByType to get the x-connection of the
*                      current service
*                    4)Set the MPEG&AC3 supportive language to the pref-1 using
*                      API APISetAudioPreferenceLanguage.
*                    5)Enquire the current audio lang by passing NULL parameter
*                      to the API APIEnquireCurrentAudioLanguage.
*
*                 [PASS Criteria] : APIEnquireCurrentAudioLanguage should return
*                     ILLEGAL_PARAMETER for the NULL param.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_107_EnquireCurrentAudioLangNullParam()
{
    STATUS      status     = NOT_OK;
    STATUS      ret_status = NOT_OK;
    XCONNECTION xconnection;
    LANG_PREF   audio_pref;
    ISO639      get_lang;
    ISO639      desc_lang;
    AUDIO_COMPONENT_TYPE desc_type;

    do
    {
        /* Local func to get the audio languages found in the current service */
        status = Test_AUDIO_GetAudioLangs(&desc_lang, &desc_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_107_EnquireCurrentAudioLangNullParam",
            "!!!!!Test_Audio_GetLanguages - FAILED, status=%d", status));
            break;
        }

        /* API to set the Audio preference as Language Over Type */
        status = APISetCoreConfigParam(SELECT_AUDIO_PREFERENCE,
                                      (void *)AUDIO_LANGUAGE_PREFERRED_OVER_TYPE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_107_EnquireCurrentAudioLangNULLParam",
            "!!!!!APISetCoreConfigParam - FAILED, status=%d", status));
            break;
        }

        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_107_EnquireCurrentAudioLangNULLParam",
            "!!!!!APIGetXConnectionByType - FAILED,  status=%d", status));
            break;
        }

        /* Set the pref-1 audio lang */
        status = APISetAudioPreferenceLanguage(PREF1_LANG, &desc_lang);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_107_EnquireCurrentAudioLangNULLParam",
            "!!!!!APISetAudioPreferenceLanguage - FAILED, status=%d", status));
            break;
        }

        /* Enquire the current audio lang by passing NULL preference param */
        status = APIEnquireCurrentAudioLanguage(NULL, &get_lang, xconnection);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_107_EnquireCurrentAudioLangNULLParam",
            "!!!!! APIEnquireCurrentAudioLanguage - FAILED, status=[%d]", status));
            break;
        }

        /* Enquire the current audio lang by passing NULL lang param */
        status = APIEnquireCurrentAudioLanguage(&audio_pref, NULL, xconnection);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_107_EnquireCurrentAudioLangNULLParam",
            "!!!!! APIEnquireCurrentAudioLanguage - FAILED, status=[%d]", status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_107_EnquireCurrentAudioLangNULLParam", "--- TESTCASE PASSED"));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : AUDIO_108_SetAndEnquireDolbyStatus()
*
*  Description     : Testcase to set the DD status by passing valid parameter
*
*                 [Steps]:
*                    1)APISetDolbyDigitalEnableStatus to set the Dolby digital
*                      status
*                    2)APIGetDolbyDigitalEnableStatus to get the DD status
*
*                 [PASS Criteria] - APISetDolbyDigitalEnableStatus should return
*                     OK and Set & Get dd_status should match.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_108_SetAndEnquireDolbyStatus()
{
    STATUS              status      = NOT_OK;
    STATUS              ret_status  = NOT_OK;
    DOLBYDIGITAL_STATUS set_dd_status;
    DOLBYDIGITAL_STATUS get_dd_status;

    for(set_dd_status = DD_PREFERRED; set_dd_status < DD_AND_MPEG; set_dd_status++)
    {
        /* API to set the Dolby digital status */
        status = APISetDolbyDigitalEnableStatus(set_dd_status);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_108_SetAndEnquireDolbyStatus",
            "!!!!! APISetDolbyDigitalEnableStatus - FAILED, status=[%d], set_dd_status=[%d]",
            status, set_dd_status));
            ret_status = NOT_OK;
            break;
        }

        /* API to get the current Dolby status */
        status = APIGetDolbyDigitalEnableStatus(&get_dd_status);
        if((OK != status) || (set_dd_status != get_dd_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_108_SetAndEnquireDolbyStatus",
            "!!!!! APIGetDolbyDigitalEnableStatus - FAILED, status=[%d], set_dd_status=[%d], get_dd_status=[%d]",
            status, set_dd_status, get_dd_status));
            ret_status = NOT_OK;
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_108_SetAndEnquireDolbyStatus",
        "--- TESTCASE PASSED,  set_dd_status=[%d], get_dd_status=[%d]",
        set_dd_status, get_dd_status));
    }

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : AUDIO_109_SetAndEnquireInvalidDolbyStatus()
*
*  Description     : Testacse to set and enquire the DD status by passing invalid
*                    parameters.
*
*                  [Steps]:
*                    1)set the doldy status by passing invalid DD_Status param.
*                    2)Get the Doldy status by passing NULL o/p parameter.
*
*                  [PASS criteria] - APISetDolbyDigitalEnableStatus &
*                    APIGetDolbyDigitalEnableStatus should return ERROR.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_109_SetAndEnquireInvalidDolbyStatus()
{
    STATUS status     = NOT_OK;
    STATUS ret_status = NOT_OK;

    do
    {
        /* Set the invalid Dolby digital status */
        status = APISetDolbyDigitalEnableStatus((DOLBYDIGITAL_STATUS)TEST_AUDIO_INVALID_VALUE);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_109_SetAndEnquireInvalidDolbyStatus",
            "!!!!!APISetDolbyDigitalEnableStatus - FAILED [invalid param], status=[%d]", status));
            break;
        }

        /* Get the dolby status by passing NULL param */
        status = APIGetDolbyDigitalEnableStatus(NULL);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_109_SetAndEnquireInvalidDolbyStatus",
            "!!!!! APIGetDolbyDigitalEnableStatus - FAILED [NULL param], status=[%d]",
            status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_109_SetAndEnquireInvalidDolbyStatus", "--- TESTCASE PASSED"));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : AUDIO_110_EnquireCurrentAudioIndexForInvalidParam()
*
*  Description     : Testcase to enquire current audio index by passing valid param.
*
*                  [Steps]:
*                    1)Call Test_Audio_GetLanguages function to get the languages
*                      found in the current service
*                    2)APISetCoreConfigParam to set the audio prefernce as
*                      "language over type"
*                    3)APIGetXConnectionByType to get the x-connection of the
*                      current service
*                    4)APISetAudioPreferenceLanguage to set the preference-1
*                      & preference-2 languages
*                    5)Get current audio index by passing valid parameter
*
*                  [PASSED criteria] - APIEnquireCurrentAudioIndex should
*                    return ILLEGAL_PARAMETER for NULL param.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_110_EnquireCurrentAudioIndexForInvalidParam()
{
    STATUS       ret_status  = NOT_OK;
    STATUS       status      = NOT_OK;
    XCONNECTION  xconnection = 0;
    USHORT       audio_index = 0;

    do
    {
        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_110_EnquireCurrentAudioIndexForInvalidParam",
            "!!!!!APIGetXConnectionByType - FAILED,  status=%d", status));
            break;
        }

        /* Enquire the current Audio index using NULL param */
        status = APIEnquireCurrentAudioIndex(xconnection, NULL);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_110_EnquireCurrentAudioIndexForInvalidParam",
            "!!!!!APIEnquireCurrentAudioLanguage - FAILED [NULL index], status=[%d]",
            status));
            break;
        }

        /* Enquire the current Audio index for invalid x-connection */
        status = APIEnquireCurrentAudioIndex(TEST_AUDIO_INVALID_VALUE,
                                             &audio_index);
        if(AUDIO_NOT_IN_USE != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_110_EnquireCurrentAudioIndexForInvalidParam",
            "!!!!!APIEnquireCurrentAudioLanguage - FAILED [invalid x-con], status=[%d]",
            status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_110_EnquireCurrentAudioIndexForInvalidParam", "--- TESTCASE PASSED"));

    }while(FALSE);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : AUDIO_111_AudioLangDescForNullParams()
*
*  Description     : Testcase to get lang desc by passing NULL params
*
*                  [Steps]:
*                    1)Get the x-connection and service reference of the
*                      current service
*                    2)APINumAudioLangs  to counts the number of audio langs in
*                      the PMT for a specified service on a given xconnection
*                    3)APIGetAudioLangDescEx to get the lang desc by passing NULL
*                      service_ref, No_of_audio_langs & descriptor.
*
*                  [PASSED criteria] -APIGetAudioLangDescEx shall return
*                    ILLEGAL_PARAMETER for NULL params.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_111_AudioLangDescForNullParams()
{
    STATUS         status         = OK;
    STATUS         ret_status     = NOT_OK;
    XCONNECTION    xconnection;
    SERVICE_REF    service_ref    = {0};
    SERVICE_STATUS service_status = SS_SERVICE_UNAVAILABLE;
    USHORT         language_count = 0;
    AUDIO_DESC_EX  *descriptor    = NULL;

    do
    {
        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_111_AudioLangDescForNullParams",
            "!!!!!APIGetXConnectionByType - FAILED,  status=%d", status));
            break;
        }

        /* API to get the service reference */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                             xconnection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_111_AudioLangDescForNullParams",
            "!!!!! APICurrentServiceStatus - FAILED, status=[%d]", status));
            break;
        }

        /* API to counts the number of audio langs in the PMT for a specified
           service on a given xconnection.*/
        status = APINumAudioLangs(&service_ref, &language_count, xconnection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_111_AudioLangDescForNullParams",
            "!!!!! APINumAudioLangs - FAILED, status=[%d]", status));
            break;
        }

        /* memory allocation to get desc for all langs of the current service */
        descriptor = APIMalloc(sizeof(AUDIO_DESC_EX) * language_count);
        if(NULL == descriptor)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_111_AudioLangDescForNullParams", "!!!!! Memory allocation FAILED"));
            break;
        }

        /* API to get the lang desc for all langs of the current service for NULL
           service reference */
        status = APIGetAudioLangDescEx(xconnection, NULL, TEST_AUDIO_START_INDEX,
                                       &language_count, descriptor);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_111_AudioLangDescForNullParams",
            "!!!!! APIGetAudioLangDescEx - FAILED [service_ref=NULL], status=[%d]",
            status));
            break;
        }

        /* API to get the lang desc for all langs of the current service for NULL
           param */
        status = APIGetAudioLangDescEx(xconnection, &service_ref,
                                      TEST_AUDIO_START_INDEX, NULL, descriptor);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_111_AudioLangDescForNullParams",
            "!!!!! APIGetAudioLangDescEx - FAILED [language_count=NULL], status=[%d]",
            status));
            break;
        }

        /* API to get the lang desc for all langs of the current service for NULL
           descriptor param */
        status = APIGetAudioLangDescEx(xconnection, &service_ref,
                                       TEST_AUDIO_START_INDEX, &language_count,
                                       NULL);
        if(ILLEGAL_PARAMETER != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_111_AudioLangDescForNullParams",
            "!!!!! APIGetAudioLangDescEx - FAILED [descriptor=NULL], status=[%d]",
            status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_111_AudioLangDescForNullParams", "--- TESTCASE PASSED"));

    }while(FALSE);

    if(NULL != descriptor)
    {
        /* API to free the allocated memory */
        APIFree(descriptor);
    }

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : AUDIO_112_AudioLangDescInvalidParams()
*
*  Description     : Testcase to get lang desc by passing invalid params
*
*                 [Steps]:
*                    1)Get the x-connection and service reference of the
*                      current service
*                    2)APINumAudioLangs  to counts the number of audio langs in
*                      the PMT for a specified service on a given xconnection
*                    3)APIGetAudioLangDescEx to get the lang desc by passing
*                      invalid start_index & total_no_audios parameters
*
*                 [PASSED criteria] -APIGetAudioLangDescEx shall return ERROR
*                    & lang_count & invalid_language_count should match
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_112_AudioLangDescForInvalidParams()
{
    STATUS         status         = OK;
    STATUS         ret_status     = NOT_OK;
    XCONNECTION    xconnection;
    SERVICE_REF    service_ref    = {0};
    SERVICE_STATUS service_status = SS_SERVICE_UNAVAILABLE;
    USHORT         language_count = 0;
    AUDIO_DESC_EX  *descriptor    = NULL;
    USHORT         invalid_language_count = 0;

    do
    {
        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_112_AudioLangDescInvalidParams",
            "!!!!!APIGetXConnectionByType - FAILED,  status=%d", status));
            break;
        }

        /* API to get the service reference */
        status = APICurrentServiceStatus(&service_ref, &service_status,
                                             xconnection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_112_AudioLangDescInvalidParams",
            "!!!!! APICurrentServiceStatus - FAILED, status=[%d]", status));
            break;
        }

        /* API to counts the number of audio langs in the PMT for a specified
           service on a given xconnection.*/
        status = APINumAudioLangs(&service_ref, &language_count, xconnection);
        if((OK != status) || (0 == language_count))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_112_AudioLangDescInvalidParams",
            "!!!!! APINumAudioLangs - FAILED, status=[%d]", status));
            break;
        }
        /* increase the language count value */
        invalid_language_count = language_count + language_count;

        /* memory allocation to get desc for all langs of the current service */
        descriptor = APIMalloc(sizeof(AUDIO_DESC_EX) * invalid_language_count);
        if(NULL == descriptor)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_112_AudioLangDescInvalidParams", "!!!!!Memory allocation FAILED"));
            break;
        }

        /* API to get audio lang desc for invalid start index */
        status = APIGetAudioLangDescEx(xconnection, &service_ref,
                                       TEST_AUDIO_INVALID_VALUE,
                                       &language_count, descriptor);
        if(ERROR != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_112_AudioLangDescInvalidParams",
            "!!!!! APIGetAudioLangDescEx - FAILED, status=[%d]", status));
            break;
        }

        /* API to counts the number of audio langs in the PMT for a specified
           service on a given xconnection.*/
        status = APINumAudioLangs(&service_ref, &language_count, xconnection);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_112_AudioLangDescInvalidParams",
            "!!!!! APINumAudioLangs - FAILED, status=[%d], language_count=[%d]",
            status, language_count));
            break;
        }

        /* API to get the audio lang desc for invalid no_of_audios */
        status = APIGetAudioLangDescEx(xconnection, &service_ref, 0,
                                       &invalid_language_count, descriptor);
        if((OK != status) || (invalid_language_count != language_count))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_112_AudioLangDescInvalidParams",
            "!!!!!APIGetAudioLangDescEx - FAILED, status=[%d], invalid_language_count=[%d], lang_count=[%d]",
            status, invalid_language_count, language_count));
            break;
        }

         /* API to get the lang desc for all langs of the current service for invalid
           x-connection */
        status = APIGetAudioLangDescEx(TEST_AUDIO_INVALID_VALUE, &service_ref,
                                       TEST_AUDIO_START_INDEX,
                                       &language_count, descriptor);
        if(ERROR != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_111_AudioLangDescNullParams",
            "!!!!! APIGetAudioLangDescEx - FAILED [invalid x-con], status=[%d]",
            status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_112_AudioLangDescInvalidParams", "--- TESTCASE PASSED"));

    }while(FALSE);

    if(NULL != descriptor)
    {
        /* API to free the allocated memory */
        APIFree(descriptor);
    }

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : AUDIO_113_OverrideLangForInvalidParams()
*
*  Description     : Testcase to override the language for invalid & NULL params
*
*                 [Steps]:
*                    1)Call Test_Audio_GetLanguages function to get the languages
*                      found in the current service
*                    2)APISetCoreConfigParam to set the audio prefernce as
*                      "language over type"
*                    3)APIGetXConnectionByType to get the x-connection of the
*                      current service
*                    4)APISetAudioPreferenceLanguage to set the preference-1 lang
*                      & enquire the language by APIEnquireCurrentAudioLanguage
*                    5)Override the MPEG language for invalid selection type,
*                      invalid audio component type, NULL language param & NULL
*                      NULL overide info.
*
*                 [PASS Criteria] : APISelectOverrideLanguage shouldn't return
*                    OK for invalid & NULL params
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS AUDIO_113_OverrideLangForInvalidParams()
{
    STATUS       status        = NOT_OK;
    STATUS       ret_status    = NOT_OK;
    XCONNECTION  xconnection;
    ISO639       get_lang;
    LANG_PREF    audio_pref;
    COMPONENT_OVERRIDE_SELECTION_INFO override_info;
    ISO639      desc_lang;
    AUDIO_COMPONENT_TYPE desc_type;

    do
    {
        /* Local func to get the audio languages found in the current service */
        status = Test_AUDIO_GetAudioLangs(&desc_lang, &desc_type);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_113_OverrideLangForInvalidParams",
            "!!!!!Test_Audio_GetLanguages - FAILED, status=%d", status));
            break;
        }

        /* API to set the Audio preference as Language Over Type */
        status = APISetCoreConfigParam(SELECT_AUDIO_PREFERENCE,
                                      (void *)AUDIO_LANGUAGE_PREFERRED_OVER_TYPE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_113_OverrideLangForInvalidParams",
            "!!!!!APISetCoreConfigParam - FAILED, status=%d", status));
            break;
        }

        /* API to get the x-connection of the current service */
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_113_OverrideLangForInvalidParams",
            "!!!!!APIGetXConnectionByType - FAILED,  status=%d", status));
            break;
        }

        /* API to set the preference-1 language */
        status = APISetAudioPreferenceLanguage(PREF1_LANG, &desc_lang);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_113_OverrideLangForInvalidParams",
            "!!!!!APISetAudioPreferenceLanguage - FAILED, status=%d", status));
            break;
        }

        /* Enquire the preferece-1 language */
        status = APIEnquireCurrentAudioLanguage(&audio_pref, &get_lang,
                                                xconnection);
        if((OK != status) || (PREF1_LANG != audio_pref) ||
           (get_lang.lang[0] != desc_lang.lang[0])      ||
           (get_lang.lang[1] != desc_lang.lang[1])      ||
           (get_lang.lang[2] != desc_lang.lang[2]))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_113_OverrideLangForInvalidParams",
            "!!!!! APIEnquireCurrentAudioLanguage - FAILED [Before Override], status=[%d], pref=[%d]",
            status, audio_pref));
            break;
        }

        override_info.comp_type              = CT_AUDIO;
        override_info.comp_override_sel_type = (COMPONENT_OVERRIDE_SELECTION_TYPE)TEST_AUDIO_INVALID_VALUE;
        override_info.value.audio_comp_type  = MPEG_TWO_AUDIO;

        /* Try to override the lang for invalid selection type */
        status = APISelectOverrideLanguage(&desc_lang, &override_info);
        if(ERROR != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_113_OverrideLangForInvalidParams",
            "!!!!! APISelectOverrideLanguage  - FAILED [Invalid selection type], status=[%d]",
            status));
            break;
        }

        override_info.comp_type              = CT_AUDIO;
        override_info.comp_override_sel_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
        override_info.value.audio_comp_type  = (AUDIO_COMPONENT_TYPE)TEST_AUDIO_INVALID_VALUE;

        /* Try to override the MPEG lang for invalid component type */
        status = APISelectOverrideLanguage(&desc_lang, &override_info);
        if(ERROR != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_113_OverrideLangForInvalidParams",
            "!!!!! APISelectOverrideLanguage - FAILED, [Invalid audio_type], status=[%d]",
            status));
            break;
        }

        override_info.comp_type              = CT_AUDIO;
        override_info.comp_override_sel_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
        override_info.value.audio_comp_type  = MPEG_TWO_AUDIO;

        /* Try to override the NULL language */
        status = APISelectOverrideLanguage(NULL, &override_info);
        if(NOT_OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_113_OverrideLangForInvalidParams",
            "!!!!! APISelectOverrideLanguage - FAILED [Lang=NULL], status=[%d]", status));
            break;
        }

        /* Try to override the MPEG lang with NULL overide info */
        status = APISelectOverrideLanguage(&desc_lang, NULL);
        if(ERROR != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "AUDIO_113_OverrideLangForInvalidParams",
            "!!!!! APISelectOverrideLanguage - FAILED [info=NULL],  status=[%d]",
            status));
            break;
        }

        ret_status = OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "AUDIO_113_OverrideLangForInvalidParams", "--- TESTCASE PASSED"));

    }while(FALSE);

    return(ret_status);
}

static STATUS DROIDCONFIG_OpenDroidCfgFile(void)
{
    char entry_value[256];
    uint32_t value_len;
    int audio_cfg_entry_idx;
	char entry_key[16];
	char *token;
    int field = 0;
	STATUS status = NOT_OK;
    SYSTEM_STATUS ret_sys_status = SYSTEMCONFIG_STATUS_NOT_OK;
	SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
	SYSTEM_STATUS close_status;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DROIDCONFIG_OpenDroidCfgFile", "DROIDCONFIG_OpenDroidCfgFile -- Entry"));

    ret_sys_status = SYSTEMCONFIG_OpenFile(DROID_CFG_FILE_NAME, &cfg_handle);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DROIDCONFIG_OpenDroidCfgFile", "OpenFile returned %d, handle=0x%x", ret_sys_status, cfg_handle));

    if ((ret_sys_status == SYSTEMCONFIG_STATUS_OK) && (cfg_handle != SYSTEMCONFIG_HANDLE_INVALID))
    {
        for (audio_cfg_entry_idx = 0; audio_cfg_entry_idx < TEST_AUDIO_MAX_OVERRIDE_SCENARIO; ++audio_cfg_entry_idx)
        {
            sprintf(entry_key, "AUDIO_ENTRY%d", audio_cfg_entry_idx);
            memset(entry_value, 0, sizeof(entry_value));
            value_len = sizeof(entry_value);

            ret_sys_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                "AUDIO_OVERRIDE_DATA", entry_key, &value_len, entry_value);

            if (ret_sys_status == SYSTEMCONFIG_STATUS_OK && entry_value[0] != '\0')
            {
                field = 0;
				token = strtok(entry_value, ",");
                while (token != NULL && field < TEST_AUDIO_OVERRIDE_FIELD_COUNT)
                {
                    switch (field)
                    {
                        case 0: g_test_audio_override_data[audio_cfg_entry_idx].in_dd_status = atoi(token); break;
                        case 1: strncpy((char *)g_test_audio_override_data[audio_cfg_entry_idx].in_audio_lang_pref1.lang, token, 3); break;
                        case 2: g_test_audio_override_data[audio_cfg_entry_idx].in_override_selection_type = atoi(token); break;
                        case 3: g_test_audio_override_data[audio_cfg_entry_idx].in_audio_type = atoi(token); break;
                        case 4: g_test_audio_override_data[audio_cfg_entry_idx].in_audio_index = atoi(token); break;
                        case 5: strncpy((char *)g_test_audio_override_data[audio_cfg_entry_idx].in_override_lang.lang, token, 3); break;
                        case 6: g_test_audio_override_data[audio_cfg_entry_idx].status = atoi(token); break;
                        case 7: strncpy((char *)g_test_audio_override_data[audio_cfg_entry_idx].out_audio_lang.lang, token, 3); break;
                        case 8: g_test_audio_override_data[audio_cfg_entry_idx].out_audio_pref = atoi(token); break;
                        case 9: g_test_audio_override_data[audio_cfg_entry_idx].out_audio_type = atoi(token); break;
                        case 10: g_test_audio_override_data[audio_cfg_entry_idx].out_audio_index = atoi(token); break;
                    }
                    token = strtok(NULL, ",");
                    field++;
                }

                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DROIDCONFIG_OpenDroidCfgFile", "ERROR: Could not open droid.cfg file at path: %s",                  DROID_CFG_FILE_NAME));
                status = NOT_OK;
				break;
            }
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DROIDCONFIG_OpenDroidCfgFile", "DROIDCONFIG_OpenDroidCfgFile, status:[%d]", status));

    if ((cfg_handle != SYSTEMCONFIG_HANDLE_INVALID) && (cfg_handle != NULL))
    {
        close_status = SYSTEMCONFIG_CloseFile(cfg_handle);
        if (close_status == SYSTEMCONFIG_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DROIDCONFIG_OpenDroidCfgFile", 
                              "DROIDCONFIG_OpenDroidCfgFile: Successfully closed droid.cfg file, handle=0x%x", cfg_handle));
            cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DROIDCONFIG_OpenDroidCfgFile",
                              "DROIDCONFIG_OpenDroidCfgFile: Failed to close droid.cfg file, handle=0x%x, close_status=%d", cfg_handle, close_status));
        }
    }

    return status;
}