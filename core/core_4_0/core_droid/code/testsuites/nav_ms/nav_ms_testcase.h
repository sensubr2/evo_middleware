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
*  Project Name        : Core-DROID
*  Task/Module Name    : Mediashare Navigator testcases
*  File Name           : nav_ms_testcase.h
*  Author              : Manjunath B
*  Originated          : 27/03/2012
*
*  Description         : function prototype and macros defined
*
**************************************************************************/
#ifndef _NAVMS_TESTCASE_H_
#define _NAVMS_TESTCASE_H_


#if 1 /* CI server */

#define TEST_NAVMS_SRCH_SERVER      "CI_MS_SERVER1"     /* Required Server to search */

/**************** BROWSING HARDCODED VALUES ***************/
#define TEST_NAVMS_CONT_ID          "3"                             /* Any contained obj-id */
#define TEST_NAVMS_AUDIO_ID         "0/1/439/440/453"			    /* Audio item obj-id */
#define TEST_NAVMS_VIDEO_ID         "0/3/539/540/535"  				/* Video item obj-id */
#define TEST_NAVMS_IMAGE_ID         "0/2/499/572/569"              	/* Image item obj-id */
#define TEST_NAVMS_EMPTY_ID         "0/5/7"                         /* Any Empty container obj-id */

/**************** SEARCH HARDCODED VALUES ***************/
#define TEST_NAVMS_SRCH_ITEM        "CI_MS_3_2_1_1_JPEG"            /* Any item(video/Audio/Image) name */
#define TEST_NAVMS_SRCH_CONT_ID     "0/2/499/572"    				/* Item-Container obj-id */

#endif

#if 0 /* For local testing */

#define TEST_NAVMS_SRCH_SERVER      "inltmwteam100"     /* Required Server to search */

/**************** BROWSING HARDCODED VALUES ***************/
#define TEST_NAVMS_CONT_ID          "3"                 /* Any contained obj-id */
#define TEST_NAVMS_AUDIO_ID         "0/1/401/402/422"   /* Audio item obj-id */
#define TEST_NAVMS_VIDEO_ID         "0/3/417/418/487"   /* Video item obj-id */
#define TEST_NAVMS_IMAGE_ID         "0/2/412/413/473"   /* Image item obj-id */
#define TEST_NAVMS_EMPTY_ID         "0/5/7"             /* Any Empty container obj-id */

/**************** SEARCH HARDCODED VALUES ***************/
#define TEST_NAVMS_SRCH_ITEM        "Kalimba"      /* Any item(video/Audio/Image) name */
#define TEST_NAVMS_SRCH_CONT_ID     "0/4/412/413"  /* Item-Container obj-id */

#endif


/******************************************************************************/

