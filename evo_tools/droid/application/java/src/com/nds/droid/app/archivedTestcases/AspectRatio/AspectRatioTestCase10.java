/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  AspectRatio
 *  File Name           	:  AspectRatioTestCase10.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AspectRatio;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 * Negative Scenario: Set the UnSupported DispalyFormat for the AspectRatio
 * TV type is HD.
 */
public class AspectRatioTestCase10 extends TestCase
{
	private TestCaseParam testCaseParam;
	
	private VideoControl videoControl;
	
	protected VideoOutputGroup[] videoOuputGroups;
	
	protected VideoOutputGroup videoOuputGroup;

	private int inputVideoChannel;
	
	private int aspectRatio;

	private int displayFormat;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug(" Entering [AspectRatioTestCase10] [init()]");
		
		this.testCaseParam = param;
		
		try
		{
			inputVideoChannel = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIDEO_SERVICE");
			TestLog.debug(" [AspectRatioTestCase10] [init()] Input Video Channel is " + inputVideoChannel);
			
			aspectRatio = ParameterExtractor.getIntParamValue(testCaseParam, "ASPECT_RATIO");
			TestLog.debug(" [AspectRatioTestCase10] [init()] Aspect Ratio is " + AspectRatioSuite.getAspectRatioString(aspectRatio));
			
			displayFormat = ParameterExtractor.getIntParamValue(testCaseParam, "DISPLAY_FORMAT");
			TestLog.debug(" [AspectRatioTestCase10] [init()] Dispaly Format is " + AspectRatioSuite.getDisplayFormatString(displayFormat));
		}
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [AspectRatioTestCase10][init()] Exception Caught: IllegalArgumentException ");
			return false;
		}
		
		return true;
	}
	
	public void execute() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase10] [execute()]");
		
		try 
		{
			videoControl = SystemManager.getInstance().getVideoControl();
		} 
		catch (PersistentStoreException e) 
		{
			TestLog.debug(" [AspectRatioTestCase10][execute()] Exception Caught: PersistentStoreException ");
			setResult(FAIL);
		}
		
		try 
		{
			videoOuputGroups = videoControl.getVideoOutputGroups();
		} 
		catch (ControlException e) 
		{
			TestLog.debug(" [AspectRatioTestCase10][execute()] Exception Caught: ControlException ");
			setResult(FAIL);
		}
		
		if(!getVideoOutputGroup())
		{
			return;
		}
		
		TestLog
		.debug(" [AspectRatioTestCase10] [execute()] Setting the Preferred AspectRatio:"
				+ AspectRatioSuite.getAspectRatioString(aspectRatio)
				+ " and DisplayFormat:"
				+ AspectRatioSuite
						.getDisplayFormatString(displayFormat)
				+ " in local cache ");
		try
		{
			videoOuputGroup.setPreferredAspectRatioDisplayFormat(aspectRatio,
					displayFormat);
		}
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [AspectRatioTestCase10][execute()] Exception Caught: IllegalArgumentException, Reason : " + e.getMessage());
			setResult(FAIL);
		}
		
		TestLog.debug(" [AspectRatioTestCase10] [execute()] Applying the Preferred AspectRatio and DisplayFormat to MW ");
		try 
		{
			videoOuputGroup.applyPreferredAspectRatioDisplayFormat();
			TestLog.debug(" [AspectRatioTestCase10][execute()] Expected UnableToSetParameterException to be thrown but it is not thrown ");
			setResult(FAIL);
		} 
		catch (UnableToSetParameterException e) 
		{
			TestLog.debug(" [AspectRatioTestCase10][execute()] Exception Caught: UnableToSetParameterException ");
			setResult(PASS);
		}
	}

	public void unInit() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase10] [unInit()]");
		
		videoControl = null ;
		videoOuputGroup = null ;
		for (int i = 0; i < videoOuputGroups.length; i++) 
		{
			videoOuputGroups[i] = null ;
		}
		testCaseParam = null ;
	}

	protected boolean getVideoOutputGroup() 
	{
		for (int i = 0; i < videoOuputGroups.length; i++)
		{
			if(videoOuputGroups[i].getGroupType() != VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD && 
					videoOuputGroups[i].getGroupType() != VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD)
			{
				TestLog.debug(" AspectRatioTestCase10][init()] VideoOutputGroup Type is neither SD nor HD ");
				return false;
			}
			else if (videoOuputGroups[i].getGroupType() == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD)
			{
				videoOuputGroup = videoOuputGroups[i];
			}
		}
		if(videoOuputGroup == null)
		{
			TestLog.debug(" [AspectRatioTestCase10][execute()] None of the VideoOutputGroup Type is HD ");
			return false;
		}
		return true;
	}
}
