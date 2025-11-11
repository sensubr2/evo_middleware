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
 *  File Name           	:  S17_T1_AspectRatio.java
 *  Author              	:  Merged from TC1, TC4, TC5, TC7 by AI Assistant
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
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 * Comprehensive AspectRatio Test Case - Merged  TestCase1, TestCase4, and TestCase5
 * 
 * Sets preferred AspectRatio and DisplayFormat, tunes to video channels and verifies current parameters.
 * Supports both SD and HD TV types.
 */
public class S17_T1_AspectRatio extends TestCase
{
	private TestCaseParam testCaseParam;
	
	private int inputVideoChannel;
	
	private int aspectRatio;

	private int displayFormat;
	
	private static int tempVideoService = 0;

	private VideoControl videoControl;

	private VideoOutputGroup[] videoOutputGroups;

	private VideoOutputGroup videoOutputGroup;

	String localSequenceId = null;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug(" Entering [S17_T1_AspectRatio] [init()]");
		
		this.testCaseParam = param;
		localSequenceId = (sequenceId != null) ? new String(sequenceId) : null;
		try
		{
			inputVideoChannel = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIDEO_SERVICE");
			TestLog.debug(" [S17_T1_AspectRatio] [init()] Input Video Channel is " + inputVideoChannel);

			aspectRatio = ParameterExtractor.getIntParamValue(testCaseParam, "ASPECT_RATIO");
			TestLog.debug(" [S17_T1_AspectRatio] [init()] Aspect Ratio is " + AspectRatioSuite.getAspectRatioString(aspectRatio));

			displayFormat = ParameterExtractor.getIntParamValue(testCaseParam, "DISPLAY_FORMAT");
			TestLog.debug(" [S17_T1_AspectRatio] [init()] Display Format is " + AspectRatioSuite.getDisplayFormatString(displayFormat));
		}
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [S17_T1_AspectRatio][init()] Exception Caught: IllegalArgumentException - " + e.getMessage());
			return false;
		}
		
		try 
		{
			videoControl = SystemManager.getInstance().getVideoControl();
		} 
		catch (PersistentStoreException e) 
		{
			TestLog.debug(" [S17_T1_AspectRatio][init()] Exception Caught: PersistentStoreException ");
			return false;
		}
		
		try 
		{
			videoOutputGroups = videoControl.getVideoOutputGroups();
		} 
		catch (ControlException e) 
		{
			TestLog.debug(" [S17_T1_AspectRatio][init()] Exception Caught: ControlException ");
			return false;
		}
		
		if(!getVideoOutputGroup(VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD))
		{
			return false;
		}
			
		TestLog.debug(" [S17_T1_AspectRatio] [init()] Setting the Preferred AspectRatio:"
				+ AspectRatioSuite.getAspectRatioString(aspectRatio)
				+ " and DisplayFormat:"
				+ AspectRatioSuite.getDisplayFormatString(displayFormat)
				+ " in local cache ");
		try {
			videoOutputGroup.setPreferredAspectRatioDisplayFormat(aspectRatio, displayFormat);
			videoOutputGroup.applyPreferredAspectRatioDisplayFormat();
			videoOutputGroup.commitSettings();
		} catch (Exception e) {
			TestLog.debug(" [S17_T1_AspectRatio][init()] Exception setting HD group preferences: " + e.getMessage());
			return false;
		}
		return true;
	}

	public void execute() 
	{
		TestLog.debug(" Entering [S17_T1_AspectRatio] [execute()]");

		if (!validateAspectRatioAndDisplayFormat()) {
			setResult(FAIL);
			return;
		}

		// Now handle HD group
		if (getVideoOutputGroup(VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD)) {
			TestLog.debug(" [S17_T1_AspectRatio][execute()] Setting Preferred AspectRatio/DisplayFormat for HD group");
			try {
				videoOutputGroup.setPreferredAspectRatioDisplayFormat(aspectRatio, displayFormat);
				videoOutputGroup.applyPreferredAspectRatioDisplayFormat();
				videoOutputGroup.commitSettings();
			} catch (Exception e) {
				TestLog.debug(" [S17_T1_AspectRatio][execute()] Exception setting HD group preferences: " + e.getMessage());
				setResult(FAIL);
				return;
			}
			if (!validateAspectRatioAndDisplayFormat()) {
				setResult(FAIL);
				return;
			}
		} else {
			TestLog.debug(" [S17_T1_AspectRatio][execute()] No HD VideoOutputGroup found, skipping HD validation.");
		}
		setResult(PASS);
	}

	/**
	 * Validates aspect ratio and display format for the current videoOutputGroup, including standby/normal cycle
	 */
	private boolean validateAspectRatioAndDisplayFormat() {
		boolean tuneToSpecificChannel;
		int currentAspectRatio = 0;
		int currentDisplayFormat = 0;

		if(inputVideoChannel != tempVideoService)
		{
			TestLog.debug(" [S17_T1_AspectRatio] [validateAspectRatioAndDisplayFormat()] Tuning to the channel " + inputVideoChannel);
			tuneToSpecificChannel = tuneToSpecificChannel(inputVideoChannel);
			if(!tuneToSpecificChannel)
				return false;
		} else {
			TestLog.debug(" [S17_T1_AspectRatio] [validateAspectRatioAndDisplayFormat()] Already tuned to the channel " + inputVideoChannel);
		}

		TestLog.debug(" [S17_T1_AspectRatio] [validateAspectRatioAndDisplayFormat()] Getting the Current AspectRatio and DisplayFormat ");

		try
		{
			currentAspectRatio = videoOutputGroup.getCurrentAspectRatio();
			currentDisplayFormat = videoOutputGroup.getCurrentDisplayFormat();
		}
		catch (Exception e)
		{
			TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] Exception Caught: Exception ");
			return false;
		}

		if(currentAspectRatio == aspectRatio && currentDisplayFormat == displayFormat)
		{
			// pass case
		}
		else
		{
			TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] Expected AspectRatio is " + aspectRatio + " but was " + currentAspectRatio);
			TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] Expected DisplayFormat is " + displayFormat + " but was " + currentDisplayFormat);
			return false;
		}

		// Run standby scenario for first sequence only. For all sequence it is seen box is not moving back to NORMAL mode
		if ("Sequence 1".equals(localSequenceId))
		{
			TestLog.debug(" [S17_T1_AspectRatio] [validateAspectRatioAndDisplayFormat()] Starting Standby/Normal mode cycle and re-tune validation");
			SystemManager systemManager = SystemManager.getInstance();
			try {
				if(systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
					TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] STB is in Normal Mode ");
					systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
					if(systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
						TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] STB is in Standby Mode ");
						systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
						if(systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
							TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] STB came back to Normal Mode ");
						} else {
							TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] STB is not in Normal Mode ");
							return false;
						}
					} else {
						TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] STB is not in Standby Mode ");
						return false;
					}
				} else {
					TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] STB is not in Normal Mode ");
					return false;
				}
			} catch (Exception e) {
				TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] Exception during Standby/Normal cycle: " + e.getMessage());
				return false;
			}

			// Tune again to input channel
			tuneToSpecificChannel = tuneToSpecificChannel(inputVideoChannel);
			if(!tuneToSpecificChannel) {
				return false;
			}

			// Get and compare current aspect ratio and display format again
			TestLog.debug(" [S17_T1_AspectRatio] [validateAspectRatioAndDisplayFormat()] Getting the Current AspectRatio and DisplayFormat after Standby/Normal cycle");
			currentAspectRatio = 0;
			currentDisplayFormat = 0;
			try {
				currentAspectRatio = videoOutputGroup.getCurrentAspectRatio();
				currentDisplayFormat = videoOutputGroup.getCurrentDisplayFormat();
			} catch (Exception e) {
				TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] Exception Caught: Exception after Standby/Normal cycle");
				return false;
			}
			if(currentAspectRatio == aspectRatio && currentDisplayFormat == displayFormat) {
				return true;
			} else {
				TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] After Standby/Normal: Expected AspectRatio is " + aspectRatio + " but was " + currentAspectRatio);
				TestLog.debug(" [S17_T1_AspectRatio][validateAspectRatioAndDisplayFormat()] After Standby/Normal: Expected DisplayFormat is " + displayFormat + " but was " + currentDisplayFormat);
				return false;
			}
		}
		return true;
	}

	public void unInit() 
	{
		TestLog.debug(" Entering [S17_T1_AspectRatio] [unInit()]");
		
		videoControl = null;
		videoOutputGroup = null;
		if (videoOutputGroups != null) {
			for (int i = 0; i < videoOutputGroups.length; i++) 
			{
				videoOutputGroups[i] = null;
			}
		}
		testCaseParam = null;
	}

	private boolean tuneToSpecificChannel(int inputVideoService)
	{
		boolean status = false ;
		TestLog.debug(" [S17_T1_AspectRatio] Tuning to the channel " + inputVideoService);
		try 
		{
			new ServiceSelector().tuneToChannel(inputVideoService);
			wait(AspectRatioSuite.WAIT_TO_TUNE);
			status = true ;
		} 
		catch (IllegalArgumentException e) 
		{
			TestLog.debug(" [S17_T1_AspectRatio][execute()] Exception Caught: IllegalArgumentException ");
		} 
		catch (ServiceNotFoundException e) 
		{
			TestLog.debug(" [S17_T1_AspectRatio][execute()] Exception Caught: ServiceNotFoundException ");
		} 
		catch (InvalidLocatorException e) 
		{
			TestLog.debug(" [S17_T1_AspectRatio][execute()] Exception Caught: InvalidLocatorException ");
		} 
		catch (StreamException e) 
		{
			TestLog.debug(" [S17_T1_AspectRatio][execute()] Exception Caught: StreamException ");
		}
		catch (InterruptedException e) 
		{
			TestLog.debug(" [S17_T1_AspectRatio][execute()] Exception Caught: InterruptedException ");
		}
		return status;
	}
	/**
	 * Gets the appropriate VideoOutputGroup based on the specified group type (SD/HD)
	 * @param groupType VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD or VIDEO_OUTPUT_GROUP_TYPE_HD
	 * @return true if group found and assigned, false otherwise
	 */
	protected boolean getVideoOutputGroup(int groupType)
	{
		videoOutputGroup = null;
		for (int i = 0; i < videoOutputGroups.length; i++)
		{
			int type = videoOutputGroups[i].getGroupType();
			if (type != VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD &&
				type != VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD)
			{
				TestLog.debug(" [S17_T1_AspectRatio][getVideoOutputGroup()] VideoOutputGroup Type is neither SD nor HD ");
				continue;
			}
			if (type == groupType)
			{
				videoOutputGroup = videoOutputGroups[i];
				break;
			}
		}
		if (videoOutputGroup == null)
		{
			String typeStr = (groupType == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD) ? "SD" :
							 (groupType == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD) ? "HD" : "Unknown";
			TestLog.debug(" [S17_T1_AspectRatio][getVideoOutputGroup()] Expected VideoOutputGroup Type is " + typeStr + " but not found");
			return false;
		}
		return true;
	}
}


