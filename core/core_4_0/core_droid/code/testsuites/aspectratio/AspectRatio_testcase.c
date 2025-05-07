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
*  Task/Module Name  :   Aspect Ratio
*  File Name         :   AspectRatio_TestCase.c
*  Author            :   Manjunath B
*  Originated        :   02/09/2010
*  Description       :   Aspect Ratio TestCases
*
**************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"


/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "suite_AspectRatio.h"


#define VIDEO_GROUP_ID_FOR_HDTV     02  /*VIDEO_GROUP_ID - SDTV = 1 and HDTV = 2*/
#define VIDEO_GROUP_ID_FOR_SDTV     01  /*VIDEO_GROUP_ID - SDTV = 1 and HDTV = 2*/
#define INVALID_TV_ASPECT_RATIO     05  /* Invalid aspect ratio [Give any value other than 0 to 2]*/
#define INVALID_DF_ENTRY_SIZE       04  /* number of invalid display formats */



/*******************************************************************************
*
*  Function Name   : AspectRatio_TestCase_1
*
*  Description     : With TV_Type = HDTV, with invalid TV aspect ratio and passing
*                    all display formats on 4:3 or 16:9 Input video.
*                    [PRE CONDITION] : 1. 4:3 or 16:9 Input Video
*                                      2. Invalid TV AspectRatio
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives AspectRatio test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AspectRatio_TestCase_1(ULONG testcase_id)
{
    STATUS 				status           = NOT_OK;
    STATUS 				local_status     = OK;
    DF_OVERRIDE_TYPE 	override_type 	 = 0; /* If df_type given as DF_TYPE_PREFERRED then ignore the parameter override_type, so value is mentioned as 0 */
    DISPLAY_FORMAT 		display_format;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AspectRatio_TestCase_1",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all Display Formats*/
    for(display_format = DF_PASS_THROUGH; display_format <= DF_CENTER_CUT_3_125_PERCENT; display_format++)
    {
        /* pass invalid AspectRatio */
        status = APISetAspectRatioAndDisplayFormat( VIDEO_GROUP_ID_FOR_HDTV,
                                                    DF_TYPE_PREFERRED,
                                                    INVALID_TV_ASPECT_RATIO,
                                                    display_format,
                                                    override_type);
        if(status == ILLEGAL_PARAMETER)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_1",
                             "APISetAspectRatioAndDisplayFormat - ILLEGAL_PARAMETER, video_group_id=[%u], df_type=[%u], tv_aspect_ratio=[%u], display_format=[%u], status=[%u]\n",
                             VIDEO_GROUP_ID_FOR_HDTV, DF_TYPE_PREFERRED, INVALID_TV_ASPECT_RATIO, display_format, status));
            status = OK;
        }
        else
        {
            /* FAIL case */
			local_status = NOT_OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "AspectRatio_TestCase_1",
                             "APISetAspectRatioAndDisplayFormat, video_group_id=[%u], df_type=[%u], tv_aspect_ratio=[%u], display_format=[%u], status=[%u], local_status=[%u]\n",
                             VIDEO_GROUP_ID_FOR_HDTV, DF_TYPE_PREFERRED, INVALID_TV_ASPECT_RATIO, display_format, status, local_status));
        }
    }

    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_1",
                         "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_1",
                         "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }

    return(status);
}



