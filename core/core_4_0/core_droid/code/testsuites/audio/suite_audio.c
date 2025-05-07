/****************************Copyright (c) 2010  : NDS*************************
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
*******************************************************************************
*
*  Project Name        : Core-DROID
*  Task/Module Name    : Audio testcases
*  File Name           : suite_audio.c
*  Author              : Manjunath B
*  Originated          : 01/06/2011
*
*  Description         : Gets the test case id and calls the corresponding
*                        testcase.
*
******************************************************************************/

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"

/* Intramodule includes */
#include "audio_testcase.h"
#include "testsuite.h"


/* MACRO DECLARATIONS */

/* Test case ID for AUDIO Test cases. Test case ID starts from 21001 */
#define AUDIO_TESTCASE_001   (AUDIO_TESTCASE_ID_BASE + 1)  /* Testcase-ID 21001 */
#define AUDIO_TESTCASE_002   (AUDIO_TESTCASE_ID_BASE + 2)  /* Testcase-ID 21002 */
#define AUDIO_TESTCASE_003   (AUDIO_TESTCASE_ID_BASE + 3)  /* Testcase-ID 21003 */
#define AUDIO_TESTCASE_004   (AUDIO_TESTCASE_ID_BASE + 4)  /* Testcase-ID 21004 */
#define AUDIO_TESTCASE_005   (AUDIO_TESTCASE_ID_BASE + 5)  /* Testcase-ID 21005 */
#define AUDIO_TESTCASE_006   (AUDIO_TESTCASE_ID_BASE + 6)  /* Testcase-ID 21006 */
#define AUDIO_TESTCASE_007   (AUDIO_TESTCASE_ID_BASE + 7)  /* Testcase-ID 21007 */
#define AUDIO_TESTCASE_008   (AUDIO_TESTCASE_ID_BASE + 8)  /* Testcase-ID 21008 */
#define AUDIO_TESTCASE_009   (AUDIO_TESTCASE_ID_BASE + 9)  /* Testcase-ID 21009 */
#define AUDIO_TESTCASE_010   (AUDIO_TESTCASE_ID_BASE + 10) /* Testcase-ID 21010 */
#define AUDIO_TESTCASE_011   (AUDIO_TESTCASE_ID_BASE + 11) /* Testcase-ID 21011 */
#define AUDIO_TESTCASE_012   (AUDIO_TESTCASE_ID_BASE + 12) /* Testcase-ID 21012 */
#define AUDIO_TESTCASE_013   (AUDIO_TESTCASE_ID_BASE + 13) /* Testcase-ID 21013 */
#define AUDIO_TESTCASE_014   (AUDIO_TESTCASE_ID_BASE + 14) /* Testcase-ID 21014 */
#define AUDIO_TESTCASE_015   (AUDIO_TESTCASE_ID_BASE + 15) /* Testcase-ID 21015 */
#define AUDIO_TESTCASE_016   (AUDIO_TESTCASE_ID_BASE + 16) /* Testcase-ID 21016 */
#define AUDIO_TESTCASE_017   (AUDIO_TESTCASE_ID_BASE + 17) /* Testcase-ID 21017 */
#define AUDIO_TESTCASE_018   (AUDIO_TESTCASE_ID_BASE + 18) /* Testcase-ID 21018 */
#define AUDIO_TESTCASE_019   (AUDIO_TESTCASE_ID_BASE + 19) /* Testcase-ID 21019 */
#define AUDIO_TESTCASE_020   (AUDIO_TESTCASE_ID_BASE + 20) /* Testcase-ID 21020 */
#define AUDIO_TESTCASE_021   (AUDIO_TESTCASE_ID_BASE + 21) /* Testcase-ID 21021 */
#define AUDIO_TESTCASE_022   (AUDIO_TESTCASE_ID_BASE + 22) /* Testcase-ID 21022 */
#define AUDIO_TESTCASE_023   (AUDIO_TESTCASE_ID_BASE + 23) /* Testcase-ID 21023 */
#define AUDIO_TESTCASE_024   (AUDIO_TESTCASE_ID_BASE + 24) /* Testcase-ID 21024 */
#define AUDIO_TESTCASE_025   (AUDIO_TESTCASE_ID_BASE + 25) /* Testcase-ID 21025 */
#define AUDIO_TESTCASE_026   (AUDIO_TESTCASE_ID_BASE + 26) /* Testcase-ID 21026 */
#define AUDIO_TESTCASE_027   (AUDIO_TESTCASE_ID_BASE + 27) /* Testcase-ID 21027 */
#define AUDIO_TESTCASE_028   (AUDIO_TESTCASE_ID_BASE + 28) /* Testcase-ID 21028 */
#define AUDIO_TESTCASE_029   (AUDIO_TESTCASE_ID_BASE + 29) /* Testcase-ID 21029 */
#define AUDIO_TESTCASE_030   (AUDIO_TESTCASE_ID_BASE + 30) /* Testcase-ID 21030 */
#define AUDIO_TESTCASE_031   (AUDIO_TESTCASE_ID_BASE + 31) /* Testcase-ID 21031 */
#define AUDIO_TESTCASE_032   (AUDIO_TESTCASE_ID_BASE + 32) /* Testcase-ID 21032 */
#define AUDIO_TESTCASE_033   (AUDIO_TESTCASE_ID_BASE + 33) /* Testcase-ID 21033 */
#define AUDIO_TESTCASE_034   (AUDIO_TESTCASE_ID_BASE + 34) /* Testcase-ID 21034 */
#define AUDIO_TESTCASE_035   (AUDIO_TESTCASE_ID_BASE + 35) /* Testcase-ID 21035 */
#define AUDIO_TESTCASE_036   (AUDIO_TESTCASE_ID_BASE + 36) /* Testcase-ID 21036 */
#define AUDIO_TESTCASE_037   (AUDIO_TESTCASE_ID_BASE + 37) /* Testcase-ID 21037 */
#define AUDIO_TESTCASE_038   (AUDIO_TESTCASE_ID_BASE + 38) /* Testcase-ID 21038 */
#define AUDIO_TESTCASE_039   (AUDIO_TESTCASE_ID_BASE + 39) /* Testcase-ID 21039 */
#define AUDIO_TESTCASE_040   (AUDIO_TESTCASE_ID_BASE + 40) /* Testcase-ID 21040 */
#define AUDIO_TESTCASE_041   (AUDIO_TESTCASE_ID_BASE + 41) /* Testcase-ID 21041 */
#define AUDIO_TESTCASE_042   (AUDIO_TESTCASE_ID_BASE + 42) /* Testcase-ID 21042 */
#define AUDIO_TESTCASE_043   (AUDIO_TESTCASE_ID_BASE + 43) /* Testcase-ID 21043 */
#define AUDIO_TESTCASE_044   (AUDIO_TESTCASE_ID_BASE + 44) /* Testcase-ID 21044 */
#define AUDIO_TESTCASE_045   (AUDIO_TESTCASE_ID_BASE + 45) /* Testcase-ID 21045 */
#define AUDIO_TESTCASE_046   (AUDIO_TESTCASE_ID_BASE + 46) /* Testcase-ID 21046 */
#define AUDIO_TESTCASE_047   (AUDIO_TESTCASE_ID_BASE + 47) /* Testcase-ID 21047 */
#define AUDIO_TESTCASE_048   (AUDIO_TESTCASE_ID_BASE + 48) /* Testcase-ID 21048 */
#define AUDIO_TESTCASE_049   (AUDIO_TESTCASE_ID_BASE + 49) /* Testcase-ID 21049 */
#define AUDIO_TESTCASE_050   (AUDIO_TESTCASE_ID_BASE + 50) /* Testcase-ID 21050 */
#define AUDIO_TESTCASE_051   (AUDIO_TESTCASE_ID_BASE + 51) /* Testcase-ID 21051 */
#define AUDIO_TESTCASE_052   (AUDIO_TESTCASE_ID_BASE + 52) /* Testcase-ID 21052 */
#define AUDIO_TESTCASE_053   (AUDIO_TESTCASE_ID_BASE + 53) /* Testcase-ID 21053 */
#define AUDIO_TESTCASE_054   (AUDIO_TESTCASE_ID_BASE + 54) /* Testcase-ID 21054 */
#define AUDIO_TESTCASE_055   (AUDIO_TESTCASE_ID_BASE + 55) /* Testcase-ID 21055 */
#define AUDIO_TESTCASE_056   (AUDIO_TESTCASE_ID_BASE + 56) /* Testcase-ID 21056 */
#define AUDIO_TESTCASE_057   (AUDIO_TESTCASE_ID_BASE + 57) /* Testcase-ID 21057 */
#define AUDIO_TESTCASE_058   (AUDIO_TESTCASE_ID_BASE + 58) /* Testcase-ID 21058 */
#define AUDIO_TESTCASE_059   (AUDIO_TESTCASE_ID_BASE + 59) /* Testcase-ID 21059 */
#define AUDIO_TESTCASE_060   (AUDIO_TESTCASE_ID_BASE + 60) /* Testcase-ID 21060 */
#define AUDIO_TESTCASE_061   (AUDIO_TESTCASE_ID_BASE + 61) /* Testcase-ID 21061 */
#define AUDIO_TESTCASE_062   (AUDIO_TESTCASE_ID_BASE + 62) /* Testcase-ID 21062 */
#define AUDIO_TESTCASE_063   (AUDIO_TESTCASE_ID_BASE + 63) /* Testcase-ID 21063 */
#define AUDIO_TESTCASE_064   (AUDIO_TESTCASE_ID_BASE + 64) /* Testcase-ID 21064 */
#define AUDIO_TESTCASE_065   (AUDIO_TESTCASE_ID_BASE + 65) /* Testcase-ID 21065 */
#define AUDIO_TESTCASE_066   (AUDIO_TESTCASE_ID_BASE + 66) /* Testcase-ID 21066 */
#define AUDIO_TESTCASE_067   (AUDIO_TESTCASE_ID_BASE + 67) /* Testcase-ID 21067 */
#define AUDIO_TESTCASE_068   (AUDIO_TESTCASE_ID_BASE + 68) /* Testcase-ID 21068 */
#define AUDIO_TESTCASE_069   (AUDIO_TESTCASE_ID_BASE + 69) /* Testcase-ID 21069 */
#define AUDIO_TESTCASE_070   (AUDIO_TESTCASE_ID_BASE + 70) /* Testcase-ID 21070 */
#define AUDIO_TESTCASE_071   (AUDIO_TESTCASE_ID_BASE + 71) /* Testcase-ID 21071 */
#define AUDIO_TESTCASE_072   (AUDIO_TESTCASE_ID_BASE + 72) /* Testcase-ID 21072 */
#define AUDIO_TESTCASE_073   (AUDIO_TESTCASE_ID_BASE + 73) /* Testcase-ID 21073 */
#define AUDIO_TESTCASE_074   (AUDIO_TESTCASE_ID_BASE + 74) /* Testcase-ID 21074 */
#define AUDIO_TESTCASE_075   (AUDIO_TESTCASE_ID_BASE + 75) /* Testcase-ID 21075 */
#define AUDIO_TESTCASE_076   (AUDIO_TESTCASE_ID_BASE + 76) /* Testcase-ID 21076 */
/* AUDIO_TESTCASE_077 - AUDIO_TESTCASE_100 is to add the different matrices for FUTURE USE */

