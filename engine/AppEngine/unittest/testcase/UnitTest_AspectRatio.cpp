/******************************************************************************
*           Copyright (c) 2006       : NDS                                    *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Bmock - Aspect Ratio                                *
*  File Name           :  UnitTest_AspectRatio.cpp                            *
*  Author              :  Franklin Suvi Jesudhas                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Bmock Test cases for the Aspect Ratio.              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   FranklinJ  $$Date:   May 18 2010  12:13:12   *
*                                                                             *
******************************************************************************/

/******************************************************************************
*  MUST TO READ/FOLLOW before compiling the BMOCK tests for the aspect ratio  *
*******************************************************************************
*  1.  Comment out all the functions other than the ones mentioned below from *
*      system.c                                                               *
*      i)   ENGAPISystemSetTransientAspectRatioDisplayFormat                  *
*      ii)  ENGAPISystemSetAspectRatioDisplayFormat                           *
*      iii) ENGAPISystemGetCurrentAspectRatioDisplayFormat                    *
*      iv)  ENGAPISYSTEMGetTransientDisplayFormat                             *
*      v)   ENGAPISystemAPIGetVideoOutputGroups                               *
*      vi)  SYSTEM_MapDisplayFormatTypeToCoreType                             *
*      vii) SYSTEM_MapCoreTypeToDisplayModeType                               *
*      viii)SYSTEM_MapDisplayFormatTypeToDisplayModeType                      *
*      ix)  SYSTEM_MapCoreTypeToDisplayFormatType                             *
*  2.  Comment out all the functinos other than the ones mentioned below from *
*      hidef.c                                                                *
*      i)   ENGAPIHIDEFSetAspectRatioDisplayFormat                            *
*      ii)  ENGAPIHIDEFGetTransientDisplayFormat                              *
*      iii) ENGAPIHIDEFSetTransientAspectRatioDisplayFormat                   *
*  3.  Make sure that you're working on a project.  For eg. Tata Sky.  This   *
*      is required because in order to compile the source code files we need  *
*      the header files from CORE, which is not availble in the ENGINE repo.  *
******************************************************************************/

#include "stdafx.h"

using namespace bmock;

extern "C"
{
	#include <string.h>
	#include <stdlib.h>

	#include "type.h"
	#include "device.h"

	/* XTV includes */
	#include "xtv1_037.h"

	#include "apitype.h"
	#include "apiinit.h"
	#include "apisvm.h"
	#include "apigui.h"
	#include "apigfx.h"
	#include "apicagen.h"
	#include "apicaprv.h"
	#include "apihdtv.h"
	#include "apidld.h"
	#include "apisienq.h"
	#include "apievent.h"
	#include "apiusrio.h"
	#include "apirtc.h"
	#include "apimodem.h"
	#include "apidld.h"
	#include "apicontext.h"

	/*appmgr header files*/
	#include "appmgr.h"
	#include "appmgrevent.h"

	#include "memcfg.h"
	#include "appbase.h"
	#include "states.h"
	#include "parental.h"
	#include "nvram.h"
	#include "data2ird.h"
	#include "dvbsim.h"
	#include "blocked.h"
	#include "videoguard.h"
	#include "system.h"
	#include "stream.h"
	#include "usermonitoring.h"
	#include "transportstream.h"
	#include "dvbsim.h"
	#include "favourites.h"
	#include "onsim.h"
	#include "persistentstore.h"
	#include "hidef.h"
	#include "apisienq.h"
	#include "stream.h"
	#include "purchase.h"
	#include "xtvsim.h"
	#include "autofav.h"
	#include "swdownload.h"
}

namespace AppEngine_AspectRatio
{
	struct TestVideoOutGroup : public VIDEO_OUT_GROUP
	{
		TestVideoOutGroup(){}
		TestVideoOutGroup( USHORT video_out_group_id, USHORT ports_connected, VIDEO_OUTPUT_TYPE video_out_group_type)
		{
			VIDEO_OUT_GROUP::video_out_group_id = video_out_group_id;
			VIDEO_OUT_GROUP::ports_connected = ports_connected;
			VIDEO_OUT_GROUP::video_out_group_type = video_out_group_type;
		}
	};

