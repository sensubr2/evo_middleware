/**************************************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **************************************************************************************************
 *
 *  Project Name            : NDS  EPG Engine DROID
 *  Task/Module Name   		:  
 *  File Name               : XpushConvertEventWithXPUSHEventName.java 
 *  Author                  : Chandrababu K
 *
 **************************************************************************************************


/**
 * 
 */
package com.nds.droid.app.testcases.Astro5C;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.system.DiskPartitionType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * @author ChandrababuK
 *
 */
public class XpushConvertEventNonConncted extends TestCase {
	
	XTVManager xtvManager = null;
	EventList eventList = null;
	EventLocator eventLocator = null;
	boolean hasXPushEvent = false;
	int conflict = -2;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		TestLog.info("[XpushConvertEventNonConncted][init()] Inside init()");
		
		try {
			xtvManager = XTVManager.getInstance();
			
			XTVEventFilter xtvEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xtvEventFilter.setXTVFilterType(XTVFilterType.XPUSH_ALL);
			
			eventList = xtvManager.getXTVEventList(xtvEventFilter, XTVSortType.EVENT_NAME);
			
			if((eventList != null ) && (eventList.size()>0)){
				TestLog
					.info("[XpushConvertEventNonConncted][init()] EventList size is "+eventList.size());
				Event event = null;
				TestLog
						.info("[XpushConvertEventNonConncted][init()] EventList size is "+eventList.size());
				for(int index=0; index<eventList.size(); index++ ){
					
					event = (Event)eventList.elementAt(index);
					
					if(event != null){
						TestLog
								.info("[XpushConvertEventNonConncted][init()] Name : "+event.getEventName());
					
						TestLog
							.info("[XpushConvertEventNonConncted][init()] Got XPush at index  "+index);
						eventLocator = (EventLocator) eventList.getEventLocatorAt(index);
						//hasXPushEvent = true;
							
						
						
					} else{
						TestLog
							.info("[XpushConvertEventNonConncted][init()] Event is null");
					}
									
				}
				hasXPushEvent = true;
			} else{
				TestLog
				.info("[XpushConvertEventNonConncted][init()] Events are not found. Size is  "+eventList.size());
				hasXPushEvent = false;
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog
					.info("[XpushConvertEventNonConncted][init()] InvalidParameterException : "+e.getMessageId()+" "+e.getMessage());
			hasXPushEvent = false;
		} catch (BookingException e) {
			TestLog
					.info("[XpushConvertEventNonConncted][init()] BookingException : "+e.getMessageId()+" "+e.getMessage());
			hasXPushEvent = false;
		} 
		TestLog
				.info("[XpushConvertEventNonConncted][init()] Exit from init()");
		return hasXPushEvent;
	}
	
	public void execute() {
		TestLog
				.info("[XpushConvertEventNonConncted][execute()] Inside execute()");
		DiskEvent diskEvent = null;
		ResourceConflictManager resourceConflictManager = ResourceConflictManager.getInstance();
		
		if((eventList != null) && (eventList.size()>0)){
			TestLog
					.info("[XpushConvertEventNonConncted][execute()] Size : "+eventList.size());
			TestLog
					.info("[XpushConvertEventNonConncted][execute()] Get EventLocator");
			eventLocator = (EventLocator) eventList.getEventLocatorAt(0);
			TestLog
			.info("[XpushConvertEventNonConncted][execute()] eventLocator.type "+eventLocator.getType());
			try {
				TestLog
						.info("[XpushConvertEventNonConncted][execute()] Checking for conflict ");
				
				try {
					conflict = resourceConflictManager.getConflictIdentifier(eventLocator, ConflictType.DISK_SAVE,DiskPartitionType.USER);
				} catch (InvalidLocatorException e) {
					TestLog.info("[XpushConvertEventNonConncted][execute()] InvalidLocatorException :"+e.getMessageId()+"  "+e.getMessage());
				}
				
				TestLog
						.info("[XpushConvertEventNonConncted][execute()] Conflict Code : "+conflict);
				
				if(conflict > -1){
					
					//diskEvent = xtvManager.convertEvent(eventLocator,null,BookingType.CONTENT_DOWNLOAD);
					
				}
				
				
				
			} catch (ConflictException e) {
				TestLog
						.info("[XpushConvertEventNonConncted][execute()] ConflictException :"+e.getMessageId()+"  "+e.getMessage());
				try {
					diskEvent = xtvManager.convertEvent(eventLocator,null,BookingType.CONTENT_DOWNLOAD);
					if(diskEvent != null){
						if(diskEvent.getEventDiskPartionType() == DiskPartitionType.USER){
							TestLog
									.info("[XpushConvertEventNonConncted][execute()] I am in TestPass");
							setResult(PASS);
						} else {
							TestLog
								.info("[XpushConvertEventNonConncted][execute()] I am in TestFail");
							setResult(FAIL);
						}
					} else {
						TestLog
								.info("[XpushConvertEventNonConncted][execute()] Disk Event is null");
						setResult(FAIL);
					}
				} catch (BookingException e1) {
					TestLog.info("[XpushConvertEventNonConncted][execute()] BookingException :"+e.getMessageId()+"  "+e.getMessage());
					setResult(FAIL);
				} catch (IllegalArgumentException e1) {
					TestLog.info("[XpushConvertEventNonConncted][execute()] IllegalArgumentException :"+e1.getMessage());
				} catch (InvalidLocatorException e1) {
					TestLog.info("[XpushConvertEventNonConncted][execute()] IllegalArgumentException :"+e1.getMessageId()+"  "+e1.getMessage());
				}
				
			} catch (IllegalArgumentException e) {
					TestLog
							.info("[XpushConvertEventNonConncted][execute()] IllegalArgumentException :"+e.getMessage());
					setResult(FAIL);
			}
			
			
			
		} else {
			TestLog
					.info("[XpushConvertEventNonConncted][execute()] No Events in EventList");
		}
		
	TestLog
			.info("[XpushConvertEventNonConncted][execute()] Exit from execute()");	

	}
	

	public void unInit() {
		TestLog
				.info("[XpushConvertEventNonConncted][unInit()] Inside unInit()");
		xtvManager = null;
		eventList = null;
		eventLocator = null;
		TestLog
				.info("[XpushConvertEventNonConncted][unInit()] Exit from unInit()");
	}

}