#define AUDIO_TESTCASE_101   (AUDIO_TESTCASE_ID_BASE + 101) /* Testcase-ID 21101 */
#define AUDIO_TESTCASE_102   (AUDIO_TESTCASE_ID_BASE + 102) /* Testcase-ID 21102 */
#define AUDIO_TESTCASE_103   (AUDIO_TESTCASE_ID_BASE + 103) /* Testcase-ID 21103 */
#define AUDIO_TESTCASE_104   (AUDIO_TESTCASE_ID_BASE + 104) /* Testcase-ID 21104 */
#define AUDIO_TESTCASE_105   (AUDIO_TESTCASE_ID_BASE + 105) /* Testcase-ID 21105 */
#define AUDIO_TESTCASE_106   (AUDIO_TESTCASE_ID_BASE + 106) /* Testcase-ID 21106 */
#define AUDIO_TESTCASE_107   (AUDIO_TESTCASE_ID_BASE + 107) /* Testcase-ID 21107 */
#define AUDIO_TESTCASE_108   (AUDIO_TESTCASE_ID_BASE + 108) /* Testcase-ID 21108 */
#define AUDIO_TESTCASE_109   (AUDIO_TESTCASE_ID_BASE + 109) /* Testcase-ID 21109 */
#define AUDIO_TESTCASE_110   (AUDIO_TESTCASE_ID_BASE + 110) /* Testcase-ID 21110 */
#define AUDIO_TESTCASE_111   (AUDIO_TESTCASE_ID_BASE + 111) /* Testcase-ID 21111 */
#define AUDIO_TESTCASE_112   (AUDIO_TESTCASE_ID_BASE + 112) /* Testcase-ID 21112 */
#define AUDIO_TESTCASE_113   (AUDIO_TESTCASE_ID_BASE + 113) /* Testcase-ID 21113 */
/* AUDIO_TESTCASE_114 - AUDIO_TESTCASE_150 is to add API level testcases to
   AUDIO trick mode API's for FUTURE USE */