	struct TestAvailableVideoOutputGroups : public AVAILABLE_VIDEO_OUTPUT_GROUPS
	{
		TestAvailableVideoOutputGroups(){}
		TestAvailableVideoOutputGroups(UBYTE num_video_out_groups,TestVideoOutGroup *video_out_group)
		{
			AVAILABLE_VIDEO_OUTPUT_GROUPS::num_video_out_groups = num_video_out_groups;
			//Add for loop if reqd
			AVAILABLE_VIDEO_OUTPUT_GROUPS::video_out_group[0] = *video_out_group;
			AVAILABLE_VIDEO_OUTPUT_GROUPS::video_out_group[1] = *video_out_group;
			AVAILABLE_VIDEO_OUTPUT_GROUPS::video_out_group[0].video_out_group_type = HIGH_DEFINITION;
		}
	};

	struct AspectRatioTest
	{
		AspectRatioTest()
		:	videoOutputGroup(2,&video_out_group),
			actualVideoOutputGroup(2,&video_out_group),
			video_out_group(0,1,STANDARD_DEFINITION),
			RetValue(OK),
			aspectRatio(TV_16_9),
			DisplayFormat(DF_LETTER_BOX)
		{
		}

		TestVideoOutGroup video_out_group;
		TestAvailableVideoOutputGroups videoOutputGroup,actualVideoOutputGroup;
		AVAILABLE_VIDEO_OUTPUT_GROUPS actual, expected;
		TV_ASPECT_RATIOS aspectRatio, aspectRatio1;
		DISPLAY_FORMAT DisplayFormat, DisplayFormat1;
		STATUS RetValue;
	};

	/**
	 * General Rules.
	 * In this you would find the test cases grouped at function level ie one
	 * BMOCK_TEST for each function.  But it is always better to have many
	 * testcases for a function.
	 */

	//hidef.c