/*******************************************************************************
*
*  Function Name   : AspectRatio_TestCase_2
*
*  Description     : With TV_Type = HDTV, TV aspect ratio = 16:9 and passing
*                    invalid display format on 4:3 or 16:9 Input video.
*                    [PRE CONDITION] : 1. 4:3 or 16:9 Input Video
*                                      2. TV AspectRatio Should be 16:9
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives AspectRatio test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AspectRatio_TestCase_2(ULONG testcase_id)
{
    STATUS 				status                                       = NOT_OK;
    STATUS 				local_status                                 = OK;
    DF_OVERRIDE_TYPE 	override_type                      			 = 0; /* If df_type given as DF_TYPE_PREFERRED then ignore the parameter override_type, so value is mentioned as 0 */
    TV_ASPECT_RATIOS 	aspect_ratio                       			 = TV_16_9;
    BYTE 				invalid_display_format[INVALID_DF_ENTRY_SIZE]= {-1, 10, 11, -10};/* Invalid Display formats */
    UBYTE 				df_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AspectRatio_TestCase_2",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    for(df_count = 0; df_count < INVALID_DF_ENTRY_SIZE; df_count++)
    {

        if((invalid_display_format[df_count] < DF_PASS_THROUGH) || (invalid_display_format[df_count] > DF_CENTER_CUT_3_125_PERCENT))
        {
            /* pass invalid display format */
            status = APISetAspectRatioAndDisplayFormat( VIDEO_GROUP_ID_FOR_HDTV,
                                                        DF_TYPE_PREFERRED,
                                                        aspect_ratio,
                                                        invalid_display_format[df_count],
                                                        override_type);
            if(status == ILLEGAL_PARAMETER)
            {
                /* PASS case */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_2",
                                 "APISetAspectRatioAndDisplayFormat - ILLEGAL_PARAMETER, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], invalid_display_format[df_count]=[%u], status=[%u]\n",
                                 VIDEO_GROUP_ID_FOR_HDTV, DF_TYPE_PREFERRED, aspect_ratio, invalid_display_format[df_count], status));
                status = OK;
            }
            else
            {
                /* FAIL case */
				local_status = NOT_OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "AspectRatio_TestCase_2",
                                 "APISetAspectRatioAndDisplayFormat, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], invalid_display_format[df_count]=[%u], status=[%u], local_status=[%u]\n",
                                 VIDEO_GROUP_ID_FOR_HDTV, DF_TYPE_PREFERRED, aspect_ratio, invalid_display_format[df_count], status, local_status));
            }
        }
        else
        {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_2",
                         "Valid display_format(Fail incase negative testcase),  invalid_display_format[df_count] = [%u]\n", invalid_display_format[df_count]));
        }
    }

    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_2",
                         "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_2",
                         "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }

    return(status);
}



/*******************************************************************************
*
*  Function Name   : AspectRatio_TestCase_3
*
*  Description     : With TV_Type = SDTV, with invalid TV aspect ratio and passing
*                    all display formats on 4:3 or 16:9 Input video.
*                    [PRE CONDITION] : 1. 4:3 or 16:9 Input Video
*                                      2. Invalid TV AspectRatio
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives AspectRatio test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AspectRatio_TestCase_3(ULONG testcase_id)
{
    STATUS 				status          = NOT_OK;
    STATUS 				local_status    = OK;
    DF_OVERRIDE_TYPE 	override_type  	= 0; /* If df_type given as DF_TYPE_PREFERRED then ignore the parameter override_type, so value is mentioned as 0 */
    DISPLAY_FORMAT 		display_format;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AspectRatio_TestCase_3",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all Display Formats*/
    for(display_format = DF_PASS_THROUGH; display_format <= DF_CENTER_CUT_3_125_PERCENT; display_format++)
    {
        /* pass invalid AspectRatio */
        status = APISetAspectRatioAndDisplayFormat( VIDEO_GROUP_ID_FOR_SDTV,
                                                    DF_TYPE_PREFERRED,
                                                    INVALID_TV_ASPECT_RATIO,
                                                    display_format,
                                                    override_type);
        if(status == ILLEGAL_PARAMETER)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_3",
                             "APISetAspectRatioAndDisplayFormat - ILLEGAL_PARAMETER, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], display_format=[%u], status=[%u]\n",
                             VIDEO_GROUP_ID_FOR_SDTV, DF_TYPE_PREFERRED, INVALID_TV_ASPECT_RATIO, display_format, status));
            status = OK;
        }
        else
        {
            /* FAIL case */
			local_status = NOT_OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "AspectRatio_TestCase_3",
                             "APISetAspectRatioAndDisplayFormat, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], display_format=[%u], status=[%u], local_status=[%u]\n",
                             VIDEO_GROUP_ID_FOR_SDTV, DF_TYPE_PREFERRED, INVALID_TV_ASPECT_RATIO, display_format, status, local_status));
        }
    }

    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_3",
                         "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_3",
                         "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }

    return(status);
}