/* Testcase-ID range for MS device discovery Testcases from 25101-25200 */
#define NAVMS_TESTCASE_001    (NAVMS_TESTCASE_ID_BASE + 1)    /* Testcase-ID 25101 */
#define NAVMS_TESTCASE_002    (NAVMS_TESTCASE_ID_BASE + 2)    /* Testcase-ID 25102 */
#define NAVMS_TESTCASE_003    (NAVMS_TESTCASE_ID_BASE + 3)    /* Testcase-ID 25103 */
#define NAVMS_TESTCASE_004    (NAVMS_TESTCASE_ID_BASE + 4)    /* Testcase-ID 25104 */
#define NAVMS_TESTCASE_005    (NAVMS_TESTCASE_ID_BASE + 5)    /* Testcase-ID 25105 */
#define NAVMS_TESTCASE_006    (NAVMS_TESTCASE_ID_BASE + 6)    /* Testcase-ID 25106 */
#define NAVMS_TESTCASE_007    (NAVMS_TESTCASE_ID_BASE + 7)    /* Testcase-ID 25107 */
#define NAVMS_TESTCASE_008    (NAVMS_TESTCASE_ID_BASE + 8)    /* Testcase-ID 25108 */
#define NAVMS_TESTCASE_009    (NAVMS_TESTCASE_ID_BASE + 9)    /* Testcase-ID 25109 */
#define NAVMS_TESTCASE_010    (NAVMS_TESTCASE_ID_BASE + 10)   /* Testcase-ID 25110 */
#define NAVMS_TESTCASE_011    (NAVMS_TESTCASE_ID_BASE + 11)   /* Testcase-ID 25111 */
#define NAVMS_TESTCASE_012    (NAVMS_TESTCASE_ID_BASE + 12)   /* Testcase-ID 25112 */
#define NAVMS_TESTCASE_013    (NAVMS_TESTCASE_ID_BASE + 13)   /* Testcase-ID 25113 */
#define NAVMS_TESTCASE_014    (NAVMS_TESTCASE_ID_BASE + 14)   /* Testcase-ID 25114 */
#define NAVMS_TESTCASE_015    (NAVMS_TESTCASE_ID_BASE + 15)   /* Testcase-ID 25115 */
#define NAVMS_TESTCASE_016    (NAVMS_TESTCASE_ID_BASE + 16)   /* Testcase-ID 25116 */
#define NAVMS_TESTCASE_017    (NAVMS_TESTCASE_ID_BASE + 17)   /* Testcase-ID 25117 */
#define NAVMS_TESTCASE_018    (NAVMS_TESTCASE_ID_BASE + 18)   /* Testcase-ID 25118 */
#define NAVMS_TESTCASE_019    (NAVMS_TESTCASE_ID_BASE + 19)   /* Testcase-ID 25119 */
#define NAVMS_TESTCASE_020    (NAVMS_TESTCASE_ID_BASE + 20)   /* Testcase-ID 25120 */
#define NAVMS_TESTCASE_021    (NAVMS_TESTCASE_ID_BASE + 21)   /* Testcase-ID 25121 */
#define NAVMS_TESTCASE_022    (NAVMS_TESTCASE_ID_BASE + 22)   /* Testcase-ID 25122 */
#define NAVMS_TESTCASE_023    (NAVMS_TESTCASE_ID_BASE + 23)   /* Testcase-ID 25123 */
#define NAVMS_TESTCASE_024    (NAVMS_TESTCASE_ID_BASE + 24)   /* Testcase-ID 25124 */
#define NAVMS_TESTCASE_025    (NAVMS_TESTCASE_ID_BASE + 25)   /* Testcase-ID 25125 */
#define NAVMS_TESTCASE_026    (NAVMS_TESTCASE_ID_BASE + 26)   /* Testcase-ID 25126 */
#define NAVMS_TESTCASE_027    (NAVMS_TESTCASE_ID_BASE + 27)   /* Testcase-ID 25127 */
#define NAVMS_TESTCASE_028    (NAVMS_TESTCASE_ID_BASE + 28)   /* Testcase-ID 25128 */
#define NAVMS_TESTCASE_029    (NAVMS_TESTCASE_ID_BASE + 29)   /* Testcase-ID 25129 */
#define NAVMS_TESTCASE_030    (NAVMS_TESTCASE_ID_BASE + 30)   /* Testcase-ID 25130 */
#define NAVMS_TESTCASE_031    (NAVMS_TESTCASE_ID_BASE + 31)   /* Testcase-ID 25131 */
#define NAVMS_TESTCASE_032    (NAVMS_TESTCASE_ID_BASE + 32)   /* Testcase-ID 25132 */
#define NAVMS_TESTCASE_033    (NAVMS_TESTCASE_ID_BASE + 33)   /* Testcase-ID 25133 */
#define NAVMS_TESTCASE_034    (NAVMS_TESTCASE_ID_BASE + 34)   /* Testcase-ID 25134 */
#define NAVMS_TESTCASE_035    (NAVMS_TESTCASE_ID_BASE + 35)   /* Testcase-ID 25135 */
#define NAVMS_TESTCASE_036    (NAVMS_TESTCASE_ID_BASE + 36)   /* Testcase-ID 25136 */
#define NAVMS_TESTCASE_037    (NAVMS_TESTCASE_ID_BASE + 37)   /* Testcase-ID 25137 */
#define NAVMS_TESTCASE_038    (NAVMS_TESTCASE_ID_BASE + 38)   /* Testcase-ID 25138 */
#define NAVMS_TESTCASE_039    (NAVMS_TESTCASE_ID_BASE + 39)   /* Testcase-ID 25139 */
#define NAVMS_TESTCASE_040    (NAVMS_TESTCASE_ID_BASE + 40)   /* Testcase-ID 25140 */
#define NAVMS_TESTCASE_041    (NAVMS_TESTCASE_ID_BASE + 41)   /* Testcase-ID 25141 */
#define NAVMS_TESTCASE_042    (NAVMS_TESTCASE_ID_BASE + 42)   /* Testcase-ID 25142 */
#define NAVMS_TESTCASE_043    (NAVMS_TESTCASE_ID_BASE + 43)   /* Testcase-ID 25143 */
#define NAVMS_TESTCASE_044    (NAVMS_TESTCASE_ID_BASE + 44)   /* Testcase-ID 25144 */
#define NAVMS_TESTCASE_045    (NAVMS_TESTCASE_ID_BASE + 45)   /* Testcase-ID 25145 */
#define NAVMS_TESTCASE_046    (NAVMS_TESTCASE_ID_BASE + 46)   /* Testcase-ID 25146 */
#define NAVMS_TESTCASE_047    (NAVMS_TESTCASE_ID_BASE + 47)   /* Testcase-ID 25147 */
#define NAVMS_TESTCASE_048    (NAVMS_TESTCASE_ID_BASE + 48)   /* Testcase-ID 25148 */
#define NAVMS_TESTCASE_049    (NAVMS_TESTCASE_ID_BASE + 49)   /* Testcase-ID 25149 */
#define NAVMS_TESTCASE_050    (NAVMS_TESTCASE_ID_BASE + 50)   /* Testcase-ID 25150 */
#define NAVMS_TESTCASE_051    (NAVMS_TESTCASE_ID_BASE + 51)   /* Testcase-ID 25151 */
#define NAVMS_TESTCASE_052    (NAVMS_TESTCASE_ID_BASE + 52)   /* Testcase-ID 25152 */
#define NAVMS_TESTCASE_053    (NAVMS_TESTCASE_ID_BASE + 53)   /* Testcase-ID 25153 */
#define NAVMS_TESTCASE_054    (NAVMS_TESTCASE_ID_BASE + 54)   /* Testcase-ID 25154 */
#define NAVMS_TESTCASE_055    (NAVMS_TESTCASE_ID_BASE + 55)   /* Testcase-ID 25155 */
#define NAVMS_TESTCASE_056    (NAVMS_TESTCASE_ID_BASE + 56)   /* Testcase-ID 25156 */
#define NAVMS_TESTCASE_057    (NAVMS_TESTCASE_ID_BASE + 57)   /* Testcase-ID 25157 */
#define NAVMS_TESTCASE_058    (NAVMS_TESTCASE_ID_BASE + 58)   /* Testcase-ID 25158 */
#define NAVMS_TESTCASE_059    (NAVMS_TESTCASE_ID_BASE + 59)   /* Testcase-ID 25159 */
#define NAVMS_TESTCASE_060    (NAVMS_TESTCASE_ID_BASE + 60)   /* Testcase-ID 25160 */
#define NAVMS_TESTCASE_061    (NAVMS_TESTCASE_ID_BASE + 61)   /* Testcase-ID 25161 */
#define NAVMS_TESTCASE_062    (NAVMS_TESTCASE_ID_BASE + 62)   /* Testcase-ID 25162 */
#define NAVMS_TESTCASE_063    (NAVMS_TESTCASE_ID_BASE + 63)   /* Testcase-ID 25163 */
#define NAVMS_TESTCASE_064    (NAVMS_TESTCASE_ID_BASE + 64)   /* Testcase-ID 25164 */
#define NAVMS_TESTCASE_065    (NAVMS_TESTCASE_ID_BASE + 65)   /* Testcase-ID 25165 */
#define NAVMS_TESTCASE_066    (NAVMS_TESTCASE_ID_BASE + 66)   /* Testcase-ID 25166 */
#define NAVMS_TESTCASE_067    (NAVMS_TESTCASE_ID_BASE + 67)   /* Testcase-ID 25167 */
#define NAVMS_TESTCASE_068    (NAVMS_TESTCASE_ID_BASE + 68)   /* Testcase-ID 25168 */
#define NAVMS_TESTCASE_069    (NAVMS_TESTCASE_ID_BASE + 69)   /* Testcase-ID 25169 */
#define NAVMS_TESTCASE_070    (NAVMS_TESTCASE_ID_BASE + 70)   /* Testcase-ID 25170 */
#define NAVMS_TESTCASE_071    (NAVMS_TESTCASE_ID_BASE + 71)   /* Testcase-ID 25171 */
#define NAVMS_TESTCASE_072    (NAVMS_TESTCASE_ID_BASE + 72)   /* Testcase-ID 25172 */
#define NAVMS_TESTCASE_073    (NAVMS_TESTCASE_ID_BASE + 73)   /* Testcase-ID 25173 */
#define NAVMS_TESTCASE_074    (NAVMS_TESTCASE_ID_BASE + 74)   /* Testcase-ID 25174 */
#define NAVMS_TESTCASE_075    (NAVMS_TESTCASE_ID_BASE + 75)   /* Testcase-ID 25175 */
#define NAVMS_TESTCASE_076    (NAVMS_TESTCASE_ID_BASE + 76)   /* Testcase-ID 25176 */
#define NAVMS_TESTCASE_077    (NAVMS_TESTCASE_ID_BASE + 77)   /* Testcase-ID 25177 */
#define NAVMS_TESTCASE_078    (NAVMS_TESTCASE_ID_BASE + 78)   /* Testcase-ID 25178 */
#define NAVMS_TESTCASE_079    (NAVMS_TESTCASE_ID_BASE + 79)   /* Testcase-ID 25179 */
#define NAVMS_TESTCASE_080    (NAVMS_TESTCASE_ID_BASE + 70)   /* Testcase-ID 25180 */
#define NAVMS_TESTCASE_081    (NAVMS_TESTCASE_ID_BASE + 81)   /* Testcase-ID 25181 */
#define NAVMS_TESTCASE_082    (NAVMS_TESTCASE_ID_BASE + 82)   /* Testcase-ID 25182 */
#define NAVMS_TESTCASE_083    (NAVMS_TESTCASE_ID_BASE + 83)   /* Testcase-ID 25183 */
#define NAVMS_TESTCASE_084    (NAVMS_TESTCASE_ID_BASE + 84)   /* Testcase-ID 25184 */
#define NAVMS_TESTCASE_085    (NAVMS_TESTCASE_ID_BASE + 85)   /* Testcase-ID 25185 */
#define NAVMS_TESTCASE_086    (NAVMS_TESTCASE_ID_BASE + 86)   /* Testcase-ID 25186 */
#define NAVMS_TESTCASE_087    (NAVMS_TESTCASE_ID_BASE + 87)   /* Testcase-ID 25187 */
#define NAVMS_TESTCASE_088    (NAVMS_TESTCASE_ID_BASE + 88)   /* Testcase-ID 25188 */
#define NAVMS_TESTCASE_089    (NAVMS_TESTCASE_ID_BASE + 89)   /* Testcase-ID 25189 */
#define NAVMS_TESTCASE_090    (NAVMS_TESTCASE_ID_BASE + 90)   /* Testcase-ID 25190 */
#define NAVMS_TESTCASE_091    (NAVMS_TESTCASE_ID_BASE + 91)   /* Testcase-ID 25191 */
#define NAVMS_TESTCASE_092    (NAVMS_TESTCASE_ID_BASE + 92)   /* Testcase-ID 25192 */
#define NAVMS_TESTCASE_093    (NAVMS_TESTCASE_ID_BASE + 93)   /* Testcase-ID 25193 */
#define NAVMS_TESTCASE_094    (NAVMS_TESTCASE_ID_BASE + 94)   /* Testcase-ID 25194 */
#define NAVMS_TESTCASE_095    (NAVMS_TESTCASE_ID_BASE + 95)   /* Testcase-ID 25195 */
#define NAVMS_TESTCASE_096    (NAVMS_TESTCASE_ID_BASE + 96)   /* Testcase-ID 25196 */
#define NAVMS_TESTCASE_097    (NAVMS_TESTCASE_ID_BASE + 97)   /* Testcase-ID 25197 */
#define NAVMS_TESTCASE_098    (NAVMS_TESTCASE_ID_BASE + 98)   /* Testcase-ID 25198 */
#define NAVMS_TESTCASE_099    (NAVMS_TESTCASE_ID_BASE + 99)   /* Testcase-ID 25199 */
#define NAVMS_TESTCASE_100    (NAVMS_TESTCASE_ID_BASE + 100)  /* Testcase-ID 25200 */