	BMOCK_TEST(AspectRatioTest, ENGAPIHIDEFSetAspectRatioDisplayFormat)
	{
		RetValue = OK;

		videoOutputGroup.video_out_group[0].video_out_group_type = STANDARD_DEFINITION;
		videoOutputGroup.video_out_group[1].video_out_group_type = HIGH_DEFINITION;
		/* Setting the expectation for APIGetVideoOutputGroups, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		/* Setting the expectation for APISetAspectRatioAndDisplayFormat, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APISetAspectRatioAndDisplayFormat(0, DF_TYPE_PREFERRED, (TV_ASPECT_RATIOS)0, DF_PILLAR_BOX, (DF_OVERRIDE_TYPE)-1));
		BMOCK_REPLAY;

		BOOST_CHECK(RetValue == ENGAPIHIDEFSetAspectRatioDisplayFormat(0, DISPLAY_MODE_PILLARBOX));
		BMOCK_VERIFY;

		/* Setting the expectation for APIGetVideoOutputGroups, expecting ERROR */
		BMOCK_EXPECT_RETURN(ERROR, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_REPLAY;

		/* Expecting error status */
		BOOST_CHECK_EQUAL(ERROR, ENGAPIHIDEFSetAspectRatioDisplayFormat(0, DISPLAY_MODE_PILLARBOX));
		BMOCK_VERIFY;

		/* Setting the expectation for APIGetVideoOutputGroups, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		/* Setting the expectation for APISetAspectRatioAndDisplayFormat, expecting ERROR.  Passing invalid arguments */
		BMOCK_EXPECT_RETURN(ERROR, APISetAspectRatioAndDisplayFormat(0, DF_TYPE_PREFERRED, (TV_ASPECT_RATIOS)0, DF_PILLAR_BOX, (DF_OVERRIDE_TYPE)-1));
		BMOCK_REPLAY;

		/* Expecting an error */
		BOOST_CHECK_EQUAL(ERROR, ENGAPIHIDEFSetAspectRatioDisplayFormat(0, DISPLAY_MODE_PILLARBOX));
		BMOCK_VERIFY;
	}

	BMOCK_TEST(AspectRatioTest, ENGAPIHIDEFGetTransientDisplayFormat)
	{
		RetValue = OK;
		UBYTE Format = 0;
		UBYTE id = 0;
		videoOutputGroup.video_out_group[0].video_out_group_type = STANDARD_DEFINITION;
		videoOutputGroup.video_out_group[1].video_out_group_type = HIGH_DEFINITION;

		BOOST_CHECK_EQUAL(ERROR, ENGAPIHIDEFGetTransientDisplayFormat(NULL));

		/* Setting the expectation for APIGetVideoOutputGroups, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		/* Setting the expectation for APIGetCurrentDisplayFormat, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		/* Passing-in valid input arguments */
		BOOST_CHECK(RetValue == ENGAPIHIDEFGetTransientDisplayFormat(&Format));
		BMOCK_VERIFY;

		/* Setting the expectation for APIGetVideoOutputGroups, expecting ERROR */
		BMOCK_EXPECT_RETURN(ERROR, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_REPLAY;
		/* Passing-in valid input arguments */
		BOOST_CHECK_EQUAL(ERROR, ENGAPIHIDEFGetTransientDisplayFormat(&Format));
		BMOCK_VERIFY;

		/* Setting the expectation for APIGetVideoOutputGroups, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_EXPECT_RETURN(ERROR, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		/* Passing-in valid input arguments */
		BOOST_CHECK_EQUAL(ERROR, ENGAPIHIDEFGetTransientDisplayFormat(&Format));
		BMOCK_VERIFY;

		aspectRatio = TV_ALL_RATIOS;
		/* Setting the expectation for APIGetVideoOutputGroups, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		/* Setting the expectation for APIGetCurrentDisplayFormat, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		/* Passing-in valid input arguments */
		BOOST_CHECK_EQUAL(ERROR, ENGAPIHIDEFGetTransientDisplayFormat(&Format));
		BMOCK_VERIFY;

		//DisplayFormat = (DisplayFormatType)(DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT+1);
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_EXPECT_RETURN(OK, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		/* Passing-in valid input arguments */
		BOOST_CHECK_EQUAL(ERROR, ENGAPIHIDEFGetTransientDisplayFormat(&Format));
		BMOCK_VERIFY;
	}

	BMOCK_TEST(AspectRatioTest, ENGAPIHIDEFSetTransientAspectRatioDisplayFormat)
	{
		RetValue = OK;
		UBYTE id = 0;
		videoOutputGroup.video_out_group[0].video_out_group_type = STANDARD_DEFINITION;
		videoOutputGroup.video_out_group[1].video_out_group_type = HIGH_DEFINITION;

		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_EXPECT_RETURN(OK, APISetAspectRatioAndDisplayFormat(0, DF_TYPE_OVERRIDE, (TV_ASPECT_RATIOS)0, DF_PILLAR_BOX, (DF_OVERRIDE_TYPE)0));
		BMOCK_REPLAY;
		/* To check the old enum values for display format */
		BOOST_CHECK(RetValue == ENGAPIHIDEFSetTransientAspectRatioDisplayFormat(0, DISPLAY_MODE_PILLARBOX));
//		BOOST_CHECK(RetValue == ENGAPIHIDEFSetTransientAspectRatioDisplayFormat(0, DISPLAY_FORMAT_PILLAR_BOX));
		BMOCK_VERIFY;

		BMOCK_EXPECT_RETURN(ERROR, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_REPLAY;
		/* To check the old enum values for display format */
		BOOST_CHECK_EQUAL(ERROR, ENGAPIHIDEFSetTransientAspectRatioDisplayFormat(0, DISPLAY_MODE_PILLARBOX));
		BMOCK_VERIFY;

		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_EXPECT_RETURN(OK, APISetAspectRatioAndDisplayFormat(0, DF_TYPE_OVERRIDE, (TV_ASPECT_RATIOS)0, DF_PILLAR_BOX, (DF_OVERRIDE_TYPE)0));
		BMOCK_REPLAY;
		/* To check the old enum values for display format */
		BOOST_CHECK(RetValue == ENGAPIHIDEFSetTransientAspectRatioDisplayFormat(0, DISPLAY_FORMAT_PILLAR_BOX));
		BMOCK_VERIFY;

		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_REPLAY;
		/* To check the old enum values for display format */
		BOOST_CHECK_EQUAL(ERROR, ENGAPIHIDEFSetTransientAspectRatioDisplayFormat(0, (DisplayFormatType)(DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT+1)));
		BMOCK_VERIFY;


	}

	// system.c

	BMOCK_TEST(AspectRatioTest, ENGAPISystemSetTransientAspectRatioDisplayFormat)
	{
		/* Setting the expectation for APISetAspectRatioAndDisplayFormat, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APISetAspectRatioAndDisplayFormat(0, DF_TYPE_OVERRIDE, (TV_ASPECT_RATIOS)0, DF_PASS_THROUGH, (DF_OVERRIDE_TYPE)0));
		BMOCK_REPLAY;

		BOOST_CHECK_EQUAL(OK, ENGAPISystemSetTransientAspectRatioDisplayFormat(0,0,DISPLAY_FORMAT_PASS_THROUGH, 0));
		BOOST_CHECK_EQUAL(ERROR, ENGAPISystemSetTransientAspectRatioDisplayFormat(0,0,(DisplayFormatType)(DISPLAY_FORMAT_PASS_THROUGH-1), 0));
		BMOCK_VERIFY;
	}


	BMOCK_TEST(AspectRatioTest, ENGAPISystemSetAspectRatioDisplayFormat )
    {
		RetValue = OK;

		BOOST_CHECK(RetValue != ENGAPISystemSetAspectRatioDisplayFormat(0,0,(DisplayFormatType)(DISPLAY_FORMAT_PASS_THROUGH-1)));
		/* Setting the expectation for APISetAspectRatioAndDisplayFormat, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APISetAspectRatioAndDisplayFormat(0, DF_TYPE_PREFERRED, (TV_ASPECT_RATIOS)0, DF_PASS_THROUGH, (DF_OVERRIDE_TYPE)-1));
		BMOCK_REPLAY;

		BOOST_CHECK(RetValue == ENGAPISystemSetAspectRatioDisplayFormat(0,0,(DisplayFormatType)(DISPLAY_FORMAT_PASS_THROUGH)));

		BMOCK_VERIFY;
	}

	BMOCK_TEST(AspectRatioTest, ENGAPISystemGetCurrentAspectRatioDisplayFormat)
	{
		RetValue = OK;

		DisplayFormatType dispFormat;
		UBYTE aspectRatio, id = 0;
		videoOutputGroup.video_out_group[0].video_out_group_type = STANDARD_DEFINITION;
		/* Setting the expectation for APIGetCurrentDisplayFormat, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;

		/* Passing valid arguments */
		BOOST_CHECK(RetValue == ENGAPISystemGetCurrentAspectRatioDisplayFormat(0, &aspectRatio, &dispFormat));
		/* Passing invalid arguments */
		BOOST_CHECK(RetValue != ENGAPISystemGetCurrentAspectRatioDisplayFormat(0, NULL, NULL));

		BMOCK_VERIFY;

		/* Setting the expectation for APIGetCurrentDisplayFormat, expecting ERROR */
		BMOCK_EXPECT_RETURN(ERROR, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;

		/* Passing valid arguments */
		BOOST_CHECK_EQUAL(ERROR, ENGAPISystemGetCurrentAspectRatioDisplayFormat(0, &aspectRatio, &dispFormat));

		BMOCK_VERIFY;

		BMOCK_EXPECT_RETURN(OK, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;

		BOOST_CHECK(RetValue == ENGAPISystemGetCurrentAspectRatioDisplayFormat(0, &aspectRatio, NULL));
		/* Passing invalid arguments */
		BMOCK_VERIFY;

		BMOCK_EXPECT_RETURN(OK, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		BOOST_CHECK(RetValue == ENGAPISystemGetCurrentAspectRatioDisplayFormat(0, NULL, &dispFormat));
		BMOCK_VERIFY;

	}

	/* This test checks the different Display Format for various inputs */
	BMOCK_TEST(AspectRatioTest, ENGAPISYSTEMGetTransientDisplayFormat)
	{
		UBYTE displayFormat = 0;
		UBYTE id = 0;

		//videoOutputGroup.video_out_group[0].video_out_group_type = STANDARD_DEFINITION;

		BOOST_CHECK_EQUAL(ERROR, ENGAPISYSTEMGetTransientDisplayFormat (NULL));
		/* Setting the expectation for APIGetVideoOutputGroups, expecting ERROR */
		BMOCK_EXPECT_RETURN(ERROR, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_REPLAY;
		BOOST_CHECK_EQUAL(ERROR, ENGAPISYSTEMGetTransientDisplayFormat (&displayFormat));
		BMOCK_VERIFY;

		/* Setting the expectation for APIGetVideoOutputGroups, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_EXPECT_RETURN(OK, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		BOOST_CHECK_EQUAL(OK, ENGAPISYSTEMGetTransientDisplayFormat (&displayFormat));
		BMOCK_VERIFY;

		/* Setting the expectation for APIGetVideoOutputGroups, expecting OK */
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_EXPECT_RETURN(ERROR, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		BOOST_CHECK_EQUAL(ERROR, ENGAPISYSTEMGetTransientDisplayFormat (&displayFormat));
		BMOCK_VERIFY;

		aspectRatio = TV_ALL_RATIOS;
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_EXPECT_RETURN(ERROR, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		BOOST_CHECK_EQUAL(ERROR, ENGAPISYSTEMGetTransientDisplayFormat (&displayFormat));
		BMOCK_VERIFY;

		aspectRatio = TV_ALL_RATIOS;
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_EXPECT_RETURN(OK, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		BOOST_CHECK_EQUAL(ERROR, ENGAPISYSTEMGetTransientDisplayFormat (&displayFormat));
		BMOCK_VERIFY;

		DisplayFormat = (DISPLAY_FORMAT)(DF_CENTER_CUT_3_125_PERCENT+1);
		aspectRatio = TV_16_9;
		BMOCK_EXPECT_RETURN(OK, APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_EXPECT_RETURN(OK, APIGetCurrentDisplayFormat(id,
			out_raw_mem((TV_ASPECT_RATIOS *)&aspectRatio, 1),
			out_raw_mem((DISPLAY_FORMAT *)&DisplayFormat, 1)));
		BMOCK_REPLAY;
		BOOST_CHECK_EQUAL(ERROR, ENGAPISYSTEMGetTransientDisplayFormat (&displayFormat));
		BMOCK_VERIFY;
	}

	BMOCK_TEST(AspectRatioTest, ENGAPISystemAPIGetVideoOutputGroups)
	{
		BOOST_CHECK_EQUAL(ERROR, ENGAPISystemAPIGetVideoOutputGroups(NULL));

		BMOCK_EXPECT_RETURN(OK,APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_REPLAY;
		BOOST_CHECK_EQUAL(OK, ENGAPISystemAPIGetVideoOutputGroups(&actualVideoOutputGroup));
		//BOOST_CHECK_EQUAL(videoOutputGroup, actualVideoOutputGroup);
		BMOCK_VERIFY;

		BMOCK_EXPECT_RETURN(ERROR,APIGetVideoOutputGroups(out_raw_mem((AVAILABLE_VIDEO_OUTPUT_GROUPS *)&videoOutputGroup, 1)));
		BMOCK_REPLAY;
		BOOST_CHECK_EQUAL(ERROR, ENGAPISystemAPIGetVideoOutputGroups(&actualVideoOutputGroup));
		BMOCK_VERIFY;
	}

	/*  This test verifies the SYSTEM_MapDisplayFormatTypeToCoreType() for different mapping values */
	BMOCK_TEST(AspectRatioTest, SYSTEM_MapDisplayFormatTypeToCoreType)
	{
		RetValue = OK;
		DISPLAY_FORMAT displayFormat;

		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToCoreType(DISPLAY_FORMAT_PASS_THROUGH, &displayFormat));
		BOOST_CHECK_EQUAL(displayFormat, DF_PASS_THROUGH);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToCoreType(DISPLAY_FORMAT_LETTER_BOX, &displayFormat));
		BOOST_CHECK_EQUAL(displayFormat, DF_LETTER_BOX);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToCoreType(DISPLAY_FORMAT_PILLAR_BOX, &displayFormat));
		BOOST_CHECK_EQUAL(displayFormat, DF_PILLAR_BOX);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToCoreType(DISPLAY_FORMAT_FIT_TO_SCREEN, &displayFormat));
		BOOST_CHECK_EQUAL(displayFormat, DF_FIT_TO_SCREEN);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToCoreType(DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT, &displayFormat));
		BOOST_CHECK_EQUAL(displayFormat, DF_CENTER_CUT_12_5_PERCENT);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToCoreType(DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT, &displayFormat));
		BOOST_CHECK_EQUAL(displayFormat, DF_CENTER_CUT_6_25_PERCENT);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToCoreType(DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT, &displayFormat));
		BOOST_CHECK_EQUAL(displayFormat, DF_CENTER_CUT_3_125_PERCENT);
		BOOST_CHECK(RetValue != SYSTEM_MapDisplayFormatTypeToCoreType((DisplayFormatType)(DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT+1), &displayFormat));
	}

	/*  This test verifies the SYSTEM_MapDisplayModeTypeToDisplayFormatType() for different mapping values */
	BMOCK_TEST(AspectRatioTest, SYSTEM_MapDisplayModeTypeToDisplayFormatType)
	{
		RetValue = OK;
		DisplayFormatType dispFormat;

		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_HORIZ_EXPANSION, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_FIT_TO_SCREEN);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_PILLARBOX, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_PILLAR_BOX);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_VERT_PAN_SCAN, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_HORIZ_COMPRESSION, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_FIT_TO_SCREEN);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_LETTERBOX, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_LETTER_BOX);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_HORIZ_PAN_SCAN, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_PILLAR_BOX, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_PILLAR_BOX);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_LETTER_BOX, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_LETTER_BOX);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_CENTER_CUT, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_FIT_TO_SCREEN, &dispFormat));
		BOOST_CHECK_EQUAL(dispFormat, DISPLAY_FORMAT_FIT_TO_SCREEN);
		BOOST_CHECK(RetValue != SYSTEM_MapDisplayModeTypeToDisplayFormatType((DisplayModeType)(DISPLAY_MODE_FIT_TO_SCREEN+1), &dispFormat));
		//BOOST_CHECK(RetValue != SYSTEM_MapDisplayModeTypeToDisplayFormatType(DISPLAY_MODE_FIT_TO_SCREEN, NULL));
	}

	/*  This test verifies the SYSTEM_MapCoreTypeToDisplayModeType() for different mapping values */
	BMOCK_TEST(AspectRatioTest, SYSTEM_MapCoreTypeToDisplayModeType)
	{
		RetValue = OK;
		DisplayModeType dispMode;

		BOOST_CHECK(RetValue != SYSTEM_MapCoreTypeToDisplayModeType(TV_4_3, DF_PASS_THROUGH, &dispMode));
		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayModeType(TV_4_3, DF_LETTER_BOX, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_LETTERBOX);
		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayModeType(TV_4_3, DF_PILLAR_BOX, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_PILLARBOX);
		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayModeType(TV_4_3, DF_FIT_TO_SCREEN, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_HORIZ_COMPRESSION);
		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayModeType(TV_16_9, DF_FIT_TO_SCREEN, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_HORIZ_EXPANSION);
		BOOST_CHECK(RetValue != SYSTEM_MapCoreTypeToDisplayModeType(TV_ALL_RATIOS, DF_FIT_TO_SCREEN, &dispMode));
		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayModeType(TV_4_3, DF_CENTER_CUT_12_5_PERCENT, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_HORIZ_PAN_SCAN);
		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayModeType(TV_16_9, DF_CENTER_CUT_6_25_PERCENT, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_VERT_PAN_SCAN);
		BOOST_CHECK(RetValue != SYSTEM_MapCoreTypeToDisplayModeType(TV_ALL_RATIOS, DF_CENTER_CUT_3_125_PERCENT, &dispMode));
		BOOST_CHECK(RetValue != SYSTEM_MapCoreTypeToDisplayModeType(TV_ALL_RATIOS, (DISPLAY_FORMAT)(DF_CENTER_CUT_3_125_PERCENT+1), &dispMode));
	}

	/*  This test verifies the SYSTEM_MapDisplayFormatTypeToDisplayModeType() for different mapping values */
	BMOCK_TEST(AspectRatioTest, SYSTEM_MapDisplayFormatTypeToDisplayModeType)
	{
		RetValue = OK;
		DisplayModeType dispMode;

		BOOST_CHECK(RetValue != SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_4_3, DISPLAY_FORMAT_PASS_THROUGH, &dispMode));
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_4_3, DISPLAY_FORMAT_LETTER_BOX, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_LETTERBOX);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_4_3, DISPLAY_FORMAT_PILLAR_BOX, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_PILLARBOX);

		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_4_3, DISPLAY_FORMAT_FIT_TO_SCREEN, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_HORIZ_COMPRESSION);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_16_9, DISPLAY_FORMAT_FIT_TO_SCREEN, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_HORIZ_EXPANSION);
		BOOST_CHECK(RetValue != SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_ALL_RATIOS, DISPLAY_FORMAT_FIT_TO_SCREEN, &dispMode));

		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_4_3, DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_HORIZ_PAN_SCAN);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_4_3, DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_HORIZ_PAN_SCAN);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_4_3, DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_HORIZ_PAN_SCAN);

		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_16_9, DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_VERT_PAN_SCAN);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_16_9, DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_VERT_PAN_SCAN);
		BOOST_CHECK(RetValue == SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_16_9, DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT, &dispMode));
		BOOST_CHECK_EQUAL(dispMode, DISPLAY_MODE_VERT_PAN_SCAN);

		BOOST_CHECK(RetValue != SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_ALL_RATIOS, DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT, &dispMode));
		BOOST_CHECK(RetValue != SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_ALL_RATIOS, DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT, &dispMode));
		BOOST_CHECK(RetValue != SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_ALL_RATIOS, DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT, &dispMode));

		BOOST_CHECK(RetValue != SYSTEM_MapDisplayFormatTypeToDisplayModeType(TV_4_3, (DisplayFormatType)(DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT+1), &dispMode));
	}

	/*  This test verifies the SYSTEM_MapCoreTypeToDisplayFormatType() for different mapping values */
	BMOCK_TEST(AspectRatioTest, SYSTEM_MapCoreTypeToDisplayFormatType)
	{
		RetValue = OK;
		DisplayFormatType FormatType;

		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayFormatType(DF_PASS_THROUGH, &FormatType));
		BOOST_CHECK_EQUAL(FormatType, DISPLAY_FORMAT_PASS_THROUGH);

		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayFormatType(DF_LETTER_BOX, &FormatType));
		BOOST_CHECK_EQUAL(FormatType, DISPLAY_FORMAT_LETTER_BOX);

		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayFormatType(DF_PILLAR_BOX, &FormatType));
		BOOST_CHECK_EQUAL(FormatType, DISPLAY_FORMAT_PILLAR_BOX);

		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayFormatType(DF_FIT_TO_SCREEN, &FormatType));
		BOOST_CHECK_EQUAL(FormatType, DISPLAY_FORMAT_FIT_TO_SCREEN);

		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayFormatType(DF_CENTER_CUT_12_5_PERCENT, &FormatType));
		BOOST_CHECK_EQUAL(FormatType, DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT);

		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayFormatType(DF_CENTER_CUT_6_25_PERCENT, &FormatType));
		BOOST_CHECK_EQUAL(FormatType, DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT);

		BOOST_CHECK(RetValue == SYSTEM_MapCoreTypeToDisplayFormatType(DF_CENTER_CUT_3_125_PERCENT, &FormatType));
		BOOST_CHECK_EQUAL(FormatType, DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT);

		//BOOST_CHECK(RetValue != SYSTEM_MapCoreTypeToDisplayFormatType(DF_PASS_THROUGH, NULL));
		BOOST_CHECK(RetValue != SYSTEM_MapCoreTypeToDisplayFormatType((DISPLAY_FORMAT)(DF_CENTER_CUT_3_125_PERCENT+1), &FormatType));
	}
}