/*******************************************************************************
*
*  Function Name   : AspectRatio_TestCase_4
*
*  Description     : With TV_Type = SDTV, with 4:3 TV aspect ratio and passing
*                    invalid display formats on 4:3 or 16:9 Input video.
*                    [PRE CONDITION] : 1. 4:3 or 16:9 Input Video
*                                      2. 4:3 TV AspectRatio
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives AspectRatio test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AspectRatio_TestCase_4(ULONG testcase_id)
{
    STATUS 				status                                       = NOT_OK;
    STATUS 				local_status                                 = OK;
    DF_OVERRIDE_TYPE 	override_type                      			 = 0; /* If df_type given as DF_TYPE_PREFERRED then ignore the parameter override_type, so value is mentioned as 0 */
    TV_ASPECT_RATIOS 	aspect_ratio                       			 = TV_4_3;
    BYTE 				invalid_display_format[INVALID_DF_ENTRY_SIZE]= {-1, 10, 11, -10};/* Invalid Display formats */
    UBYTE 				df_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AspectRatio_TestCase_4",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    for(df_count = 0; df_count < INVALID_DF_ENTRY_SIZE; df_count++)
    {

        if((invalid_display_format[df_count] < DF_PASS_THROUGH) || (invalid_display_format[df_count] > DF_CENTER_CUT_3_125_PERCENT))
        {
            /* pass invalid display format */
            status = APISetAspectRatioAndDisplayFormat( VIDEO_GROUP_ID_FOR_SDTV,
                                                        DF_TYPE_PREFERRED,
                                                        aspect_ratio,
                                                        invalid_display_format[df_count],
                                                        override_type);
            if(status == ILLEGAL_PARAMETER)
            {
                /* PASS case */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_4",
                                 "APISetAspectRatioAndDisplayFormat - ILLEGAL_PARAMETER, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], display_format=[%u], status=[%u]\n",
                                 VIDEO_GROUP_ID_FOR_SDTV, DF_TYPE_PREFERRED, aspect_ratio, invalid_display_format[df_count], status));
                status = OK;
            }
            else
            {
                /* FAIL case */
				local_status = NOT_OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "AspectRatio_TestCase_4",
                                 "APISetAspectRatioAndDisplayFormat, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], display_format=[%u], status=[%u], local_status=[%u]\n",
                                 VIDEO_GROUP_ID_FOR_SDTV, DF_TYPE_PREFERRED, aspect_ratio, invalid_display_format[df_count], status, local_status));
            }
        }
        else
        {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_4",
                         "Valid display_format,  display_format = [%u]\n", invalid_display_format[df_count]));
        }
    }

    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_4",
                         "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_4",
                         "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name   : AspectRatio_TestCase_5
