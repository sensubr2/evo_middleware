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
 *  Task/Module Name    :  recording
 *  File Name           :  BookRecordingTestCase22.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.BookRecording_DVRLite;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;

import com.nds.droid.app.helper.ServiceSelector;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;


/*TestCase Description - Check if specified series event is having a series flag */

public class BookRecordingTestCase22 extends TestCase
{

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;

	public boolean init(String id, TestCaseParam param)
	{
		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase22... ");
		try
		{
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service)serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase22][init()] Service name = "
					+ service.getServiceName());

		}
		catch (ServiceNotFoundException e)
		{
			TestLog
					.debug(" [BookRecordingTestCase22][init()] Exception Caught:ServiceNotFoundException ");
		}
		catch (InvalidServiceException e)
		{
			TestLog
					.debug(" [BookRecordingTestCase22][init()] Exception Caught:InvalidServiceException ");
		}
		catch (InvalidParameterException e)
		{
			TestLog
					.debug(" [BookRecordingTestCase22][init()] Exception Caught:InvalidParameterException ");
		}
		catch (BookingException e)
		{
			TestLog
					.debug(" [BookRecordingTestCase22][init()] Exception Caught:BookingException ");
		}
		return true;
	}

	public void execute()
	{
		int eventListSize = 0;
		Event event = null;
		int event_loop = 0;
		boolean foundSeriesEvent = false;

		try
		{
			TestLog.debug(" [BookRecordingTestCase22][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter)DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			/* Get 24 hours events to check for series flag */
			eventFilter.setEventFilterDuration(24 * 60 * 60);
			DVBEventList eventList = (DVBEventList)service
					.getServiceEventList(eventFilter);

			eventListSize = eventList.size();
			TestLog.debug(" [BookRecordingTestCase22][execute()] Size of Event List is = "
							+ eventList.size());
			if (eventListSize == 0)
			{
				TestLog.debug(" [BookRecordingTestCase22][execute()] Eventlist empty, FAIL");
				setResult(FAIL);
			}
			else
			{
				/*check each event - break out when 1st series event is found*/
				for (event_loop = 0; event_loop < eventListSize; event_loop++)
				{
					event = (Event)eventList.elementAt(event_loop);
					if (event.isSeriesEvent())
					{
						foundSeriesEvent = true;
						TestLog.debug(" [BookRecordingTestCase22][execute()] Event is series, PASS");
						setResult(PASS);
						break;
					}
					else
					{
						/*MISRA*/
					}
				}
				if (foundSeriesEvent == false)
				{
					TestLog.debug(" [BookRecordingTestCase22][execute()] No event is series type, FAIL");
					setResult(FAIL);
				}
				else
				{
					TestLog.debug(" [BookRecordingTestCase22][execute()] found series event");
				}
			}
		}
		catch (InvalidParameterException e)
		{
			TestLog
					.debug(" [BookRecordingTestCase22][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		}
		catch (NoSuchElementException e)
		{
			TestLog
					.debug(" [BookRecordingTestCase22][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		}
		catch (InvalidEventFilterException e)
		{
			TestLog
					.debug(" [BookRecordingTestCase22][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		}
		catch (Exception e)
		{
			TestLog.debug(" [BookRecordingTestCase22][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
		
	}


	public void unInit()
	{
		TestLog.debug(" Inside uninit BookRecordingTestCase22... ");

		try
		{
			recordHelper.deleteAllRecords();
		}
		catch (InvalidParameterException e)
		{
			TestLog
					.debug(" [BookRecordingTestCase22][unInit()] Exception Caught:InvalidParameterException ");
		}
		catch (BookingException e)
		{
			TestLog
					.debug(" [BookRecordingTestCase22][unInit()] Exception Caught:BookingException ");
		}
		
	}
}

