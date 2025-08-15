/* ***************************************************************************
 *  Copyright (c) 2025  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  Evo Platform L3
 *  Task/Module Name		:  AspectRatio
 *  File Name           	:  AspectRatioSuite.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AspectRatio;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.system.DisplayFormatType;
import com.nds.epg.system.VideoOutputGroup;

/*
 * AspectRatio Suite.
 */
public class AspectRatioSuite extends Suite
{
	public static final long WAIT_TO_TUNE = 30000L;
	
	public TestCaseParam testCaseParam = null;
	
	public void init(TestCaseParam param)
	{
		
	}

	public void unInit()
	{
		
	}
	
	/**
	 * Returns the AspectRatio in String format.
	 * @param aspectRatio - Refer VideoOutputGroup
	 * @return aspectRatio - AspectRatio in String format
	 */
	public static String getAspectRatioString(int aspectRatio)
	{
		switch (aspectRatio) 
		{
			case VideoOutputGroup.ASPECT_RATIO_4_3:
				return "ASPECT_RATIO_4_3";
				
			case VideoOutputGroup.ASPECT_RATIO_16_9:
				return "ASPECT_RATIO_16_9";
				
			case VideoOutputGroup.ASPECT_RATIO_ALL_RATIOS:
				return "ASPECT_RATIO_ALL_RATIOS";

			default:
				return "INVALID_ASPECT_RATIO : " + aspectRatio;
		}
	}
	
	/**
	 * Returns the DisplayFormat in String format.
	 * @param displayFormat - Refer DisplayFormatType
	 * @return displayFormat - DisplayFormat in String format
	 */
	public static String getDisplayFormatString(int displayFormat)
	{
		switch (displayFormat) 
		{
			case DisplayFormatType.DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT:
				return "DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT";
				
			case DisplayFormatType.DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT:
				return "DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT";
				
			case DisplayFormatType.DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT:
				return "DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT";
				
			case DisplayFormatType.DISPLAY_FORMAT_FIT_TO_SCREEN:
				return "DISPLAY_FORMAT_FIT_TO_SCREEN";
				
			case DisplayFormatType.DISPLAY_FORMAT_LETTER_BOX:
				return "DISPLAY_FORMAT_LETTER_BOX";
				
			case DisplayFormatType.DISPLAY_FORMAT_PASS_THROUGH:
				return "DISPLAY_FORMAT_PASS_THROUGH";
				
			case DisplayFormatType.DISPLAY_FORMAT_PILLAR_BOX:
				return "DISPLAY_FORMAT_PILLAR_BOX";

			default:
				return "INVALID_DISPLAY_FORMAT : " + displayFormat;
		}
	}
}
