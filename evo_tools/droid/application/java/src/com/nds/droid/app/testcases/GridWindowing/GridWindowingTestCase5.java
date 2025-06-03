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
 *  File Name           :  GridWindowingTestCase5.java
 *  Author              :  sheenar
 *
 ******************************************************************************/

/*
Test Case Scenario 5 :
Do the SIQueryRequest object for the next set of services - 5 to 10 
*/
	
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
	import java.util.NoSuchElementException;
	import com.nds.epg.appbase.EPGTime;
	import com.nds.epg.si.SIQueryResponse;
	import com.nds.epg.si.SIQueryException;
	import com.nds.epg.si.event.GridSIQueryResponse;
	import com.nds.epg.si.event.GridSIData;
	import com.nds.epg.si.service.ServiceList;
	import com.nds.epg.si.SIQueryListener;
	import com.nds.epg.si.service.InvalidServiceException;
	import com.nds.epg.si.event.InvalidEventFilterException;
	import com.nds.epg.appbase.Iterator;
	import com.nds.epg.si.service.DVBService;
	import com.nds.epg.si.event.EventList;
	import com.nds.epg.appbase.InvalidLocatorException;
	import java.lang.IndexOutOfBoundsException;
	import com.nds.epg.si.event.EventNotFoundException;
	import com.nds.epg.si.event.Event;
	import com.nds.epg.si.event.DVBEvent;
	
	import com.nds.epg.si.event.EventFilter;
	import com.nds.epg.si.event.DVBEventList;
	import com.nds.epg.si.service.Service;
	import com.nds.epg.servicequery.EnhancedServiceFilter;
	import com.nds.core.util.List;

	
	public class GridWindowingTestCase5 extends TestCase implements SIQueryListener{   
	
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
		int start_time	=  calculateWindowStartTime();
		int window_duration = 5400;/* 90mins*60 */
		int window_start_index = 5;
		int window_end_index = 10;
		SIQueryResponse siqueryresponse = null;
		GridSIQueryResponse gridsiqueryresponse = null;
		GridSIData gridsidata = null;
		ServiceList servicelist = null;
		DVBService firstservice = null;
		DVBService secondservice = null;
		DVBService	thirdservice = null;
		DVBService	fourthservice = null;
		DVBService	fifthservice = null;
		int servicechannelnumber = 0;
		int servicenumberfromxml = 0;
		private TestCaseParam tcp = null;
		EventList eventlist = null;		
		int eventsize = 0;
				
		public void processGrid(SIQueryStatus SIquerystatus) {				
					GridSIQueryResponse resp = null;
					try {
						resp = (GridSIQueryResponse) SIManager.getInstance().getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
											SIquerystatus.queryHandle);
						} catch (SIQueryException e) {
							TestLog.debug("SIQueryException");
							e.printStackTrace();
						  } 
					
					try {
						gridsidata = resp.getGridData();
						} catch (DataNotAvailableException e) {
						TestLog.debug("DataNotAvailableException");
						e.printStackTrace();
						  }
					
					servicelist = gridsidata.getServiceList();					
					int size = servicelist.size();
					TestLog.debug("Print servicelist.size() = "+size);
					TestLog.debug("TestLog servicelist.size() = "+size);
					
					try {
						servicenumberfromxml = ParameterExtractor.getIntParamValue(tcp, "CHANNELNUMBER");
						TestLog.debug("Expected service = "+servicenumberfromxml);
					} catch (IllegalArgumentException e) {
					TestLog.debug("IllegalArgumentException");
					e.printStackTrace();
				  	}
					try {
							 firstservice = (DVBService) servicelist.elementAt(0);
							 secondservice = (DVBService) servicelist.elementAt(1);
						 	 thirdservice = (DVBService) servicelist.elementAt(2);
						 	 fourthservice = (DVBService) servicelist.elementAt(3);
						 	 fifthservice = (DVBService) servicelist.elementAt(4);
					} catch (NoSuchElementException e) {
							TestLog.debug("NoSuchElementException");
							e.printStackTrace();
					  }
	
							
					servicechannelnumber = firstservice.getServiceChannelNumber();
					TestLog.debug("firstservice.getServiceChannelNumber() = "+servicechannelnumber);
					TestLog.debug("secondservice.getServiceChannelNumber() = "+secondservice.getServiceChannelNumber());
					TestLog.debug("thirdservice.getServiceChannelNumber() = "+thirdservice.getServiceChannelNumber());
					TestLog.debug("fourthservice.getServiceChannelNumber() = "+fourthservice.getServiceChannelNumber());
					TestLog.debug("fifthservice.getServiceChannelNumber() = "+fifthservice.getServiceChannelNumber());
					try {
							TestLog.debug("firstservice.getServiceName() = "+firstservice.getServiceName());
					} catch (InvalidServiceException e) {
							TestLog.debug("InvalidServiceException");
							e.printStackTrace();
					  }
					TestLog.debug("firstservice.getServiceType() = "+firstservice.getServiceType());
							
					TestLog.debug("firstservice.getServiceLocator().getType()	=  "+firstservice.getServiceLocator().getType());
							
					/* get event info */
					try {
					eventlist = gridsidata.getServiceEventList(firstservice.getServiceLocator());
					} catch (InvalidLocatorException e) {
						TestLog.debug("InvalidLocatorException");
						e.printStackTrace();
					  }catch (DataNotAvailableException e) {
						TestLog.debug("DataNotAvailableException");
						e.printStackTrace();
					  }
					TestLog.debug("\nEventlist recieved");
	
					eventsize = eventlist.size();
					int event_loop = 0;
					TestLog.debug("\neventsize = "+eventsize);
					for (event_loop = 0; event_loop < eventsize; event_loop++) {
								DVBEvent event = (DVBEvent) eventlist.elementAt(event_loop);
								if (event == null) {
									TestLog.debug("\nevent "+event_loop+" = null ");
									continue;
								}
								
					
					try {
						TestLog.debug("\nevent.getSerivce().getServiceName() = "+event.getSerivce().getServiceName());
					} catch (InvalidServiceException e) {
						TestLog.debug("InvalidServiceException");
						e.printStackTrace();
					  }
					TestLog.debug("\nevent.getEventName())  =  "+event.getEventName());
					TestLog.debug("\nevent.getEventStartTime()  =	"+event.getEventStartTime());
					TestLog.debug("\nevent.getEventDuration()	=  "+event.getEventDuration());
					TestLog.debug("\nevent.getEventType()	=  "+event.getEventType());
						} /* end of for loop */
					
					if(servicechannelnumber == servicenumberfromxml) {
						TestLog.debug("Pass");
						setResult(PASS);
					}
					else {
						TestLog.debug("Fail because Service channel number different");
						setResult(FAIL);
					} 
	
					
							
						 
		}
	
		public void notifySIQueryResponseAvailable(SIQueryStatus SIquerystatus) {
			
			SIManager.getInstance().deRegisterSIQueryListener(this);		
			TestLog.debug("notifySIQueryResponseAvailable()");
			TestLog.debug("SIquerystatus before if = "+SIquerystatus.status);
			if (SIquerystatus.status == SIQueryStatus.OK)
				processGrid(SIquerystatus); 
			} /* end of notifySIQueryResponseAvailable */
	
		
	
		public int calculateWindowStartTime() {
			int windowStartTime = 0;
			int currentTime = EPGTime.getUTCCurrentTime();
			int minTime = EPGTime.getMinute(currentTime);
			if (minTime < 30) {
			windowStartTime = currentTime - (minTime * 60);
			} else {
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
		
	
			TestLog.debug("Inside execute GridWindowingTestCase5");
	
			try {	
		
					siqueryfilter = SIQueryFilter.getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);
				} catch (IllegalArgumentException e) {
					TestLog.debug("IllegalArgumentException");
					e.printStackTrace();
				  }
			try {
					compositeservicefilter = CompositeServiceFilter.getCompositeServiceFilter();
			} catch (FeatureNotSupportedException e) {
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
					dvbeventfilter.setEventFilterDuration(window_duration - 60); /*window duration - 1 minute*/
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
			
			TestLog.debug("\nepgservicelist.size() = "+epgservicelist.size());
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
				switch(siquerystatus.status)
				{		
					case SIQueryStatus.OK:
						{
							TestLog.debug("SIQueryStatus.OK");
							processGrid(siquerystatus);						
						
						}
					break;
					case SIQueryStatus.PENDING:
						{
						SIManager.getInstance().registerSIQueryListener(this);
						TestLog.debug("SIQueryStatus.pending");
						stall(10000);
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
				} /* end of switch */		
			}/* end of else */				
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
			if(siqueryresponse!= null)
				{
					siqueryresponse = null;
				}
			if(gridsiqueryresponse!= null)
				{
					gridsiqueryresponse = null;
				}
			if(gridsidata!= null)
				{
					gridsidata = null;
				}
			if(servicelist!= null)
				{
					servicelist = null;
				}
			if(firstservice!= null)
				{
					firstservice = null;
				}
			if(secondservice!= null)
				{
					secondservice = null;
				}
			if(thirdservice!= null)
				{
					thirdservice = null;
				}
			if(fourthservice!= null)
				{
					fourthservice = null;
				}
			if(fifthservice!= null)
				{
					fifthservice = null;
				}
			if(eventlist!= null)
				{
					eventlist = null;
				}	
			
		} 
	
	}
	
	
	
	
	
	
	