#define AUDIO_TESTCASE_151   (AUDIO_TESTCASE_ID_BASE + 151) /* Testcase-ID 21151 */
#define AUDIO_TESTCASE_152   (AUDIO_TESTCASE_ID_BASE + 152) /* Testcase-ID 21152 */
#define AUDIO_TESTCASE_153   (AUDIO_TESTCASE_ID_BASE + 153) /* Testcase-ID 21153 */
#define AUDIO_TESTCASE_154   (AUDIO_TESTCASE_ID_BASE + 154) /* Testcase-ID 21154 */
#define AUDIO_TESTCASE_155   (AUDIO_TESTCASE_ID_BASE + 155) /* Testcase-ID 21155 */
#define AUDIO_TESTCASE_156   (AUDIO_TESTCASE_ID_BASE + 156) /* Testcase-ID 21156 */
#define AUDIO_TESTCASE_157   (AUDIO_TESTCASE_ID_BASE + 157) /* Testcase-ID 21157 */
#define AUDIO_TESTCASE_158   (AUDIO_TESTCASE_ID_BASE + 158) /* Testcase-ID 21158 */
#define AUDIO_TESTCASE_159   (AUDIO_TESTCASE_ID_BASE + 159) /* Testcase-ID 21159 */
#define AUDIO_TESTCASE_160   (AUDIO_TESTCASE_ID_BASE + 160) /* Testcase-ID 21160 */
#define AUDIO_TESTCASE_161   (AUDIO_TESTCASE_ID_BASE + 161) /* Testcase-ID 21161 */
#define AUDIO_TESTCASE_162   (AUDIO_TESTCASE_ID_BASE + 162) /* Testcase-ID 21162 */
#define AUDIO_TESTCASE_163   (AUDIO_TESTCASE_ID_BASE + 163) /* Testcase-ID 21163 */
#define AUDIO_TESTCASE_164   (AUDIO_TESTCASE_ID_BASE + 164) /* Testcase-ID 21164 */
#define AUDIO_TESTCASE_165   (AUDIO_TESTCASE_ID_BASE + 165) /* Testcase-ID 21165 */
#define AUDIO_TESTCASE_166   (AUDIO_TESTCASE_ID_BASE + 166) /* Testcase-ID 21166 */
#define AUDIO_TESTCASE_167   (AUDIO_TESTCASE_ID_BASE + 167) /* Testcase-ID 21167 */
#define AUDIO_TESTCASE_168   (AUDIO_TESTCASE_ID_BASE + 168) /* Testcase-ID 21168 */
#define AUDIO_TESTCASE_169   (AUDIO_TESTCASE_ID_BASE + 169) /* Testcase-ID 21169 */
#define AUDIO_TESTCASE_170   (AUDIO_TESTCASE_ID_BASE + 170) /* Testcase-ID 21170 */
#define AUDIO_TESTCASE_171   (AUDIO_TESTCASE_ID_BASE + 171) /* Testcase-ID 21171 */
#define AUDIO_TESTCASE_172   (AUDIO_TESTCASE_ID_BASE + 172) /* Testcase-ID 21172 */
#define AUDIO_TESTCASE_173   (AUDIO_TESTCASE_ID_BASE + 173) /* Testcase-ID 21173 */
#define AUDIO_TESTCASE_174   (AUDIO_TESTCASE_ID_BASE + 174) /* Testcase-ID 21174 */
#define AUDIO_TESTCASE_175   (AUDIO_TESTCASE_ID_BASE + 175) /* Testcase-ID 21175 */
#define AUDIO_TESTCASE_176   (AUDIO_TESTCASE_ID_BASE + 176) /* Testcase-ID 21176 */
#define AUDIO_TESTCASE_177   (AUDIO_TESTCASE_ID_BASE + 177) /* Testcase-ID 21177 */
#define AUDIO_TESTCASE_178   (AUDIO_TESTCASE_ID_BASE + 178) /* Testcase-ID 21178 */



