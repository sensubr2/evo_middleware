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
 *  Task/Module Name    :  Programinfo18 TestCase
 *  File Name           :  TestCase20.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.app.helper.DVBEventInfo;
import com.nds.epg.search.SearchException;
import com.nds.epg.si.event.EventList;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.core.FeatureNotSupportedException;

/* Gets the collapsed event list and validates it */ 
public class ProgramInfoTestCase20 extends TestCase 
{
	private DVBEventInfo dvbEventList = null;
	private DVBEventList eventList = null ;
	private TestCaseParam tcp;
	private int totalNoEvent = 0;
	private String[] eventName = null ;
	private int[] eventInfo = null ;
	private String tempEventName = null ;
	public boolean init(String SequenceId, TestCaseParam param) 
	{
	    TestLog.debug("ProgramInfoTestCase20: init ");
	    this.tcp = param;
	    totalNoEvent  = ParameterExtractor.getIntParamValue(this.tcp, "TOTAL_NO_OF_EVENT");
	    TestLog.debug("totalNoEvent"+totalNoEvent);
	    new ServiceSelector();
	    eventName = new String[totalNoEvent];
	    eventInfo = new int[totalNoEvent];
	    tempEventName = new String();
	    for ( int index = 0 ; index < totalNoEvent ; index++)
	    {	
	    	tempEventName  = "EVENT_NAME_OF_INDEX_" + index;
	    	eventName[index] = ParameterExtractor.getStringParamValue(this.tcp, tempEventName);
	     }	    
		return true;
	}	
	public void execute() 
	{
		int result = FAIL;
		TestLog.debug("ProgramInfoTestCase20: execute ");	
		dvbEventList = new DVBEventInfo(this.tcp);			
		if(dvbEventList != null ){
			eventList = dvbEventList.getDVBEventList();
			TestLog.debug("eventList size"+eventList.size());
			TestLog.debug("ProgramInfoTestCase20: PASS ");
			if(null != eventList){
					if(!eventList.isEmpty()){
						result = (compareCollapsedEventList())?PASS:FAIL;
						TestLog.debug("result"+result);
					}else{
						result = PASS;
						TestLog.debug("result"+result);
					} 	
			}	
		}		
		setResult(result);
	}
	private boolean compareCollapsedEventList()
	{
		boolean retValue = false;
		boolean found = true;
		int count = 0;
		TestLog.debug("compareCollapsedEventList int totalNoEvent"+totalNoEvent);
		for(int index = 0; index < totalNoEvent && found; index++){
			found = false;
			for(int index1 = 0;index1 < eventList.size();index1++){				
				DVBEvent event = (DVBEvent) eventList.elementAt(index1);
				if( 0 == eventName[index].compareTo(event.getEventName())){
					try{
						EventList list = event.getCollapsedAZEventList();
						if(!list.isEmpty()){	
							count++;
							found = true;							
							TestLog.debug("count"+count);
							break;
						}
					}catch(SearchException e){
						TestLog.debug("SearchException ");		
					}catch(FeatureNotSupportedException e){
						TestLog.debug("FeatureNotSupportedException ");						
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
	public void unInit(){	
		dvbEventList = null;
		eventList = null;			
	}	
}