*
*  Description     : With TV_Type = SDTV, with 16:9 TV aspect ratio and passing
*                    invalid display formats on 4:3 or 16:9 Input video.
*                    [PRE CONDITION] : 1. 4:3 or 16:9 Input Video
*                                      2. 16:9 TV AspectRatio
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives AspectRatio test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AspectRatio_TestCase_5(ULONG testcase_id)
{
    STATUS status                                       = NOT_OK;
    STATUS local_status                                 = OK;
    DF_OVERRIDE_TYPE override_type                      = 0; /* If df_type given as DF_TYPE_PREFERRED then ignore the parameter override_type, so value is mentioned as 0 */
    TV_ASPECT_RATIOS aspect_ratio                       = TV_16_9;
    BYTE invalid_display_format[INVALID_DF_ENTRY_SIZE]  = {-1, 10, 11, -10}; /* Invalid Display Formats */
    UBYTE df_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AspectRatio_TestCase_5",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    for(df_count = 0; df_count < INVALID_DF_ENTRY_SIZE; df_count++)
    {
        if((invalid_display_format[df_count] < DF_PASS_THROUGH) || (invalid_display_format[df_count] > DF_CENTER_CUT_3_125_PERCENT))
        {
            /* pass invalid display format */
            status = APISetAspectRatioAndDisplayFormat( VIDEO_GROUP_ID_FOR_SDTV,
                                                        DF_TYPE_PREFERRED,
                                                        aspect_ratio,
                                                        invalid_display_format[df_count],
                                                        override_type);
            if(status == ILLEGAL_PARAMETER)
            {
                /* PASS case */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_5",
                                 "APISetAspectRatioAndDisplayFormat - ILLEGAL_PARAMETER, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], display_format=[%u], status=[%u]\n",
                                 VIDEO_GROUP_ID_FOR_SDTV, DF_TYPE_PREFERRED, aspect_ratio, invalid_display_format[df_count], status));
                status = OK;
            }
            else
            {
                /* FAIL case */
				local_status = NOT_OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "AspectRatio_TestCase_5",
                                 "APISetAspectRatioAndDisplayFormat, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], display_format=[%u], status=[%u], local_status=[%u]\n",
                                 VIDEO_GROUP_ID_FOR_SDTV, DF_TYPE_PREFERRED, aspect_ratio, invalid_display_format[df_count], status, local_status));
            }
        }
        else
        {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_5",
                         "Valid display_format, display_format = [%u]\n", invalid_display_format[df_count]));
        }
    }

    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_5",
                         "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_5",
                         "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name   : AspectRatio_TestCase_6
*
*  Description     : With TV_Type = SDTV, with invalid TV aspect ratio and passing
*                    invalid display format on 4:3 or 16:9 Input video.
*                    [PRE CONDITION] : 1. 4:3 or 16:9 Input Video
*                                      2. Invalid TV AspectRatio
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives AspectRatio test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AspectRatio_TestCase_6(ULONG testcase_id)
{
    STATUS status                                       = NOT_OK;
    STATUS local_status                                 = OK;
    DF_OVERRIDE_TYPE override_type                      = 0; /* If df_type given as DF_TYPE_PREFERRED then ignore the parameter override_type, so value is mentioned as 0 */
    BYTE invalid_display_format[INVALID_DF_ENTRY_SIZE]  = {-1, 10, 11, -10};/* Invalid display formats */
    UBYTE df_count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AspectRatio_TestCase_6",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    for(df_count = 0; df_count < INVALID_DF_ENTRY_SIZE; df_count++)
    {
        if((invalid_display_format[df_count] < DF_PASS_THROUGH) || (invalid_display_format[df_count] > DF_CENTER_CUT_3_125_PERCENT))
        {
            /* pass invalid aspect ratio and invalid display format */
            status = APISetAspectRatioAndDisplayFormat( VIDEO_GROUP_ID_FOR_SDTV,
                                                        DF_TYPE_PREFERRED,
                                                        INVALID_TV_ASPECT_RATIO,
                                                        invalid_display_format[df_count],
                                                        override_type);
            if(status == ILLEGAL_PARAMETER)
            {
                /* PASS case */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_6",
                                 "APISetAspectRatioAndDisplayFormat - ILLEGAL_PARAMETER, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], display_format=[%u], status=[%u]\n",
                                 VIDEO_GROUP_ID_FOR_SDTV, DF_TYPE_PREFERRED, INVALID_TV_ASPECT_RATIO, invalid_display_format[df_count], status));
                status = OK;
            }
            else
            {
                /* FAIL case */
				local_status = NOT_OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "AspectRatio_TestCase_6",
                                 "APISetAspectRatioAndDisplayFormat, video_group_id=[%u], df_type=[%u], aspect_ratio=[%u], display_format=[%u], status=[%u], local_status=[%u]\n",
                                 VIDEO_GROUP_ID_FOR_SDTV, DF_TYPE_PREFERRED, INVALID_TV_ASPECT_RATIO, invalid_display_format[df_count], status, local_status));
            }
        }
        else
        {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_6",
                         "Valid display_format, display_format = [%u]\n", invalid_display_format[df_count]));
        }
    }

    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_6",
                         "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AspectRatio_TestCase_6",
                         "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }

    return(status);
}