/* Testcase-ID range for MS browsing Testcases from 25201-25300 */
#define NAVMS_TESTCASE_101    (NAVMS_TESTCASE_ID_BASE + 101)  /* Testcase-ID 25201 */
#define NAVMS_TESTCASE_102    (NAVMS_TESTCASE_ID_BASE + 102)  /* Testcase-ID 25202 */
#define NAVMS_TESTCASE_103    (NAVMS_TESTCASE_ID_BASE + 103)  /* Testcase-ID 25203 */
#define NAVMS_TESTCASE_104    (NAVMS_TESTCASE_ID_BASE + 104)  /* Testcase-ID 25204 */
#define NAVMS_TESTCASE_105    (NAVMS_TESTCASE_ID_BASE + 105)  /* Testcase-ID 25205 */
#define NAVMS_TESTCASE_106    (NAVMS_TESTCASE_ID_BASE + 106)  /* Testcase-ID 25206 */
#define NAVMS_TESTCASE_107    (NAVMS_TESTCASE_ID_BASE + 107)  /* Testcase-ID 25207 */
#define NAVMS_TESTCASE_108    (NAVMS_TESTCASE_ID_BASE + 108)  /* Testcase-ID 25208 */
#define NAVMS_TESTCASE_109    (NAVMS_TESTCASE_ID_BASE + 109)  /* Testcase-ID 25209 */
#define NAVMS_TESTCASE_110    (NAVMS_TESTCASE_ID_BASE + 110)  /* Testcase-ID 25210 */
#define NAVMS_TESTCASE_111    (NAVMS_TESTCASE_ID_BASE + 111)  /* Testcase-ID 25211 */
#define NAVMS_TESTCASE_112    (NAVMS_TESTCASE_ID_BASE + 112)  /* Testcase-ID 25212 */
#define NAVMS_TESTCASE_113    (NAVMS_TESTCASE_ID_BASE + 113)  /* Testcase-ID 25213 */
#define NAVMS_TESTCASE_114    (NAVMS_TESTCASE_ID_BASE + 114)  /* Testcase-ID 25214 */
#define NAVMS_TESTCASE_115    (NAVMS_TESTCASE_ID_BASE + 115)  /* Testcase-ID 25215 */
#define NAVMS_TESTCASE_116    (NAVMS_TESTCASE_ID_BASE + 116)  /* Testcase-ID 25216 */
#define NAVMS_TESTCASE_117    (NAVMS_TESTCASE_ID_BASE + 117)  /* Testcase-ID 25217 */
#define NAVMS_TESTCASE_118    (NAVMS_TESTCASE_ID_BASE + 118)  /* Testcase-ID 25218 */
#define NAVMS_TESTCASE_119    (NAVMS_TESTCASE_ID_BASE + 119)  /* Testcase-ID 25219 */
#define NAVMS_TESTCASE_120    (NAVMS_TESTCASE_ID_BASE + 120)  /* Testcase-ID 25220 */
#define NAVMS_TESTCASE_121    (NAVMS_TESTCASE_ID_BASE + 121)  /* Testcase-ID 25221 */
#define NAVMS_TESTCASE_122    (NAVMS_TESTCASE_ID_BASE + 122)  /* Testcase-ID 25222 */
#define NAVMS_TESTCASE_123    (NAVMS_TESTCASE_ID_BASE + 123)  /* Testcase-ID 25223 */
#define NAVMS_TESTCASE_124    (NAVMS_TESTCASE_ID_BASE + 124)  /* Testcase-ID 25224 */
#define NAVMS_TESTCASE_125    (NAVMS_TESTCASE_ID_BASE + 125)  /* Testcase-ID 25225 */
#define NAVMS_TESTCASE_126    (NAVMS_TESTCASE_ID_BASE + 126)  /* Testcase-ID 25226 */
#define NAVMS_TESTCASE_127    (NAVMS_TESTCASE_ID_BASE + 127)  /* Testcase-ID 25227 */
#define NAVMS_TESTCASE_128    (NAVMS_TESTCASE_ID_BASE + 128)  /* Testcase-ID 25228 */
#define NAVMS_TESTCASE_129    (NAVMS_TESTCASE_ID_BASE + 129)  /* Testcase-ID 25229 */
#define NAVMS_TESTCASE_130    (NAVMS_TESTCASE_ID_BASE + 130)  /* Testcase-ID 25230 */
#define NAVMS_TESTCASE_131    (NAVMS_TESTCASE_ID_BASE + 131)  /* Testcase-ID 25231 */
#define NAVMS_TESTCASE_132    (NAVMS_TESTCASE_ID_BASE + 132)  /* Testcase-ID 25232 */
#define NAVMS_TESTCASE_133    (NAVMS_TESTCASE_ID_BASE + 133)  /* Testcase-ID 25233 */
#define NAVMS_TESTCASE_134    (NAVMS_TESTCASE_ID_BASE + 134)  /* Testcase-ID 25234 */
#define NAVMS_TESTCASE_135    (NAVMS_TESTCASE_ID_BASE + 135)  /* Testcase-ID 25235 */
#define NAVMS_TESTCASE_136    (NAVMS_TESTCASE_ID_BASE + 136)  /* Testcase-ID 25236 */
#define NAVMS_TESTCASE_137    (NAVMS_TESTCASE_ID_BASE + 137)  /* Testcase-ID 25237 */
#define NAVMS_TESTCASE_138    (NAVMS_TESTCASE_ID_BASE + 138)  /* Testcase-ID 25238 */
#define NAVMS_TESTCASE_139    (NAVMS_TESTCASE_ID_BASE + 139)  /* Testcase-ID 25239 */
#define NAVMS_TESTCASE_140    (NAVMS_TESTCASE_ID_BASE + 140)  /* Testcase-ID 25240 */
#define NAVMS_TESTCASE_141    (NAVMS_TESTCASE_ID_BASE + 141)  /* Testcase-ID 25241 */
#define NAVMS_TESTCASE_142    (NAVMS_TESTCASE_ID_BASE + 142)  /* Testcase-ID 25242 */
#define NAVMS_TESTCASE_143    (NAVMS_TESTCASE_ID_BASE + 143)  /* Testcase-ID 25243 */
#define NAVMS_TESTCASE_144    (NAVMS_TESTCASE_ID_BASE + 144)  /* Testcase-ID 25244 */
#define NAVMS_TESTCASE_145    (NAVMS_TESTCASE_ID_BASE + 145)  /* Testcase-ID 25245 */
#define NAVMS_TESTCASE_146    (NAVMS_TESTCASE_ID_BASE + 146)  /* Testcase-ID 25246 */
#define NAVMS_TESTCASE_147    (NAVMS_TESTCASE_ID_BASE + 147)  /* Testcase-ID 25247 */
#define NAVMS_TESTCASE_148    (NAVMS_TESTCASE_ID_BASE + 148)  /* Testcase-ID 25248 */
#define NAVMS_TESTCASE_149    (NAVMS_TESTCASE_ID_BASE + 149)  /* Testcase-ID 25249 */
#define NAVMS_TESTCASE_150    (NAVMS_TESTCASE_ID_BASE + 150)  /* Testcase-ID 25250 */
#define NAVMS_TESTCASE_151    (NAVMS_TESTCASE_ID_BASE + 151)  /* Testcase-ID 25251 */
#define NAVMS_TESTCASE_152    (NAVMS_TESTCASE_ID_BASE + 152)  /* Testcase-ID 25252 */
#define NAVMS_TESTCASE_153    (NAVMS_TESTCASE_ID_BASE + 153)  /* Testcase-ID 25253 */
#define NAVMS_TESTCASE_154    (NAVMS_TESTCASE_ID_BASE + 154)  /* Testcase-ID 25254 */
#define NAVMS_TESTCASE_155    (NAVMS_TESTCASE_ID_BASE + 155)  /* Testcase-ID 25255 */
#define NAVMS_TESTCASE_156    (NAVMS_TESTCASE_ID_BASE + 156)  /* Testcase-ID 25256 */
#define NAVMS_TESTCASE_157    (NAVMS_TESTCASE_ID_BASE + 157)  /* Testcase-ID 25257 */
#define NAVMS_TESTCASE_158    (NAVMS_TESTCASE_ID_BASE + 158)  /* Testcase-ID 25258 */
#define NAVMS_TESTCASE_159    (NAVMS_TESTCASE_ID_BASE + 159)  /* Testcase-ID 25259 */
#define NAVMS_TESTCASE_160    (NAVMS_TESTCASE_ID_BASE + 160)  /* Testcase-ID 25260 */
#define NAVMS_TESTCASE_161    (NAVMS_TESTCASE_ID_BASE + 161)  /* Testcase-ID 25261 */
#define NAVMS_TESTCASE_162    (NAVMS_TESTCASE_ID_BASE + 162)  /* Testcase-ID 25262 */
#define NAVMS_TESTCASE_163    (NAVMS_TESTCASE_ID_BASE + 163)  /* Testcase-ID 25263 */
#define NAVMS_TESTCASE_164    (NAVMS_TESTCASE_ID_BASE + 164)  /* Testcase-ID 25264 */
#define NAVMS_TESTCASE_165    (NAVMS_TESTCASE_ID_BASE + 165)  /* Testcase-ID 25265 */
#define NAVMS_TESTCASE_166    (NAVMS_TESTCASE_ID_BASE + 166)  /* Testcase-ID 25266 */
#define NAVMS_TESTCASE_167    (NAVMS_TESTCASE_ID_BASE + 167)  /* Testcase-ID 25267 */
#define NAVMS_TESTCASE_168    (NAVMS_TESTCASE_ID_BASE + 168)  /* Testcase-ID 25268 */
#define NAVMS_TESTCASE_169    (NAVMS_TESTCASE_ID_BASE + 169)  /* Testcase-ID 25269 */
#define NAVMS_TESTCASE_170    (NAVMS_TESTCASE_ID_BASE + 170)  /* Testcase-ID 25270 */
#define NAVMS_TESTCASE_171    (NAVMS_TESTCASE_ID_BASE + 171)  /* Testcase-ID 25271 */
#define NAVMS_TESTCASE_172    (NAVMS_TESTCASE_ID_BASE + 172)  /* Testcase-ID 25272 */
#define NAVMS_TESTCASE_173    (NAVMS_TESTCASE_ID_BASE + 173)  /* Testcase-ID 25273 */
#define NAVMS_TESTCASE_174    (NAVMS_TESTCASE_ID_BASE + 174)  /* Testcase-ID 25274 */
#define NAVMS_TESTCASE_175    (NAVMS_TESTCASE_ID_BASE + 175)  /* Testcase-ID 25275 */
#define NAVMS_TESTCASE_176    (NAVMS_TESTCASE_ID_BASE + 176)  /* Testcase-ID 25276 */
#define NAVMS_TESTCASE_177    (NAVMS_TESTCASE_ID_BASE + 177)  /* Testcase-ID 25277 */
#define NAVMS_TESTCASE_178    (NAVMS_TESTCASE_ID_BASE + 178)  /* Testcase-ID 25278 */
#define NAVMS_TESTCASE_179    (NAVMS_TESTCASE_ID_BASE + 179)  /* Testcase-ID 25279 */
#define NAVMS_TESTCASE_180    (NAVMS_TESTCASE_ID_BASE + 180)  /* Testcase-ID 25280 */
#define NAVMS_TESTCASE_181    (NAVMS_TESTCASE_ID_BASE + 181)  /* Testcase-ID 25281 */
#define NAVMS_TESTCASE_182    (NAVMS_TESTCASE_ID_BASE + 182)  /* Testcase-ID 25282 */
#define NAVMS_TESTCASE_183    (NAVMS_TESTCASE_ID_BASE + 183)  /* Testcase-ID 25283 */
#define NAVMS_TESTCASE_184    (NAVMS_TESTCASE_ID_BASE + 184)  /* Testcase-ID 25284 */
#define NAVMS_TESTCASE_185    (NAVMS_TESTCASE_ID_BASE + 185)  /* Testcase-ID 25285 */
#define NAVMS_TESTCASE_186    (NAVMS_TESTCASE_ID_BASE + 186)  /* Testcase-ID 25286 */
#define NAVMS_TESTCASE_187    (NAVMS_TESTCASE_ID_BASE + 187)  /* Testcase-ID 25287 */
#define NAVMS_TESTCASE_188    (NAVMS_TESTCASE_ID_BASE + 188)  /* Testcase-ID 25288 */
#define NAVMS_TESTCASE_189    (NAVMS_TESTCASE_ID_BASE + 189)  /* Testcase-ID 25289 */
#define NAVMS_TESTCASE_190    (NAVMS_TESTCASE_ID_BASE + 190)  /* Testcase-ID 25290 */
#define NAVMS_TESTCASE_191    (NAVMS_TESTCASE_ID_BASE + 191)  /* Testcase-ID 25291 */
#define NAVMS_TESTCASE_192    (NAVMS_TESTCASE_ID_BASE + 192)  /* Testcase-ID 25292 */
#define NAVMS_TESTCASE_193    (NAVMS_TESTCASE_ID_BASE + 193)  /* Testcase-ID 25293 */
#define NAVMS_TESTCASE_194    (NAVMS_TESTCASE_ID_BASE + 194)  /* Testcase-ID 25294 */
#define NAVMS_TESTCASE_195    (NAVMS_TESTCASE_ID_BASE + 195)  /* Testcase-ID 25295 */
#define NAVMS_TESTCASE_196    (NAVMS_TESTCASE_ID_BASE + 196)  /* Testcase-ID 25296 */
#define NAVMS_TESTCASE_197    (NAVMS_TESTCASE_ID_BASE + 197)  /* Testcase-ID 25297 */
#define NAVMS_TESTCASE_198    (NAVMS_TESTCASE_ID_BASE + 198)  /* Testcase-ID 25298 */
#define NAVMS_TESTCASE_199    (NAVMS_TESTCASE_ID_BASE + 199)  /* Testcase-ID 25299 */
#define NAVMS_TESTCASE_200    (NAVMS_TESTCASE_ID_BASE + 200)  /* Testcase-ID 25300 */

