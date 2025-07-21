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
 *  File Name           	:  AspectRatioTestCase9.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AspectRatio;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 * Set preferred AspectRatio and DisplayFormat,tune to channel and verify the same.
 * TV type is HD.
 */
public class AspectRatioTestCase9 extends TestCase
{
	private TestCaseParam testCaseParam;
	
	private int inputVideoChannel;
	
	private int aspectRatio;

	private int displayFormat;
	
	private static int tempVideoService = 0;
	
	private VideoControl videoControl;
	
	protected VideoOutputGroup[] videoOuputGroups;
	
	protected VideoOutputGroup videoOuputGroup;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug(" Entering [AspectRatioTestCase9] [init()]");
		
		this.testCaseParam = param;
		
		try
		{
			inputVideoChannel = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIDEO_SERVICE");
			TestLog.debug(" [AspectRatioTestCase9] [init()] Input Video Channel is " + inputVideoChannel);
			
			aspectRatio = ParameterExtractor.getIntParamValue(testCaseParam, "ASPECT_RATIO");
			TestLog.debug(" [AspectRatioTestCase9] [init()] Aspect Ratio is " + AspectRatioSuite.getAspectRatioString(aspectRatio));
			
			displayFormat = ParameterExtractor.getIntParamValue(testCaseParam, "DISPLAY_FORMAT");
			TestLog.debug(" [AspectRatioTestCase9] [init()] Dispaly Format is " + AspectRatioSuite.getDisplayFormatString(displayFormat));
		}
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [AspectRatioTestCase9][init()] Exception Caught: IllegalArgumentException ");
			return false;
		}
		
		try 
		{
			videoControl = SystemManager.getInstance().getVideoControl();
		} 
		catch (PersistentStoreException e) 
		{
			TestLog.debug(" [AspectRatioTestCase9][init()] Exception Caught: PersistentStoreException ");
			return false;
		}
		
		try 
		{
			videoOuputGroups = videoControl.getVideoOutputGroups();
		} 
		catch (ControlException e) 
		{
			TestLog.debug(" [AspectRatioTestCase9][init()] Exception Caught: ControlException ");
			return false;
		}
		
		if(!getVideoOutputGroup())
		{
			return false;
		}
			
		TestLog
				.debug(" [AspectRatioTestCase9] [init()] Setting the Preferred AspectRatio:"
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
			TestLog.debug(" [AspectRatioTestCase9][init()] Exception Caught: IllegalArgumentException, Reason : " + e.getMessage());
			return false;
		}
		
		TestLog.debug(" [AspectRatioTestCase9] [init()] Applying the Preferred AspectRatio and DisplayFormat to MW ");
		try 
		{
			videoOuputGroup.applyPreferredAspectRatioDisplayFormat();
		} 
		catch (UnableToSetParameterException e) 
		{
			TestLog.debug(" [AspectRatioTestCase9][init()] Exception Caught: UnableToSetParameterException ");
			return false;
		}
		
		TestLog.debug(" [AspectRatioTestCase9] [init()] Persisting the Preferred AspectRatio and DisplayFormat to NVRAM ");
		try 
		{
			videoOuputGroup.commitSettings();
		} 
		catch (PersistentStoreException e) 
		{
			TestLog.debug(" [AspectRatioTestCase9][init()] Exception Caught: PersistentStoreException ");
			return false;
		}
		return true;
	}

	public void execute() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase9] [execute()]");
		
		if(inputVideoChannel != tempVideoService)
		{
			TestLog.debug(" [AspectRatioTestCase9] [execute()] Tuning to the channel " + inputVideoChannel);
			try 
			{
				new ServiceSelector().tuneToChannel(inputVideoChannel);
				wait(AspectRatioSuite.WAIT_TO_TUNE);
				tempVideoService = inputVideoChannel;
			} 
			catch (IllegalArgumentException e) 
			{
				TestLog.debug(" [AspectRatioTestCase9][execute()] Exception Caught: IllegalArgumentException ");
				setResult(FAIL);
			} 
			catch (ServiceNotFoundException e) 
			{
				TestLog.debug(" [AspectRatioTestCase9][execute()] Exception Caught: ServiceNotFoundException ");
				setResult(FAIL);
			} 
			catch (InvalidLocatorException e) 
			{
				TestLog.debug(" [AspectRatioTestCase9][execute()] Exception Caught: InvalidLocatorException ");
				setResult(FAIL);
			} 
			catch (StreamException e) 
			{
				TestLog.debug(" [AspectRatioTestCase9][execute()] Exception Caught: StreamException ");
				setResult(FAIL);
			}
			catch (InterruptedException e) 
			{
				TestLog.debug(" [AspectRatioTestCase9][execute()] Exception Caught: InterruptedException ");
				setResult(FAIL);
			}
		}
		else
			TestLog.debug(" [AspectRatioTestCase9] [execute()] Already tuned to the channel " + inputVideoChannel);
		
		TestLog.debug(" [AspectRatioTestCase9] [execute()] Getting the Preferred AspectRatio and DisplayFormat ");
		
		int preferredAspectRatio = videoOuputGroup.getPreferredAspectRatio();
		
		int preferredDisplayFormat = videoOuputGroup.getPreferredDisplayFormat();
		
		if(preferredAspectRatio == aspectRatio && preferredDisplayFormat == displayFormat)
		{
			setResult(PASS);
		}
		else
		{
			TestLog.debug(" [AspectRatioTestCase9][execute()] Expected AspectRatio is " + aspectRatio + " but was " + preferredAspectRatio);
			TestLog.debug(" [AspectRatioTestCase9][execute()] Expected DisplayFormat is " + displayFormat + " but was " + preferredDisplayFormat);
			setResult(FAIL);
		}
	}

	public void unInit() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase9] [unInit()]");
		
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
				TestLog.debug(" [AspectRatioTestCase9][init()] VideoOutputGroup Type is neither SD nor HD ");
				return false;
			}
			else if (videoOuputGroups[i].getGroupType() == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD)
			{
				videoOuputGroup = videoOuputGroups[i];
			}
		}
		if(videoOuputGroup == null)
		{
			TestLog.debug(" [AspectRatioTestCase9][init()] Expected VideoOutputGroup Type is HD but was SD ");
			return false ;
		}
		return true;
	}
}
