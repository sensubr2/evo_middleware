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
 *  File Name           :  TestCase5.java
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

/* Test Case Description: Gets the content of event from EventList */
public class ProgramInfoTestCase5 extends TestCase 
{
	private static final int EVENT_CONTENTINFO_MAX = 15;
	private static final int EVENT_CONTENTINFO_MIN = 0;
	private DVBEventInfo dvbEventInfo = null;
	private DVBEventList eventList = null ;
	
	public boolean init(String SequenceId, TestCaseParam param) 
	{
		TestLog.debug("ProgramInfoTestCase5: init ");
		dvbEventInfo = new DVBEventInfo();
		return true;
	}

	public void execute() {
		int result = FAIL;
		TestLog.debug("ProgramInfoTestCase5: execute ");
		eventList = dvbEventInfo.getFirstNonEmptyDVBEventList();
		if (null != eventList) 
		{
			result = (compareEventContent()) ? PASS : FAIL;
			TestLog.debug("result" + result);
		}
		else
			TestLog.debug("ProgramInfoTestCase5: EventList Size of all services are Zero");
		setResult(result);
	}
	
	private boolean compareEventContent()
	{
		boolean retValue = false;
		TestLog.debug("in compareEventContent");
		for(int index = 0;index < eventList.size();index++)
		{
			DVBEvent event = (DVBEvent) eventList.elementAt(index);
			if( null != event){					
				if(event.getEventContent() >= EVENT_CONTENTINFO_MIN && event.getEventContent() <= EVENT_CONTENTINFO_MAX){
					retValue = true;
				}
				else
				{
					TestLog.debug("EventContent at index " + index
							+ " is not in the range "
							+ EVENT_CONTENTINFO_MIN + " to "
							+ EVENT_CONTENTINFO_MAX);
					return false;
				}
			}				
		}
		TestLog.debug("compareEventContent exit");
		return retValue;
	}	
	public void unInit(){	
		dvbEventInfo = null;
		eventList = null;			
	}	
}

