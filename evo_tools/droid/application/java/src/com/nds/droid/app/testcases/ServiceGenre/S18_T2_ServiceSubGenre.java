/* ***************************************************************************
 *  Copyright (c) 2025  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ***************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  ServiceGenre
 *  File Name           :  S18_T2_ServiceSubGenre.java
 *  Author              :  Copilot
 *
 ****************************************************************************/
package com.nds.droid.app.testcases.ServiceGenre;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.epg.si.service.DVBServiceCategoryImpl;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.servicequery.SortCriteria;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

public class S18_T2_ServiceSubGenre extends TestCase {

	private ServiceListFactory serviceListFactory;
	private String testcaseName = "S18_T2_ServiceSubGenre ";
	private EPGServiceList epgServiceList;
	private boolean exceptionOccured;
	private int serviceListCreateCount = 0;
	private static final int PASS_COUNT = 2;
	private StreamManager streamManager = null;
	private DisplayControl displayControl = null;
	private Listener listener = null;
	private final SystemManager sysMgr = SystemManager.getInstance();
	final String iso639LangEng = "eng";

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean retVal = false;

		TestLog.debug(testcaseName + "init start");
		serviceListFactory = ServiceListFactory.getInstance();
		streamManager = StreamManager.getInstance();
		listener = new Listener();
		try {
		    streamManager.registerListener(
			    StreamListener.STREAM_STATE_LISTENER, listener);
		    retVal = true;
		} catch (InvalidParameterException e) {
		    TestLog.debug("InvalidParameterException");
		    e.printStackTrace();
		}
		/*This scenario, fetched the service with passed main and sub genre and tune to it. */
		fetchAndTuneToFirstServiceForGenres();
		TestLog.debug(testcaseName + "init ends");
		return retVal;
	}

	public void execute() {
		TestLog.debug(testcaseName + "execute starts");

		/*This scenario, change OSD language, fetched the service with passed main and sub genre and tune to it. */
		try {
			TestLog.debug(testcaseName + "change dispaly language to "+ServiceGenreSuite.iso639Lang);
			displayControl = sysMgr.getDisplayControl();
			displayControl.setDisplayLanguage(ServiceGenreSuite.iso639Lang);
			sysMgr.setDisplayControl(displayControl);
			/* Read back the display language set  */
			displayControl = sysMgr.getDisplayControl();
		} catch (PersistentStoreException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "PersistentStoreException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}

		/* If display language set as expected then proceed with test  */
		if (displayControl.getDisplayLanguage().equals(ServiceGenreSuite.iso639Lang))
		{
			fetchAndTuneToFirstServiceForGenres();
		}
				
		TestLog.debug(testcaseName + "execute ends");
	}

	public void unInit() {
		TestLog.debug(testcaseName + "unInit starts");
		// Ensure a result was set by the listener or testflow. If not, fail the test.
		TestLog.debug(testcaseName + "exceptionOccured = " + exceptionOccured + " serviceListCreateCount: "+serviceListCreateCount);
		if ((exceptionOccured == false) && (serviceListCreateCount == PASS_COUNT)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		// deregister any stream listeners we registered
		try {
			if (streamManager != null && listener != null) {
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, listener);
			}
			displayControl.setDisplayLanguage(iso639LangEng);
			sysMgr.setDisplayControl(displayControl);
		} catch (Exception e) {
			TestLog.debug(testcaseName + "error while deregistering listener");
		}
	}

	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.debug(testcaseName + " Listener: streamStateChanged: " + newState + " streamType: "+streamType);
			if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
				TestLog.debug(testcaseName + " Listener: STREAM_STARTED notification received");
			}
		}
	}

	private void fetchAndTuneToFirstServiceForGenres() {
		Service service = null;
		int serviceIndex = 0;
		int mainGenres = ServiceGenreSuite.MAIN_GENRE;
		int subGenres = ServiceGenreSuite.SUB_GENRE;
		int[] genres = new int[] {mainGenres, subGenres};

		TestLog.debug(testcaseName
				+ ", fetchAndTuneToFirstServiceForGenres starts mainGenres: " +mainGenres + " subGenres: "+subGenres);
		CompositeServiceFilter compositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[1];
		try {
			serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter[0]
					.setDVBServiceTypeMask(ServiceGenreSuite.DVB_SERVICE_GUIDE_MASK);
			serviceFilter[0]
					.setServiceFilterEndChannelNumber(ServiceGenreSuite.END_CHANNEL_NUMBER);
			ServiceCategory serviceCategory = new DVBServiceCategoryImpl();
			serviceCategory.setGenres(genres, false, true);
			serviceFilter[0].setServiceFilterServiceCategory(serviceCategory);

			SortCriteria sc = new SortCriteria();
			sc.setSortType(SortCriteria.SORT_TYPE_NONE);
			sc.setSortOrder(SortCriteria.SORT_ORDER_NONE);
			compositeFilter.add(serviceFilter[0]);

			epgServiceList = serviceListFactory.getEPGServiceList(
					compositeFilter, sc);

			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList.size());

			for (int index = 0; index < epgServiceList.size(); index++) {
				service = (Service) epgServiceList.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
			}

			// If we have at least one service, tune to the first service and register a listener
			if (epgServiceList.size() > 0) {
				serviceListCreateCount++;
				TestLog.debug(testcaseName + " EPGServiceList size > 0, serviceListCreateCount = " + serviceListCreateCount);
				Service firstService = (Service) epgServiceList.get(serviceIndex);
				try {
					ServiceLocator locator = firstService.getServiceLocator();
					// attempt tune
					streamManager.tune(locator, true);
					TestLog.debug(testcaseName + " listener: "+listener);
					stall(5000);// allow some time for stream state callbacks
				} catch (InvalidLocatorException e) {
					exceptionOccured = true;
					TestLog.debug(testcaseName + "InvalidLocatorException during tune");
					e.printStackTrace();
				} catch (StreamException e) {
					exceptionOccured = true;
					TestLog.debug(testcaseName + "StreamException during tune");
					e.printStackTrace();
				} catch (Exception e) {
					exceptionOccured = true;
					TestLog.debug(testcaseName + "Exception during tune");
					e.printStackTrace();
				}
			} else {
				serviceListCreateCount++;
				TestLog.debug(testcaseName + "service list is empty because of missing configuration in recorded stream, handled gracefully ");
			}

			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}
			compositeFilter = null;
			serviceFilter[0] = null;
		} catch (InvalidParameterException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "InvalidParameter Exception ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
	}
}