/* Testcase-ID range for MS Search Testcases from 25301-25400 */
#define NAVMS_TESTCASE_201    (NAVMS_TESTCASE_ID_BASE + 201)  /* Testcase-ID 25301 */
#define NAVMS_TESTCASE_202    (NAVMS_TESTCASE_ID_BASE + 202)  /* Testcase-ID 25302 */
#define NAVMS_TESTCASE_203    (NAVMS_TESTCASE_ID_BASE + 203)  /* Testcase-ID 25303 */
#define NAVMS_TESTCASE_204    (NAVMS_TESTCASE_ID_BASE + 204)  /* Testcase-ID 25304 */
#define NAVMS_TESTCASE_205    (NAVMS_TESTCASE_ID_BASE + 205)  /* Testcase-ID 25305 */
#define NAVMS_TESTCASE_206    (NAVMS_TESTCASE_ID_BASE + 206)  /* Testcase-ID 25306 */
#define NAVMS_TESTCASE_207    (NAVMS_TESTCASE_ID_BASE + 207)  /* Testcase-ID 25307 */
#define NAVMS_TESTCASE_208    (NAVMS_TESTCASE_ID_BASE + 208)  /* Testcase-ID 25308 */
#define NAVMS_TESTCASE_209    (NAVMS_TESTCASE_ID_BASE + 209)  /* Testcase-ID 25309 */
#define NAVMS_TESTCASE_210    (NAVMS_TESTCASE_ID_BASE + 210)  /* Testcase-ID 25310 */
#define NAVMS_TESTCASE_211    (NAVMS_TESTCASE_ID_BASE + 211)  /* Testcase-ID 25311 */
#define NAVMS_TESTCASE_212    (NAVMS_TESTCASE_ID_BASE + 212)  /* Testcase-ID 25312 */
#define NAVMS_TESTCASE_213    (NAVMS_TESTCASE_ID_BASE + 213)  /* Testcase-ID 25313 */
#define NAVMS_TESTCASE_214    (NAVMS_TESTCASE_ID_BASE + 214)  /* Testcase-ID 25314 */
#define NAVMS_TESTCASE_215    (NAVMS_TESTCASE_ID_BASE + 215)  /* Testcase-ID 25315 */
#define NAVMS_TESTCASE_216    (NAVMS_TESTCASE_ID_BASE + 216)  /* Testcase-ID 25316 */
#define NAVMS_TESTCASE_217    (NAVMS_TESTCASE_ID_BASE + 217)  /* Testcase-ID 25317 */
#define NAVMS_TESTCASE_218    (NAVMS_TESTCASE_ID_BASE + 218)  /* Testcase-ID 25318 */
#define NAVMS_TESTCASE_219    (NAVMS_TESTCASE_ID_BASE + 219)  /* Testcase-ID 25319 */
#define NAVMS_TESTCASE_220    (NAVMS_TESTCASE_ID_BASE + 220)  /* Testcase-ID 25320 */
#define NAVMS_TESTCASE_221    (NAVMS_TESTCASE_ID_BASE + 221)  /* Testcase-ID 25321 */
#define NAVMS_TESTCASE_222    (NAVMS_TESTCASE_ID_BASE + 222)  /* Testcase-ID 25322 */
#define NAVMS_TESTCASE_223    (NAVMS_TESTCASE_ID_BASE + 223)  /* Testcase-ID 25323 */
#define NAVMS_TESTCASE_224    (NAVMS_TESTCASE_ID_BASE + 224)  /* Testcase-ID 25324 */
#define NAVMS_TESTCASE_225    (NAVMS_TESTCASE_ID_BASE + 225)  /* Testcase-ID 25325 */
#define NAVMS_TESTCASE_226    (NAVMS_TESTCASE_ID_BASE + 226)  /* Testcase-ID 25326 */
#define NAVMS_TESTCASE_227    (NAVMS_TESTCASE_ID_BASE + 227)  /* Testcase-ID 25327 */
#define NAVMS_TESTCASE_228    (NAVMS_TESTCASE_ID_BASE + 228)  /* Testcase-ID 25328 */
#define NAVMS_TESTCASE_229    (NAVMS_TESTCASE_ID_BASE + 229)  /* Testcase-ID 25329 */
#define NAVMS_TESTCASE_230    (NAVMS_TESTCASE_ID_BASE + 230)  /* Testcase-ID 25330 */
#define NAVMS_TESTCASE_231    (NAVMS_TESTCASE_ID_BASE + 231)  /* Testcase-ID 25331 */
#define NAVMS_TESTCASE_232    (NAVMS_TESTCASE_ID_BASE + 232)  /* Testcase-ID 25332 */
#define NAVMS_TESTCASE_233    (NAVMS_TESTCASE_ID_BASE + 233)  /* Testcase-ID 25333 */
#define NAVMS_TESTCASE_234    (NAVMS_TESTCASE_ID_BASE + 234)  /* Testcase-ID 25334 */
#define NAVMS_TESTCASE_235    (NAVMS_TESTCASE_ID_BASE + 235)  /* Testcase-ID 25335 */
#define NAVMS_TESTCASE_236    (NAVMS_TESTCASE_ID_BASE + 236)  /* Testcase-ID 25336 */
#define NAVMS_TESTCASE_237    (NAVMS_TESTCASE_ID_BASE + 237)  /* Testcase-ID 25337 */
#define NAVMS_TESTCASE_238    (NAVMS_TESTCASE_ID_BASE + 238)  /* Testcase-ID 25338 */
#define NAVMS_TESTCASE_239    (NAVMS_TESTCASE_ID_BASE + 239)  /* Testcase-ID 25339 */
#define NAVMS_TESTCASE_240    (NAVMS_TESTCASE_ID_BASE + 240)  /* Testcase-ID 25340 */
#define NAVMS_TESTCASE_241    (NAVMS_TESTCASE_ID_BASE + 241)  /* Testcase-ID 25341 */
#define NAVMS_TESTCASE_242    (NAVMS_TESTCASE_ID_BASE + 242)  /* Testcase-ID 25342 */
#define NAVMS_TESTCASE_243    (NAVMS_TESTCASE_ID_BASE + 243)  /* Testcase-ID 25343 */
#define NAVMS_TESTCASE_244    (NAVMS_TESTCASE_ID_BASE + 244)  /* Testcase-ID 25344 */
#define NAVMS_TESTCASE_245    (NAVMS_TESTCASE_ID_BASE + 245)  /* Testcase-ID 25345 */
#define NAVMS_TESTCASE_246    (NAVMS_TESTCASE_ID_BASE + 246)  /* Testcase-ID 25346 */
#define NAVMS_TESTCASE_247    (NAVMS_TESTCASE_ID_BASE + 247)  /* Testcase-ID 25347 */
#define NAVMS_TESTCASE_248    (NAVMS_TESTCASE_ID_BASE + 248)  /* Testcase-ID 25348 */
#define NAVMS_TESTCASE_249    (NAVMS_TESTCASE_ID_BASE + 249)  /* Testcase-ID 25349 */
#define NAVMS_TESTCASE_250    (NAVMS_TESTCASE_ID_BASE + 250)  /* Testcase-ID 25350 */
#define NAVMS_TESTCASE_251    (NAVMS_TESTCASE_ID_BASE + 251)  /* Testcase-ID 25351 */
#define NAVMS_TESTCASE_252    (NAVMS_TESTCASE_ID_BASE + 252)  /* Testcase-ID 25352 */
#define NAVMS_TESTCASE_253    (NAVMS_TESTCASE_ID_BASE + 253)  /* Testcase-ID 25353 */
#define NAVMS_TESTCASE_254    (NAVMS_TESTCASE_ID_BASE + 254)  /* Testcase-ID 25354 */
#define NAVMS_TESTCASE_255    (NAVMS_TESTCASE_ID_BASE + 255)  /* Testcase-ID 25355 */
#define NAVMS_TESTCASE_256    (NAVMS_TESTCASE_ID_BASE + 256)  /* Testcase-ID 25356 */
#define NAVMS_TESTCASE_257    (NAVMS_TESTCASE_ID_BASE + 257)  /* Testcase-ID 25357 */
#define NAVMS_TESTCASE_258    (NAVMS_TESTCASE_ID_BASE + 258)  /* Testcase-ID 25358 */
#define NAVMS_TESTCASE_259    (NAVMS_TESTCASE_ID_BASE + 259)  /* Testcase-ID 25359 */
#define NAVMS_TESTCASE_260    (NAVMS_TESTCASE_ID_BASE + 260)  /* Testcase-ID 25360 */
#define NAVMS_TESTCASE_261    (NAVMS_TESTCASE_ID_BASE + 261)  /* Testcase-ID 25361 */
#define NAVMS_TESTCASE_262    (NAVMS_TESTCASE_ID_BASE + 262)  /* Testcase-ID 25362 */
#define NAVMS_TESTCASE_263    (NAVMS_TESTCASE_ID_BASE + 263)  /* Testcase-ID 25363 */
#define NAVMS_TESTCASE_264    (NAVMS_TESTCASE_ID_BASE + 264)  /* Testcase-ID 25364 */
#define NAVMS_TESTCASE_265    (NAVMS_TESTCASE_ID_BASE + 265)  /* Testcase-ID 25365 */
#define NAVMS_TESTCASE_266    (NAVMS_TESTCASE_ID_BASE + 266)  /* Testcase-ID 25366 */
#define NAVMS_TESTCASE_267    (NAVMS_TESTCASE_ID_BASE + 267)  /* Testcase-ID 25367 */
#define NAVMS_TESTCASE_268    (NAVMS_TESTCASE_ID_BASE + 268)  /* Testcase-ID 25368 */
#define NAVMS_TESTCASE_269    (NAVMS_TESTCASE_ID_BASE + 269)  /* Testcase-ID 25369 */
#define NAVMS_TESTCASE_270    (NAVMS_TESTCASE_ID_BASE + 270)  /* Testcase-ID 25370 */
#define NAVMS_TESTCASE_271    (NAVMS_TESTCASE_ID_BASE + 271)  /* Testcase-ID 25371 */
#define NAVMS_TESTCASE_272    (NAVMS_TESTCASE_ID_BASE + 272)  /* Testcase-ID 25372 */
#define NAVMS_TESTCASE_273    (NAVMS_TESTCASE_ID_BASE + 273)  /* Testcase-ID 25373 */
#define NAVMS_TESTCASE_274    (NAVMS_TESTCASE_ID_BASE + 274)  /* Testcase-ID 25374 */
#define NAVMS_TESTCASE_275    (NAVMS_TESTCASE_ID_BASE + 275)  /* Testcase-ID 25375 */
#define NAVMS_TESTCASE_276    (NAVMS_TESTCASE_ID_BASE + 276)  /* Testcase-ID 25376 */
#define NAVMS_TESTCASE_277    (NAVMS_TESTCASE_ID_BASE + 277)  /* Testcase-ID 25377 */
#define NAVMS_TESTCASE_278    (NAVMS_TESTCASE_ID_BASE + 278)  /* Testcase-ID 25378 */
#define NAVMS_TESTCASE_279    (NAVMS_TESTCASE_ID_BASE + 279)  /* Testcase-ID 25379 */
#define NAVMS_TESTCASE_280    (NAVMS_TESTCASE_ID_BASE + 280)  /* Testcase-ID 25380 */
#define NAVMS_TESTCASE_281    (NAVMS_TESTCASE_ID_BASE + 281)  /* Testcase-ID 25381 */
#define NAVMS_TESTCASE_282    (NAVMS_TESTCASE_ID_BASE + 282)  /* Testcase-ID 25382 */
#define NAVMS_TESTCASE_283    (NAVMS_TESTCASE_ID_BASE + 283)  /* Testcase-ID 25383 */
#define NAVMS_TESTCASE_284    (NAVMS_TESTCASE_ID_BASE + 284)  /* Testcase-ID 25384 */
#define NAVMS_TESTCASE_285    (NAVMS_TESTCASE_ID_BASE + 285)  /* Testcase-ID 25385 */
#define NAVMS_TESTCASE_286    (NAVMS_TESTCASE_ID_BASE + 286)  /* Testcase-ID 25386 */
#define NAVMS_TESTCASE_287    (NAVMS_TESTCASE_ID_BASE + 287)  /* Testcase-ID 25387 */
#define NAVMS_TESTCASE_288    (NAVMS_TESTCASE_ID_BASE + 288)  /* Testcase-ID 25388 */
#define NAVMS_TESTCASE_289    (NAVMS_TESTCASE_ID_BASE + 289)  /* Testcase-ID 25389 */
#define NAVMS_TESTCASE_290    (NAVMS_TESTCASE_ID_BASE + 290)  /* Testcase-ID 25390 */
#define NAVMS_TESTCASE_291    (NAVMS_TESTCASE_ID_BASE + 291)  /* Testcase-ID 25391 */
#define NAVMS_TESTCASE_292    (NAVMS_TESTCASE_ID_BASE + 292)  /* Testcase-ID 25392 */
#define NAVMS_TESTCASE_293    (NAVMS_TESTCASE_ID_BASE + 293)  /* Testcase-ID 25393 */
#define NAVMS_TESTCASE_294    (NAVMS_TESTCASE_ID_BASE + 294)  /* Testcase-ID 25394 */
#define NAVMS_TESTCASE_295    (NAVMS_TESTCASE_ID_BASE + 295)  /* Testcase-ID 25395 */
#define NAVMS_TESTCASE_296    (NAVMS_TESTCASE_ID_BASE + 296)  /* Testcase-ID 25396 */
#define NAVMS_TESTCASE_297    (NAVMS_TESTCASE_ID_BASE + 297)  /* Testcase-ID 25397 */
#define NAVMS_TESTCASE_298    (NAVMS_TESTCASE_ID_BASE + 298)  /* Testcase-ID 25398 */
#define NAVMS_TESTCASE_299    (NAVMS_TESTCASE_ID_BASE + 299)  /* Testcase-ID 25399 */
#define NAVMS_TESTCASE_300    (NAVMS_TESTCASE_ID_BASE + 300)  /* Testcase-ID 22400 */


        /******************************************************************
        *               MS device discovery Testcases
        *******************************************************************/

