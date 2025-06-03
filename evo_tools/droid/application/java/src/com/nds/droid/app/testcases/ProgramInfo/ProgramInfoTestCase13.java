/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Programinfo TestCase
 *  File Name           :  TestCase13.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.InvalidServiceException;

/* Gets the info about whether event has multiple language support or not*/
/* Note : MultiLanguage support is available for the service , even in epg we are 
 * checking multi language support for the service and not for the event. 
 * So this scenario is invalid and hence disabled in MasterConfig. */
public class ProgramInfoTestCase13 extends TestCase 
{
	private DVBEventList eventList = null ;
	private DVBServiceList serviceList;
	private DVBService service;
	private int flag;
	
	public boolean init(String SequenceId, TestCaseParam param) 
	{
		TestLog.debug("[ProgramInfoTestCase13] [init()] ");
		return true;
	}	
	
	public void execute() 
	{
		int result = FAIL;
		TestLog.debug("[ProgramInfoTestCase13] [execute()] ");	
		
		serviceList = (DVBServiceList) new ServiceSelector().getServiceList();
		TestLog.debug("[ProgramInfoTestCase13] [execute()] DVB ServiceList Size = " + serviceList.size());
		if(serviceList.size()>0)
		{
			serviceIteration : 
			for (int i = 0; i < serviceList.size(); i++) 
			{
				service = (DVBService) serviceList.elementAt(i);
				try 
				{
					eventList = (DVBEventList) service.getServiceEventList((DVBEventFilter)DVBEventFilter.getDVBEventFilter());
					TestLog.debug("[ProgramInfoTestCase13] [execute()] EventList Size for service "+ service.getServiceChannelNumber() + " = " + eventList.size());
					
					if(eventList.size()>0 )
					{
						for(int index = 0;index < eventList.size();index++)
						{				
							DVBEvent event = (DVBEvent) eventList.elementAt(index);
							if(event.isEventSupportsMultiLang())
							{
								flag = 1;
								result = PASS;
								break serviceIteration;
							}
						}				
					}	
				} 
				catch (InvalidServiceException e) 
				{
					TestLog.debug("[ProgramInfoTestCase13] [execute()] InvalidServiceException");
				} 
				catch (InvalidEventFilterException e) 
				{
					TestLog.debug("[ProgramInfoTestCase13] [execute()] InvalidEventFilterException");
				}
			}
			if(flag == 0)
				TestLog.debug("[ProgramInfoTestCase13] [execute()] Either EventList is empty or none of the events are supporting multiLanguage");
		}
		else
			TestLog.debug("[ProgramInfoTestCase13] [execute()] ServiceList is Empty!!!");
		setResult(result);
	}
	
	public void unInit()
	{	
		TestLog.debug("[ProgramInfoTestCase13] [unInit()] ");
		eventList = null ;
		serviceList= null ;
		service= null ;		
	}	
}

