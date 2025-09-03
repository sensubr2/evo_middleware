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
*  Project Name      :   DROID
*  Task/Module Name  :   AV
*  File Name         :   av_TestCase.c
*  Author            :   abhisgu6
*  Originated        :   18/05/2017
*
*  Description       :   function prototype and macros defined
*
*
**************************************************************************/

#ifndef SUITE_AV_H
#define SUITE_AV_H

#define ESD_VIDEO                   (0x02)
#define ESD_AUDIO                   (0x04)
#define ESD_AUDIO_AC3               (0x09)
#define ESD_AUDIO_DOLBY_PLUS        (0x0E)
#define ESD_VIDEO_MPEG4             (0x0F)
#define ESD_AUDIO_MPEG4             (0x10)
#define ESD_VIDEO_HD                (0x11)
#define ESD_VIDEO_MPEG4_HD          (0x12)
#define ESD_AUDIO_MPEG4_HE_AAC      (0x13)
#define ESD_AUDIO_MPEG4_HE_AAC_V2   (0x14)
#define ESD_AUDIO_MPEG2_AAC         (0x15)
#define ESD_VIDEO_HEVC              (0x1D)  /* HEVC Video */
#define ESD_PCR                     (0xFF)
#define ESD_CLEAR_PID               (0xFFFF)

#define AV_TESTCASE_1   30101  /* Test case ID for Test case-1 */
#define AV_TESTCASE_2   30102  /* Test case ID for Test case-2 */
#define AV_TESTCASE_3   30103  /* Test case ID for Test case-3 */
#define AV_TESTCASE_4   30104  /* Test case ID for Test case-4 */
#define AV_TESTCASE_5   30105  /* Test case ID for Test case-5 */
#define AV_TESTCASE_6   30106  /* Test case ID for Test case-6 */
#define AV_TESTCASE_7   30107  /* Test case ID for Test case-7 */


typedef struct sub_table_params
{
    UBYTE                      table_id;
    USHORT                     table_id_extension_1;
    USHORT                     table_id_extension_2;
    USHORT                     table_id_extension_3;
    TABLE_ID_COMBINATIONS     sub_table_id_mask;
} SUB_TABLE_PARAMS;

typedef enum acquisition_combinations
{
    ACQUIRE_SUB_TABLE                   = 0,
    ACQUIRE_SUB_TABLE_VERSION           = 1,
    ACQUIRE_SECTIONS                    = 2,
    ACQUIRE_SECTIONS_VERSION            = 3,
    ACQUIRE_SUB_TABLE_VERSION_NEGATIVE  = 4
} ACQUISITION_COMBINATIONS;

typedef struct acquisition_params
{
    USHORT                         pid;
    UBYTE                          first_section_number;
    UBYTE                          last_section_number;
    UBYTE                          version_number;
    ACQUISITION_COMBINATIONS     acquisition_mask;
} ACQUISITION_PARAMS;

typedef enum {
    SD_MPEG2,
    HD_H264,
    UNKNOWN
} SET_STREAM_PID;

STATUS TestSuite_AV(ULONG testcase_id);
STATUS AV_TestCase_1(ULONG testcase_id);
STATUS AV_TestCase_2(ULONG testcase_id);
STATUS AV_TestCase_3(ULONG testcase_id);
STATUS AV_TestCase_4(ULONG testcase_id);

#endif /* SUITE_AV_H */