STATUS NAVMS_001_DiscoverMediashareServers(void);

STATUS NAVMS_002_DiscGetDeviceInfoReq(ULONG testcase_id);

STATUS NAVMS_004_DiscGetDeviceInfoReqStr(ULONG testcase_id);

STATUS NAVMS_006_DiscGetDeviceListReq(ULONG testcase_id);

STATUS NAVMS_008_DiscGetAllRequestProp(void);

STATUS NAVMS_009_DiscGetAllPropsFromSameHandle(void);

STATUS NAVMS_010_DiscGetPartialAndCompleteListProp(void);

STATUS NAVMS_011_DiscGetPartialAndCompleteInfoProp(void);

STATUS NAVMS_012_DiscGetPartialAndCompleteStrProp(void);

STATUS  NAVMS_013_DiscInMultipleSessions(void);

STATUS NAVMS_014_DiscGetPropForAllSessionDevices(ULONG testcase_id);

STATUS NAVMS_016_DiscGetPropForRendererDevice(void);

STATUS NAVMS_017_DiscInStandByMode(void);

STATUS NAVMS_018_DiscStandbyInMiddleOfDiscovery(void);

STATUS NAVMS_019_DiscStopBeforeGettingList(void);

STATUS NAVMS_020_DiscMultipleSessionsWtDiffParambag(void);

