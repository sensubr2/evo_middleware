/* ***************************************************************************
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
 *  Task/Module Name    :  DVBEventInfo 
 *  File Name           :  DVBEventInfo.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.helper;

import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceLocator;

public class DVBEventInfo{
	/* Currently tuned service in browse service list */
	private DVBService dvbService = null;
	private ServiceLocator serviceLoc = null;
	private DVBEventList eventList = null;		
	private int serviceNumber = 0;
	
	public DVBEventInfo(TestCaseParam param){
		serviceNumber = ParameterExtractor.getIntParamValue(param, "CHANNEL_NUMBER");
	}

	/**
	 * Constructor to create DVBEventInfo object with service number
	 * @param ChannelNumber
	 */
	public DVBEventInfo(int ChannelNumber){
		serviceNumber = ChannelNumber;
	}
	
	public DVBEventInfo()
	{
		
	}
	public DVBEventList getDVBEventList()
	{		
		try {
			serviceLoc = SIManager.getInstance().getServiceLocator(serviceNumber);
			dvbService = (DVBService) SIManager.getInstance().getService(serviceLoc);			
			/* Generate the DVB event list from given service number*/		
			DVBEventFilter dvbEventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
			dvbEventFilter.setEventFilterMaxEvent(1);			//get only one event
			eventList = (DVBEventList)dvbService.getServiceEventList(dvbEventFilter);
			
		}catch (InvalidParameterException e1){
			TestLog.debug("InvalidParameterException occured");
			e1.printStackTrace();
		}catch (InvalidLocatorException e){
			TestLog.debug("InvalidLocatorException occured");
			e.printStackTrace();
		}catch (InvalidServiceException e) {
			TestLog.debug("InvalidServiceException occured");
			e.printStackTrace();
		}catch (InvalidEventFilterException e) {
			TestLog.debug("InvalidEventFilterException occured");
			e.printStackTrace();		
		}catch(Exception e){
			TestLog.debug("Exception occured");
			e.printStackTrace();
		}		
		return eventList;	
	}	
	
	public DVBEventList getFirstNonEmptyDVBEventList()
	{
		DVBServiceList serviceList = (DVBServiceList) new ServiceSelector().getServiceList();
		TestLog.debug("DVB ServiceList Size = " + serviceList.size());
		if(serviceList.size()>0)
		{
			for (int i = 0; i < serviceList.size(); i++) 
			{
				DVBService service = (DVBService) serviceList.elementAt(i);
				try 
				{
					DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
					DVBEventList eventList = (DVBEventList) service.getServiceEventList(eventFilter);
					TestLog.debug("EventList Size for service "+ service.getServiceChannelNumber() + " = " + eventList.size());
					
					if(eventList.size()>0 )
					{
						return eventList;				
					}	
				} 
				catch (InvalidServiceException e) 
				{
					TestLog.debug("InvalidServiceException");
				} 
				catch (InvalidEventFilterException e) 
				{
					TestLog.debug("InvalidEventFilterException");
				} 
			}
		}
		else
		{
			TestLog.debug(" ServiceList is Empty!!!");
		}
		return null;
	}
}