/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
/* none */


/* STATIC FUNCTION DECLERATIONS */
/*  none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/* none */

/*******************************************************************************
*
*  Function Name   : TestSuite_Audio()
*
*  Description     : This function gets the testcase id and calls the
*                    corresponding testcase
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TestSuite_Audio(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT index  = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "TestSuite_Audio", "--------------------ENTRY--------------------, testcase_id=[%d]",
    testcase_id));

    switch(testcase_id)
    {
        /***********************************************************************
        *                AUDIO input matrix related testcases
        ***********************************************************************/
        case AUDIO_TESTCASE_001:
        case AUDIO_TESTCASE_002:
        case AUDIO_TESTCASE_003:
        case AUDIO_TESTCASE_004:
        case AUDIO_TESTCASE_005:
        case AUDIO_TESTCASE_006:
        case AUDIO_TESTCASE_007:
        case AUDIO_TESTCASE_008:
        case AUDIO_TESTCASE_009:
        case AUDIO_TESTCASE_010:
        case AUDIO_TESTCASE_011:
        case AUDIO_TESTCASE_012:
        case AUDIO_TESTCASE_013:
        case AUDIO_TESTCASE_014:
        case AUDIO_TESTCASE_015:
        case AUDIO_TESTCASE_016:
        case AUDIO_TESTCASE_017:
        case AUDIO_TESTCASE_018:
        case AUDIO_TESTCASE_019:
        case AUDIO_TESTCASE_020:
        case AUDIO_TESTCASE_021:
        case AUDIO_TESTCASE_022:
        case AUDIO_TESTCASE_023:
        case AUDIO_TESTCASE_024:
        case AUDIO_TESTCASE_025:
        case AUDIO_TESTCASE_026:
        case AUDIO_TESTCASE_027:
        case AUDIO_TESTCASE_028:
        case AUDIO_TESTCASE_029:
        case AUDIO_TESTCASE_030:
        case AUDIO_TESTCASE_031:
        case AUDIO_TESTCASE_032:
        case AUDIO_TESTCASE_033:
        case AUDIO_TESTCASE_034:
        case AUDIO_TESTCASE_035:
        case AUDIO_TESTCASE_036:
        case AUDIO_TESTCASE_037:
        case AUDIO_TESTCASE_038:
        case AUDIO_TESTCASE_039:
        case AUDIO_TESTCASE_040:
        case AUDIO_TESTCASE_041:
        case AUDIO_TESTCASE_042:
        case AUDIO_TESTCASE_043:
        case AUDIO_TESTCASE_044:
        case AUDIO_TESTCASE_045:
        case AUDIO_TESTCASE_046:
        case AUDIO_TESTCASE_047:
        case AUDIO_TESTCASE_048:
        case AUDIO_TESTCASE_049:
        case AUDIO_TESTCASE_050:
        case AUDIO_TESTCASE_051:
        case AUDIO_TESTCASE_052:
        case AUDIO_TESTCASE_053:
        case AUDIO_TESTCASE_054:
        case AUDIO_TESTCASE_055:
        case AUDIO_TESTCASE_056:
        case AUDIO_TESTCASE_057:
        case AUDIO_TESTCASE_058:
        case AUDIO_TESTCASE_059:
        case AUDIO_TESTCASE_060:
        case AUDIO_TESTCASE_061:
        case AUDIO_TESTCASE_062:
        case AUDIO_TESTCASE_063:
        case AUDIO_TESTCASE_064:
        case AUDIO_TESTCASE_065:
        case AUDIO_TESTCASE_066:
        case AUDIO_TESTCASE_067:
        case AUDIO_TESTCASE_068:
        case AUDIO_TESTCASE_069:
        case AUDIO_TESTCASE_070:
        case AUDIO_TESTCASE_071:
        case AUDIO_TESTCASE_072:
        case AUDIO_TESTCASE_073:
        case AUDIO_TESTCASE_074:
        case AUDIO_TESTCASE_075:
        case AUDIO_TESTCASE_076:
        {
            /* To get the array index values from the passed testcase id */
            index = (testcase_id % AUDIO_TESTCASE_001);

            /* Common function for the various audio i/p matrices */
            status = Test_AUDIO_SanityScenarios(index);
        }
        break;


        /***********************************************************************
        *                API level testcases
        ***********************************************************************/
        case AUDIO_TESTCASE_101:
        {
            /* Test to get the number of audio langs present in the current
            service */
            status = AUDIO_101_GetNumOfAudioLangs();
        }
        break;

        case AUDIO_TESTCASE_102:
        {
            /* Testcase to test the number of audio langs present in the service
            by passing NULL param */
            status = AUDIO_102_GetNumOfAudioLangsForNullParam();
        }
        break;

        case AUDIO_TESTCASE_103:
        {
            /* Testcase to set and enquire the PREF1, PREF2 & PREF3 languages */
            status = AUDIO_103_SetAndEnquireAudioLang();
        }
        break;

        case AUDIO_TESTCASE_104:
        {
            /* Testcase to set & Enquire the audio prefernce langs for
            invalid params */
            status = AUDIO_104_SetAndEnquireAudioLangForInvalidParam();
        }
        break;

        case AUDIO_TESTCASE_105:
        {
            /* Testcase to enquire the current audio type by passing all
            valid params */
            status = AUDIO_105_EnquireCurrentAudioType();
        }
        break;

        case AUDIO_TESTCASE_106:
        {
            /* Testcase to enquire the current audio type by passing NULL
            parameter*/
            status = AUDIO_106_EnquireCurrentAudioTypeNullParam();
        }
        break;

        case AUDIO_TESTCASE_107:
        {
            /* Testacse to enquire the current audio language by passing
            NULL param */
            status = AUDIO_107_EnquireCurrentAudioLangNullParam();
        }
        break;

        case AUDIO_TESTCASE_108:
        {
            /* Testcase to set the DD status by passing valid parameter */
            status = AUDIO_108_SetAndEnquireDolbyStatus();
        }
        break;

        case AUDIO_TESTCASE_109:
        {
            /* Testacse to set and enquire the DD status by passing invalid
            parameters */
            status = AUDIO_109_SetAndEnquireInvalidDolbyStatus();
        }
        break;

        case AUDIO_TESTCASE_110:
        {
            /* Testcase to enquire current audio index by passing NULL param */
            status = AUDIO_110_EnquireCurrentAudioIndexForInvalidParam();
        }
        break;

        case AUDIO_TESTCASE_111:
        {
            /* Testcase to get lang desc by passing NULL params */
            status = AUDIO_111_AudioLangDescForNullParams();
        }
        break;

        case AUDIO_TESTCASE_112:
        {
            /* Testcase to get lang desc by passing invalid Start index & invalid
            no_of_audios params */
            status = AUDIO_112_AudioLangDescForInvalidParams();
        }
        break;

        case AUDIO_TESTCASE_113:
        {
            /* Testcase to override the language for invalid & NULL params */
            status = AUDIO_113_OverrideLangForInvalidParams();
        }
        break;


        /***********************************************************************
        *                AUDIO override related testcases
        ***********************************************************************/
        case AUDIO_TESTCASE_151:
        case AUDIO_TESTCASE_152:
        case AUDIO_TESTCASE_153:
        case AUDIO_TESTCASE_154:
        case AUDIO_TESTCASE_155:
        case AUDIO_TESTCASE_156:
        case AUDIO_TESTCASE_157:
        case AUDIO_TESTCASE_158:
        case AUDIO_TESTCASE_159:
        case AUDIO_TESTCASE_160:
        case AUDIO_TESTCASE_161:
        case AUDIO_TESTCASE_162:
        case AUDIO_TESTCASE_163:
        case AUDIO_TESTCASE_164:
        case AUDIO_TESTCASE_165:
        case AUDIO_TESTCASE_166:
        case AUDIO_TESTCASE_167:
        case AUDIO_TESTCASE_168:
        case AUDIO_TESTCASE_169:
        case AUDIO_TESTCASE_170:
        case AUDIO_TESTCASE_171:
        case AUDIO_TESTCASE_172:
        case AUDIO_TESTCASE_173:
        case AUDIO_TESTCASE_174:
        case AUDIO_TESTCASE_175:
        case AUDIO_TESTCASE_176:
        case AUDIO_TESTCASE_177:
        case AUDIO_TESTCASE_178:
        {
            /* To get the array index values from the passed testcase id */
            index = (testcase_id % AUDIO_TESTCASE_151);

            /* Common function for all Audio-override related testcases */
            status = Test_AUDIO_OverrideTestcases(index);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "TestSuite_Audio", "!!!!!! INVALID TESTCASE ID, testcase=[%d]",
            testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "TestSuite_Audio", "---------------------EXIT--------------------, status=[%d]",
    status));

    return(status);
}

/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */
