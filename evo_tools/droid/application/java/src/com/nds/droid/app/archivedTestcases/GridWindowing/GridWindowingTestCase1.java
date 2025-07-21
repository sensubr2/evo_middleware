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
 *  Task/Module Name    :  GridWindowing
 *  File Name           :  GridWindowingTestCase1.java
 *  Author              :  sheenar
 *
 ******************************************************************************/

 /* send si query and check response - if response is OK or PENDING testcase is passed */

 package com.nds.droid.app.testcases.GridWindowing;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.si.SIQueryFilter;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.si.SIQueryRequest;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.EventFilter;
import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.si.SIQueryStatus;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.event.EventFilter;
import com.nds.core.ObjectNotCreatedException;
import com.nds.epg.appbase.EPGTime;
import java.util.NoSuchElementException;
import com.nds.epg.si.service.Service;
import com.nds.epg.servicequery.EnhancedServiceFilter;


public class GridWindowingTestCase1 extends TestCase {
   
	private SIQueryFilter siqueryfilter = null;
	private CompositeServiceFilter compositeservicefilter = null;
	private SIQueryRequest siqueryrequest = null;
	private EPGServiceListFilter epgservicelistfilter = null;
	private DVBEventFilter dvbeventfilter = null;	 	
	private static int serviceFilterMask = EnhancedServiceFilter.SVC_TYPE_ALL_MASK 
			& ~DVBServiceFilter.SVC_TYPE_MOSAIC_MASK
			& ~DVBServiceFilter.SVC_TYPE_NVOD_SHIFTED_MASK
			& ~DVBServiceFilter.SVC_TYPE_NVOD_REF_MASK
			& ~DVBServiceFilter.SVC_TYPE_PURE_INTERACTIVE_MASK
			& ~DVBServiceFilter.SVC_TYPE_DIGITAL_RADIO_MASK
			& ~DVBServiceFilter.SVC_TYPE_FM_RADIO_MASK;
 	private EPGServiceList epgservicelist = null;
	private ServiceListFactory servicelistfactory = null;
	private EventFilter eventfilter = null;
	SIQueryStatus siquerystatus = null;
	DVBEventImpl dvbevent = new DVBEventImpl();
	int start_time  =  calculateWindowStartTime();
	int window_duration = 5400;/*90mins * 60*/
	int window_start_index = 0;
	int window_end_index = 5;
	private TestCaseParam tcp = null;
		
	public int calculateWindowStartTime() {
		int windowStartTime = 0;
		int currentTime = EPGTime.getUTCCurrentTime();
		int minTime = EPGTime.getMinute(currentTime);
		if (minTime < 30) {
			windowStartTime = currentTime - (minTime * 60);
		} 
		else {
			windowStartTime = currentTime - ((minTime - 30) * 60);
		}
		return windowStartTime;
		}
 	

	public boolean init(String sequenceId, TestCaseParam param) {
		tcp = param;
		boolean status = true;
		
		ServiceSelector serviceSelector = new ServiceSelector();
		
		try {
		serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(tcp, "SERVICE1"));
		} catch (ServiceNotFoundException e) {
				TestLog.debug("ServiceNotFoundException");
				e.printStackTrace();
		}catch (InvalidLocatorException e) {
				TestLog.debug("InvalidLocatorException");
				e.printStackTrace();
		}catch (StreamException e) {
				TestLog.debug("StreamException");
				e.printStackTrace();
		}catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException");
				e.printStackTrace();
		}		

			  
		/* Wait to get Event list */
		TestLog.debug("Waiting started for 1 minute");
		stall(60000);
		TestLog.debug("Waiting over for 1 minute");
			  
		return status;
    }  
	
    public void execute() {
	
		TestLog.debug("Inside execute");
		try {	
			siqueryfilter = SIQueryFilter.getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
		  }
		try {
			compositeservicefilter = CompositeServiceFilter.getCompositeServiceFilter();
		}catch (FeatureNotSupportedException e) {
			TestLog.debug("FeatureNotSupportedException");
			e.printStackTrace();
		 }
		try {
			epgservicelistfilter = (EPGServiceListFilter)EPGServiceListFilter.getEPGServiceListFilter();
		} catch (FeatureNotSupportedException e) {
			TestLog.debug("FeatureNotSupportedException");
			e.printStackTrace();
		 }
		try {
			epgservicelistfilter.setDVBServiceTypeMask(serviceFilterMask);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		 }
			compositeservicefilter.add(epgservicelistfilter);
			dvbeventfilter	 = (DVBEventFilter)DVBEventFilter.getDVBEventFilter();
		try {		
			dvbeventfilter.setEventFilterStartTime(start_time); 
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		  }
		try {
			dvbeventfilter.setEventFilterDuration(window_duration); 
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		  }
		try {
			epgservicelist = ServiceListFactory.getInstance().getEPGServiceList(compositeservicefilter);
		} catch (ObjectNotCreatedException e) {
					TestLog.debug("ObjectNotCreatedException");
					e.printStackTrace();
		  }
		if(epgservicelist.size() < window_end_index)
			setResult(FAIL);
		else {
			siqueryfilter.setGridServiceList(epgservicelist, window_start_index, window_end_index);
			siqueryfilter.setGridEventFilter(dvbeventfilter);
			siqueryrequest = SIQueryRequest.getSIQueryRequest(siqueryfilter);	

			try {
				siquerystatus = SIManager.getInstance().sendSIQuery(siqueryrequest);
			} catch (DataNotAvailableException e) {
				TestLog.debug("DataNotAvailableException");
				e.printStackTrace();
			  }

			switch(siquerystatus.status) {		
				case SIQueryStatus.OK:
				{
					TestLog.debug("SIQueryStatus.OK");				
					setResult(PASS);
				}
				break;
				case SIQueryStatus.PENDING:
				{
					TestLog.debug("SIQueryStatus.pending");				
					setResult(PASS);
				}
				break;
				case SIQueryStatus.ERROR:
				{
					TestLog.debug("SIQueryStatus.ERROR");				
					setResult(FAIL);
				}
				break;
				default:
				{				
					TestLog.debug("some other error");
					setResult(FAIL);
				}	
				break;
			}/* end of switch */
		}/*end of else*/
	} /* end of execute() */

	public void unInit() {
		if(siqueryfilter != null)
			{
				siqueryfilter = null;
			}
		if(compositeservicefilter != null)
			{
				compositeservicefilter = null;
			}
		if(siqueryrequest != null)
			{
				siqueryrequest = null;
			}
		 if(epgservicelistfilter != null)
			{
				epgservicelistfilter = null;
			}
		if(dvbeventfilter != null)
			{
				dvbeventfilter = null;
			}
	 	if(epgservicelist != null)
			{
				epgservicelist = null;
			}
		if(servicelistfactory != null)
			{
				servicelistfactory = null;
			}
 		if(eventfilter != null)
			{
				eventfilter = null;
			}
 		if(siquerystatus != null)
			{
				siquerystatus = null;
			}	
		if(tcp != null)
			{
				tcp = null;
			}
			
   } 

}