STATUS NAVMS_021_DiscForVariousInputParams(UBYTE indx);

STATUS NAVMS_031_DiscInfoReqForVariousParams(ULONG testcase_id);

STATUS NAVMS_033_DiscListReqForVariousParams(ULONG testcase_id);

STATUS NAVMS_037_DiscInfoReqStrForVariousParams(ULONG testcase_id);

STATUS NAVMS_039_DiscInvalidParmInOneSession(void);

STATUS NAVMS_040_DiscPassInvalidTypeInOneSession(void);

STATUS NAVMS_041_DiscForIncompleteParams(ULONG testcase_id);

STATUS  NAVMS_045_DiscMoreThanMaxSessions(void);

STATUS NAVMS_046_DiscGetPropAfterDiscoveryStop(void);

STATUS NAVMS_047_DiscWithoutSetParambag(ULONG testcase_id);

STATUS NAVMS_049_DiscStartForInvalidParams(ULONG testcase_id);

STATUS NAVMS_051_DiscStopForInvalidHandle(ULONG testcase_id);

STATUS NAVMS_053_DiscGetPropertiesForInvalidParam(ULONG testcase_id);

STATUS NAVMS_056_DiscGetPropForNullParam(ULONG testcase_id);

STATUS NAVMS_058_DiscDeviceInfoReqForNullParam(ULONG testcase_id);

