/* ***************************************************************************
 *  Created on May 15, 2025
 *  Copyright (c) 2025  : SYNAMEDIA Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SYNAMEDIA Core EPG Engine
 *  Task/Module Name    :  recording
 *  File Name           :  S4_T6_Seriesbooking.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.BookRecording;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.EventListHelper;

import com.nds.droid.app.helper.ServiceSelector;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;


/*TestCase Description - Check if specified non series event is not having a series flag */

public class S4_T6_Seriesbooking extends TestCase
{

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	boolean foundNonSeriesEvent = false;

	public boolean init(String id, TestCaseParam param)
	{

		this.tcp = param;
		TestLog.debug(" Inside init S4_T6_Seriesbooking... ");

		try
		{
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			/* non series event */
			indexOfService = serList.findService(BookRecordingSuite.pseudoNumberService2);
			service = (Service)serList.elementAt(indexOfService);
			TestLog.debug(" [S4_T6_Seriesbooking][init()] Service name = "
					+ service.getServiceName());

		}
		catch (ServiceNotFoundException e)
		{
			TestLog.debug(" [S4_T6_Seriesbooking][init()] Exception Caught:ServiceNotFoundException "
					+e.getMessage());
		}
		catch (InvalidServiceException e)
		{
			TestLog.debug(" [S4_T6_Seriesbooking][init()] Exception Caught:InvalidServiceException "
					+e.getMessage());
		}
		catch (InvalidParameterException e)
		{
			TestLog.debug(" [S4_T6_Seriesbooking][init()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		}
		catch (BookingException e)
		{
			TestLog.debug(" [S4_T6_Seriesbooking][init()] Exception Caught:BookingException "
					+e.getMessage());
		}
		return true;
	}

	public void execute()
	{

		int eventListSize = 0;
		Event event = null;
		int event_loop = 0;
		try
		{
			TestLog.debug(" [S4_T6_Seriesbooking][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter)DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
			DVBEventList eventList = (DVBEventList)service
					.getServiceEventList(eventFilter);

			eventListSize = eventList.size();
			TestLog.debug(" [S4_T6_Seriesbooking][execute()] Size of Event List is = "
							+ eventList.size());
			if (eventListSize == 0)
			{
				TestLog.debug(" [S4_T6_Seriesbooking][execute()] Eventlist empty, FAIL");
			}
			else
			{
				/*check each event - break out when 1st non-series event is found*/
				for (event_loop = 0; event_loop < eventListSize; event_loop++)
				{
					event = (Event)eventList.elementAt(event_loop);
					if (event.isSeriesEvent() == false)
					{
						foundNonSeriesEvent = true;
						TestLog.debug(" [BookRecordingTestCase22][execute()] Event is non-series, PASS");
						break;
					}
				}
			}
		}
		catch (InvalidParameterException e)
		{
			TestLog.debug(" [S4_T6_Seriesbooking][execute()] Exception Caught:InvalidParameterException "
					+e.getMessage());
		}
		catch (NoSuchElementException e)
		{
			TestLog.debug(" [S4_T6_Seriesbooking][execute()] Exception Caught:NoSuchElementException "
					+e.getMessage());
		}
		catch (InvalidEventFilterException e)
		{
			TestLog.debug(" [S4_T6_Seriesbooking][execute()] Exception Caught:InvalidEventFilterException "
					+e.getMessage());
		}
		catch (Exception e)
		{
			TestLog.debug(" [S4_T6_Seriesbooking][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}


	public void unInit()
	{
		TestLog.debug(" Inside uninit S4_T6_Seriesbooking... ");

		if(foundNonSeriesEvent == true){
			TestLog.debug(" [S4_T6_Seriesbooking][unInit] Found non series event. Testcase PASS ");
			setResult(PASS);
        }
		else{
			TestLog.debug(" [S4_T6_Seriesbooking][unInit] non series event not found. Testcase FAIL ");
			setResult(FAIL);
		}

		/* SR: objects are initialised back to null */
		tcp = null;
		serList = null;
		xtvEvent = null;
		recordHelper = null;

	}
}

