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
 *  File Name           	:  AspectRatioTestCase8.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AspectRatio;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.Port;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 * Get the ports connected to SD VideoOutputGroup and verify the same
 * TV type is SD.
 */
public class AspectRatioTestCase8 extends TestCase
{
	private VideoControl videoControl;
	
	private VideoOutputGroup[] videoOuputGroups;
	
	private VideoOutputGroup videoOuputGroup;

	private int flag;
	
	private int result;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.debug(" Entering [AspectRatioTestCase8] [init()]");
		
		try 
		{
			videoControl = SystemManager.getInstance().getVideoControl();
		} 
		catch (PersistentStoreException e) 
		{
			TestLog.debug(" [AspectRatioTestCase8][init()] Exception Caught: PersistentStoreException ");
			return false;
		}
		
		try 
		{
			videoOuputGroups = videoControl.getVideoOutputGroups();
		} 
		catch (ControlException e) 
		{
			TestLog.debug(" [AspectRatioTestCase8][init()] Exception Caught: ControlException ");
			return false;
		}
		
		return true;
	}
	
	public void execute() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase8] [execute()]");
		
		int groupType = 0;
		for (int i = 0; i < videoOuputGroups.length; i++)
		{
			groupType = videoOuputGroups[i].getGroupType();
			if(groupType == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD)
			{
				flag = 1;
				videoOuputGroup = videoOuputGroups[i];
				break;
			}
		}
		
		if(flag == 1)
		{
			Port[] portsConnected = videoOuputGroup.getPortsConnected();
			for (int i = 0; i < portsConnected.length; i++)
			{
				Port port = portsConnected[i];
				byte portType = port.getPortType();
				TestLog.info(" [AspectRatioTestCase8] [execute()] Port Type is " + portType);
				if(portType == Port.PORT_SD)
					result  = PASS;
				else
				{
					TestLog
							.debug(" [AspectRatioTestCase8] [execute()] Expected portType is "
									+ Port.PORT_SD
									+ " but was " + portType);
					result  = FAIL;
					break;
				}
			}
			setResult(result);
		}
		else
		{
			TestLog.debug(" [AspectRatioTestCase8] [execute()] Expected VideoOutput Group type is " + 
					VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD + " but was " + groupType);
			setResult(FAIL);
		}
	}

	public void unInit() 
	{
		TestLog.debug(" Entering [AspectRatioTestCase8] [unInit()]");
		
		videoControl = null ;
		videoOuputGroup = null ;
		for (int i = 0; i < videoOuputGroups.length; i++) 
		{
			videoOuputGroups[i] = null ;
		}
	}
}