STATUS NAVMS_060_DiscDeviceListReqForNullParam(ULONG testcase_id);

STATUS NAVMS_062_DiscDeviceInfoReqStrForNullParam(ULONG testcase_id);

STATUS NAVMS_064_DiscStopInOneSession(void);


        /******************************************************************
        *               MS Navigator Browsing Testcases
        *******************************************************************/

STATUS NAVMS_101_BrowForMetadataProperties(ULONG testcase_id);

STATUS NAVMS_107_BrowContForDirectChild(ULONG testcase_id);

STATUS NAVMS_110_BrowVariousBrowseReqs(ULONG testcase_id);

STATUS NAVMS_122_BrowByPassingDeviceId(ULONG testcase_id);

STATUS NAVMS_130_BrowMultTimesForSameHandle(void);

STATUS NAVMS_131_BrowAgainBySameHandleForDiffObjId(void);

STATUS NAVMS_132_BrowAgainBySameHandleForDiffFlag(void);

STATUS NAVMS_133_BrowAgainBySameHandleForDiffParambag(void);

STATUS NAVMS_134_BrowInMultipleSessions(void);

STATUS NAVMS_135_BrowseInMultipleSessionsByDiffParambag(void);

STATUS NAVMS_136_BrowCreateMoreThanMaxSessions(void);

