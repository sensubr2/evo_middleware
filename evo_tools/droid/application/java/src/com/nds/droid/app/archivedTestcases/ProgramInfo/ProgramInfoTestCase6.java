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
 *  File Name           :  TestCase6.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.droid.app.helper.DVBEventInfo;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;

/* Gets the Event Rating from Event list and validate it */ 
public class ProgramInfoTestCase6 extends TestCase 
{
	private DVBEventInfo dvbEventInfo = null;
	private DVBEventList eventList = null ;
	
	public boolean init(String SequenceId, TestCaseParam param) 
	{
		TestLog.debug("ProgramInfoTestCase6: init ");
		dvbEventInfo = new DVBEventInfo();
		return true;
	}

	public void execute() {
		int result = FAIL;
		TestLog.debug("ProgramInfoTestCase6: execute ");
		eventList = dvbEventInfo.getFirstNonEmptyDVBEventList();
		if (null != eventList) 
		{
			result = (compareEventRating()) ? PASS : FAIL;
			TestLog.debug("result" + result);
		}
		else
			TestLog.debug("ProgramInfoTestCase6: EventList Size of all services are Zero");
		setResult(result);
	}
	
	private boolean compareEventRating()
	{
		boolean retValue = false;
		TestLog.debug("in compareEventRating");
		for(int index = 0;index < eventList.size();index++){				
			DVBEvent event = (DVBEvent) eventList.elementAt(index);
			if( null != event){
				if(event.getEventRating() >= 0){
					retValue = true;
				}	
				else
				{
					TestLog.debug("EventRating at index " + index + " is less than zero");
					return false;
				}
			}				
		}
		TestLog.debug("compareEventRating exit");
		return retValue;
	}	
	
	public void unInit(){	
		dvbEventInfo = null;
		eventList = null;			
	}	
}

