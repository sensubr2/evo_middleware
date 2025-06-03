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
 *  File Name           	:  AspectRatioTestCase14.java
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
 * Set transient AspectRatio and DisplayFormat,tune to some other channel and verify the current parameters.
 * TV type is HD.
 */
public class AspectRatioTestCase14 extends TestCase
{
	private TestCaseParam testCaseParam;
	
	private int inputVideoChannel1;
	
	private int inputVideoChannel2;
	
	private int aspectRatio;

	private int displayFormat;
	
	private int transientAspectRatio;

	private int transientDisplayFormat;
	
	private VideoControl videoControl;
	
	private VideoOutputGroup[] videoOuputGroups;
	
	private VideoOutputGroup videoOuputGroup;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug(" Entering [AspectRatioTestCase14] [init()]");
		
		this.testCaseParam = param;
		
		try
		{
			aspectRatio = ParameterExtractor.getIntParamValue(testCaseParam, "ASPECT_RATIO");
			TestLog.debug(" [AspectRatioTestCase14] [init()] Preferred Aspect Ratio is " + AspectRatioSuite.getAspectRatioString(aspectRatio));
			
			displayFormat = ParameterExtractor.getIntParamValue(testCaseParam, "DISPLAY_FORMAT");
			TestLog.debug(" [AspectRatioTestCase14] [init()] Preferred Dispaly Format is " + AspectRatioSuite.getDisplayFormatString(displayFormat));
			
			inputVideoChannel1 = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIDEO_SERVICE1");
			TestLog.debug(" [AspectRatioTestCase14] [init()] Input Video Channel is " + inputVideoChannel1);
			
			transientAspectRatio = ParameterExtractor.getIntParamValue(testCaseParam, "TRANSIENT_ASPECT_RATIO");
			TestLog.debug(" [AspectRatioTestCase14] [init()] Transient Aspect Ratio is " + AspectRatioSuite.getAspectRatioString(transientAspectRatio));
			
			transientDisplayFormat = ParameterExtractor.getIntParamValue(testCaseParam, "TRANSIENT_DISPLAY_FORMAT");
			TestLog.debug(" [AspectRatioTestCase14] [init()] Transient Dispaly Format is " + AspectRatioSuite.getDisplayFormatString(transientDisplayFormat));
			
			inputVideoChannel2 = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIDEO_SERVICE2");
			TestLog.debug(" [AspectRatioTestCase14] [init()] Input Video Channel is " + inputVideoChannel2);
		}
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][init()] Exception Caught: IllegalArgumentException ");
			return false;
		}
		
		try 
		{
			videoControl = SystemManager.getInstance().getVideoControl();
		} 
		catch (PersistentStoreException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][init()] Exception Caught: PersistentStoreException ");
			return false;
		}
		
		try 
		{
			videoOuputGroups = videoControl.getVideoOutputGroups();
		} 
		catch (ControlException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][init()] Exception Caught: ControlException ");
			return false;
		}
		
		if(!getVideoOutputGroup())
		{
			return false;
		}
		
		TestLog
		.debug(" [AspectRatioTestCase14] [init()] Setting the Preferred AspectRatio:"
				+ AspectRatioSuite.getAspectRatioString(aspectRatio)
				+ " and DisplayFormat:"
				+ AspectRatioSuite.getDisplayFormatString(displayFormat)
				+ " in local cache ");
		try
		{
			videoOuputGroup.setPreferredAspectRatioDisplayFormat(aspectRatio,
					displayFormat);
		}
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][init()] Exception Caught: IllegalArgumentException, Reason : " + e.getMessage());
			return false;
		}
		
		TestLog.debug(" [AspectRatioTestCase14] [init()] Applying the Preferred AspectRatio and DisplayFormat to MW ");
		try 
		{
			videoOuputGroup.applyPreferredAspectRatioDisplayFormat();
		} 
		catch (UnableToSetParameterException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][init()] Exception Caught: UnableToSetParameterException ");
			return false;
		}
		
		TestLog.debug(" [AspectRatioTestCase14] [init()] Persisting the Preferred AspectRatio and DisplayFormat to NVRAM ");
		try 
		{
			videoOuputGroup.commitSettings();
		} 
		catch (PersistentStoreException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][init()] Exception Caught: PersistentStoreException ");
			return false;
		}
		
		boolean tuneToSpecificChannel = tuneToSpecificChannel(inputVideoChannel1);
		
		if(!tuneToSpecificChannel)
			return false;
		
		TestLog
		.debug(" [AspectRatioTestCase14] [init()] Setting the Transient AspectRatio:"
				+ AspectRatioSuite.getAspectRatioString(transientAspectRatio)
				+ " and DisplayFormat:"
				+ AspectRatioSuite.getDisplayFormatString(transientDisplayFormat)
				+ " in local cache ");
		try
		{
			videoOuputGroup.setTransientAspectRatioDisplayFormat(transientAspectRatio,
					transientDisplayFormat, VideoOutputGroup.TRANSIENT_SETTING_TYPE_CURRENT_SERVICE);
		}
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][init()] Exception Caught: IllegalArgumentException, Reason : " + e.getMessage());
			return false;
		}
		
		TestLog.debug(" [AspectRatioTestCase14] [init()] Applying the Transient AspectRatio and DisplayFormat to MW ");
		try 
		{
			videoOuputGroup.applyTransientAspectRatioDisplayFormat();
		} 
		catch (UnableToSetParameterException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][init()] Exception Caught: UnableToSetParameterException ");
			return false;
		}
		
		int currentAspectRatio = 0;
		int currentDisplayFormat = 0;
		try
		{
			currentAspectRatio = videoOuputGroup.getCurrentAspectRatio();
			currentDisplayFormat = videoOuputGroup.getCurrentDisplayFormat();
			
			if(currentAspectRatio== transientAspectRatio && 
					currentDisplayFormat==transientDisplayFormat)
			{
				TestLog.debug(" [AspectRatioTestCase14][execute()] Transient parameters are set");
			}
			else
			{
				TestLog.debug(" [AspectRatioTestCase14][execute()] Transient parameters are not set");
				return false;
			}
		} 
		catch (Exception e)
		{
			TestLog.debug(" [AspectRatioTestCase14][execute()] Exception Caught: Exception ");
			return false;
		}
		return true;
	}

	public void execute() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase14] [execute()]");
		
		boolean tuneToSpecificChannel = tuneToSpecificChannel(inputVideoChannel2);
		if(!tuneToSpecificChannel)
			setResult(FAIL);
		
		TestLog.debug(" [AspectRatioTestCase14] [execute()] Getting the Current AspectRatio and DisplayFormat ");
		
		int currentAspectRatio = 0;
		int currentDisplayFormat = 0;
		try
		{
			currentAspectRatio = videoOuputGroup.getCurrentAspectRatio();
			currentDisplayFormat = videoOuputGroup.getCurrentDisplayFormat();
		} 
		catch (Exception e)
		{
			TestLog.debug(" [AspectRatioTestCase14][execute()] Exception Caught: Exception ");
			setResult(FAIL);
		}
		
		if(currentAspectRatio== aspectRatio && 
				currentDisplayFormat==displayFormat)
		{
			setResult(PASS);
		}
		else
		{
			TestLog
					.debug(" [AspectRatioTestCase14][execute()] Expected AspectRatio is "
							+ aspectRatio
							+ " but was "
							+ currentAspectRatio);
			TestLog
					.debug(" [AspectRatioTestCase14][execute()] Expected DisplayFormat is "
							+ displayFormat
							+ " but was " + currentDisplayFormat);
			setResult(FAIL);
		}
	}

	private boolean tuneToSpecificChannel(int inputVideoService)
	{
		boolean status = false ;
		TestLog.debug(" [AspectRatioTestCase14] Tuning to the channel " + inputVideoService);
		try 
		{
			new ServiceSelector().tuneToChannel(inputVideoService);
			wait(AspectRatioSuite.WAIT_TO_TUNE);
			status =true ;
		} 
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][execute()] Exception Caught: IllegalArgumentException ");
		} 
		catch (ServiceNotFoundException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][execute()] Exception Caught: ServiceNotFoundException ");
		} 
		catch (InvalidLocatorException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][execute()] Exception Caught: InvalidLocatorException ");
		} 
		catch (StreamException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][execute()] Exception Caught: StreamException ");
		}
		catch (InterruptedException e) 
		{
			TestLog.debug(" [AspectRatioTestCase14][execute()] Exception Caught: InterruptedException ");
		}
		return status;
	}

	public void unInit() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase14] [unInit()]");
		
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
				TestLog.debug(" [AspectRatioTestCase14][init()] VideoOutputGroup Type is neither SD nor HD ");
				return false;
			}
			else if (videoOuputGroups[i].getGroupType() == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD)
			{
				videoOuputGroup = videoOuputGroups[i];
			}
		}
		if(videoOuputGroup == null)
		{
			TestLog.debug(" [AspectRatioTestCase14][init()] Expected VideoOutputGroup Type is HD but was SD ");
			return false ;
		}
		return true;
	}
}
