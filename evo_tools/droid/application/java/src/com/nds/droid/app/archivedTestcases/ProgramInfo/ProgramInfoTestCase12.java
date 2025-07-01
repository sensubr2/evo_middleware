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
 *  File Name           :  TestCase12.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.app.helper.DVBEventInfo;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCaseParam;

/* TestCase12: Gets the info about whether event Blocked or not */ 
public class ProgramInfoTestCase12 extends TestCase 
{
	private DVBEventInfo dvbEventList = null;
	private DVBEventList eventList = null ;
	private TestCaseParam tcp;
	private int totalNoEvent = 0;
	private String[] eventName = null ;
	private int[] eventInfo = null ;
	private String tempEventName = null ;
	private String eventDVBInfo = null;
	public boolean init(String SequenceId, TestCaseParam param) 
	{
	    TestLog.debug("ProgramInfoTestCase12: init ");
	    this.tcp = param;
	    totalNoEvent  = ParameterExtractor.getIntParamValue(this.tcp, "TOTAL_NO_OF_EVENT");
	    TestLog.debug("totalNoEvent"+totalNoEvent);
	    eventName = new String[totalNoEvent];
	    eventInfo = new int[totalNoEvent];
	    tempEventName = new String();
	    eventDVBInfo  = new String(); 
	    for ( int index = 0 ; index < totalNoEvent ; index++)
	    {	
	    	tempEventName  = "EVENT_NAME_OF_INDEX_" + index;
	    	eventDVBInfo   = "IS_BLOCKED_EVENT_INDEX_" + index;
	    	eventName[index] = ParameterExtractor.getStringParamValue(this.tcp, tempEventName);
	    	eventInfo[index] = ParameterExtractor.getIntParamValue(this.tcp, eventDVBInfo);
	     }
	    return true;
	}	
	public void execute() 
	{
		int result = FAIL;
		TestLog.debug("ProgramInfoTestCase2: execute ");	
		dvbEventList = new DVBEventInfo(this.tcp);			
		if(dvbEventList != null ){
			eventList = dvbEventList.getDVBEventList();
			TestLog.debug("eventList size"+eventList.size());
			if(null != eventList){
					if(!eventList.isEmpty()){
						result = (isBlockedEvent())?PASS:FAIL;
						TestLog.debug("result"+result);
					}else{
						
						TestLog.info("ProgramInfoTestCase12: FAIL ");
						TestLog.info("ProgramInfoTestCase12: EventList Size is Zero");
					} 	
			}	
		}		
		setResult(result);
	}
	private boolean isBlockedEvent()
	{
		boolean retValue = false;
		int count = 0;
		boolean found = true;
		TestLog.debug("isBlockedEvent totalNoEvent"+totalNoEvent);
		for(int index = 0; index < totalNoEvent && found; index++){
			found = false;
			for(int index1 = 0;index1 < eventList.size();index1++){
				DVBEvent event = (DVBEvent) eventList.elementAt(index1);
				if( 0 == eventName[index].compareTo(event.getEventName())){
					if( eventInfo[index] == convertBoolToInt(event.isBlockedEvent())){	
						count++;
						found = true;
						TestLog.debug("Found:event.isBlockedEvent"+event.isBlockedEvent());
						TestLog.debug("count"+count);
						break;
					}					
				}				
			}			
		}
		if(count == (totalNoEvent)){
			retValue = true;
			TestLog.debug("count == totalNoEvent");			
		}
		TestLog.debug("compareEventName int");
		return retValue;
	}	
	public int convertBoolToInt(boolean val)
	{
		int ret = 0; 
		if ( val == true) ret = 1;
		return ret;
	}
	public void unInit(){	
		dvbEventList = null;
		eventList = null;			
	}	
}

