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
 *  File Name           	:  AspectRatioTestCase7.java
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
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 * Set preferred AspectRatio and DisplayFormat,tune to channel and go in StandBy mode and exit then verify the current parameters.
 * TV type is SD. 
 */
public class AspectRatioTestCase7 extends TestCase
{
	private VideoControl videoControl;
	
	protected VideoOutputGroup[] videoOuputGroups;
	
	protected VideoOutputGroup videoOuputGroup;
	
	private SystemManager systemManager;
	
	private TestCaseParam testCaseParam;
	
	private int inputVideoChannel;
	
	private int aspectRatio;

	private int displayFormat;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug(" Entering [AspectRatioTestCase7] [init()]");

		this.testCaseParam = param;
		
		try
		{
			inputVideoChannel = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIDEO_SERVICE");
			TestLog.debug(" [AspectRatioTestCase7] [init()] Input Video Channel is " + inputVideoChannel);
			
			aspectRatio = ParameterExtractor.getIntParamValue(testCaseParam, "ASPECT_RATIO");
			TestLog.debug(" [AspectRatioTestCase7] [init()] Preferred Aspect Ratio is " + AspectRatioSuite.getAspectRatioString(aspectRatio));
			
			displayFormat = ParameterExtractor.getIntParamValue(testCaseParam, "DISPLAY_FORMAT");
			TestLog.debug(" [AspectRatioTestCase7] [init()] Preferred Dispaly Format is " + AspectRatioSuite.getDisplayFormatString(displayFormat));
		}
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][init()] Exception Caught: IllegalArgumentException ");
			return false;
		}
		
		systemManager = SystemManager.getInstance();
		
		try 
		{
			videoControl = systemManager.getVideoControl();
		} 
		catch (PersistentStoreException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][init()] Exception Caught: PersistentStoreException ");
			return false;
		}
		
		try 
		{
			videoOuputGroups = videoControl.getVideoOutputGroups();
		} 
		catch (ControlException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][init()] Exception Caught: ControlException ");
			return false;
		}
		
		if(!getVideoOutputGroup())
		{
			return false;
		}
		
		TestLog
		.debug(" [AspectRatioTestCase7] [init()] Setting the Preferred AspectRatio:"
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
			TestLog.debug(" [AspectRatioTestCase7][init()] Exception Caught: IllegalArgumentException, Reason : " + e.getMessage());
			return false;
		}
		
		TestLog.debug(" [AspectRatioTestCase7] [init()] Applying the Preferred AspectRatio and DisplayFormat to MW ");
		try 
		{
			videoOuputGroup.applyPreferredAspectRatioDisplayFormat();
		} 
		catch (UnableToSetParameterException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][init()] Exception Caught: UnableToSetParameterException ");
			return false;
		}
		
		TestLog.debug(" [AspectRatioTestCase7] [init()] Persisting the Preferred AspectRatio and DisplayFormat to NVRAM ");
		try 
		{
			videoOuputGroup.commitSettings();
		} 
		catch (PersistentStoreException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][init()] Exception Caught: PersistentStoreException ");
			return false;
		}
		return true;
	}
	
	public void execute() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase7] [execute()]");
		
		TestLog.debug(" [AspectRatioTestCase7] [execute()] Tuning to Channel " + inputVideoChannel);
		try 
		{
			new ServiceSelector().tuneToChannel(inputVideoChannel);
			wait(AspectRatioSuite.WAIT_TO_TUNE);
		} 
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][execute()] Exception Caught: IllegalArgumentException ");
			setResult(FAIL);
		} 
		catch (ServiceNotFoundException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][execute()] Exception Caught: ServiceNotFoundException ");
			setResult(FAIL);
		} 
		catch (InvalidLocatorException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][execute()] Exception Caught: InvalidLocatorException ");
			setResult(FAIL);
		} 
		catch (StreamException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][execute()] Exception Caught: StreamException ");
			setResult(FAIL);
		}
		catch (InterruptedException e) 
		{
			TestLog.debug(" [AspectRatioTestCase7][execute()] Exception Caught: InterruptedException ");
			setResult(FAIL);
		}
		
		try
		{
			if(systemManager.getSTBOperatingMode()== SystemManager.OPERATING_MODE_NORMAL)
			{
				TestLog.debug(" [AspectRatioTestCase7][execute()] STB is in Normal Mode ");
				systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
				
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) 
				{
					TestLog.debug(" [AspectRatioTestCase7][execute()] STB is in Standby Mode ");
					systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
					
					if(systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL)
					{
						TestLog.debug(" [AspectRatioTestCase7][execute()] STB came back to Normal Mode ");
					}
					else
					{
						TestLog.debug(" [AspectRatioTestCase7][execute()] STB is not in Normal Mode ");
						setResult(FAIL);
					}
				}
				else
				{
					TestLog.debug(" [AspectRatioTestCase7][execute()] STB is not in Standby Mode ");
					setResult(FAIL);
				}
			}
			else
			{
				TestLog.debug(" [AspectRatioTestCase7][execute()] STB is not in Normal Mode ");
				setResult(FAIL);
			}
				
		} 
		catch (InvalidParameterException e)
		{
			TestLog.debug(" [AspectRatioTestCase7][execute()] Exception Caught: InvalidParameterException ");
			setResult(FAIL);
		} 
		catch (PersistentStoreException e)
		{
			TestLog.debug(" [AspectRatioTestCase7][execute()] Exception Caught: PersistentStoreException ");
			setResult(FAIL);
		}
		
		TestLog.debug(" [AspectRatioTestCase7] [execute()] Getting the Current AspectRatio and DisplayFormat ");
		
		int currentAspectRatio = 0;
		int currentDisplayFormat = 0;
		try
		{
			currentAspectRatio = videoOuputGroup.getCurrentAspectRatio();
			currentDisplayFormat = videoOuputGroup.getCurrentDisplayFormat();
		} 
		catch (Exception e)
		{
			TestLog.debug(" [AspectRatioTestCase7][execute()] Exception Caught: Exception ");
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
					.debug(" [AspectRatioTestCase7][execute()] Expected aspectRatio is "
							+ aspectRatio
							+ " but was "
							+ currentAspectRatio);
			TestLog
					.debug(" [AspectRatioTestCase7][execute()] Expected displayFormat is "
							+ displayFormat
							+ " but was " + currentDisplayFormat);
			setResult(FAIL);
		}
	}
	

	public void unInit() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase7] [unInit()]");
		
		videoControl = null ;
		videoOuputGroup = null ;
		for (int i = 0; i < videoOuputGroups.length; i++) 
		{
			videoOuputGroups[i] = null ;
		}
		systemManager = null;
	}

	protected boolean getVideoOutputGroup() 
	{
		for (int i = 0; i < videoOuputGroups.length; i++)
		{
			if(videoOuputGroups[i].getGroupType() != VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD && 
					videoOuputGroups[i].getGroupType() != VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD)
			{
				TestLog.debug(" [AspectRatioTestCase7][init()] VideoOutputGroup Type is neither SD nor HD ");
				return false;
			}
			else if (videoOuputGroups[i].getGroupType() == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD)
			{
				videoOuputGroup = videoOuputGroups[i];
			}
		}
		if(videoOuputGroup == null)
		{
			TestLog.debug(" [AspectRatioTestCase7][init()] Expected VideoOutputGroup Type is SD but was HD ");
			return false;
		}
		return true;
	}
}