STATUS NAVMS_137_BrowInvalidParambagInOneSession(void);

STATUS NAVMS_138_BrowStopBeforeResponse(void);

STATUS NAVMS_139_BrowWithoutSetParambag(void);

STATUS NAVMS_140_BrowForInvalidParamHandle(void);

STATUS NAVMS_141_BrowByInvalidParambagParams(UBYTE indx);

STATUS NAVMS_157_BrowNullCheckInCreateSession(ULONG testcase_id);

STATUS NAVMS_159_BrowForInvalidParams(ULONG testcase_id);

STATUS NAVMS_163_BrowDestroyInvalidSessionHandle(void);

STATUS NAVMS_164_BrowByNullParams(ULONG testcase_id);


        /******************************************************************
        *               MS Navigator search Testcases
        *******************************************************************/

STATUS NAVMS_201_SrchContentsInRootContainer(void);

STATUS NAVMS_202_SrchForDiffConfiguration(ULONG testcase_id);

STATUS NAVMS_211_SrchForDiffFilterCriteria(ULONG testcase_id);

STATUS NAVMS_224_SrchForDiffSortCriteria(ULONG testcase_id);

STATUS NAVMS_230_SrchForDiffSearchCriteria(ULONG testcase_id);

STATUS NAVMS_235_SrchForDiffTypeOfDev(ULONG testcase_id);

STATUS NAVMS_237_SrchForOtherReqLang(ULONG testcase_id);

STATUS NAVMS_240_SrchForDiffAssetTypes(ULONG testcase_id);

STATUS NAVMS_249_SrchMultipleTimeBySameHndl(void);

STATUS NAVMS_250_SrchByDiffReqForSameHndl(void);

STATUS NAVMS_251_SrchByDiffFilterForSameHndl(void);

STATUS NAVMS_252_SrchByDiffSortCriteriaForSameHndl(void);

STATUS NAVMS_253_SrchInMultipleSessions(void);

STATUS NAVMS_254_SrchByDiffParambagInMltpleSessions(void);

STATUS NAVMS_255_SrchByDiffReqInEachSession(void);

STATUS NAVMS_256_SrchByDiffFiltersInEachSession(void);

STATUS NAVMS_257_SrchByDiffSortCriteriaInEachSession(void);

STATUS NAVMS_258_SrchMoreThanMaxSessions(void);

STATUS NAVMS_259_SrchForVariousReqt(ULONG testcase_id);

STATUS NAVMS_264_SrchByIncompleteParams(ULONG testcase_id);

STATUS NAVMS_272_SrchByInvalidParams(ULONG testcase_id);

STATUS NAVMS_276_SrchAfterDestroySessionHandle(void);

STATUS NAVMS_277_SrchDestroySessionBeforeResponse(void);

STATUS NAVMS_278_SrchByInvalidDevInfo(ULONG testcase_id);

STATUS NAVMS_280_SrchDestroyByInvalidHandle(void);

STATUS NAVMS_281_SrchWithoutSetParambag(ULONG testcase_id);

STATUS NAVMS_283_SrchCreateSessionByNullParam(ULONG testcase_id);

STATUS NAVMS_285_SrchByNullReq(void);

STATUS NAVMS_286_SrchByNullParamValues(void);


#endif /* _NAVMS_TESTCASE_H_ */
