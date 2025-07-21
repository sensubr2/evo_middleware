package com.nds.droid.app.testcases.VCLMiniBannerSIData;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
/**
 * 
 * @author Surya Surampudi
 *
 */
public class SevenDaysEventsInVCLMBData extends TestCase implements GlobalSearchListener { 

		private String testcaseName = "SevenDaysEventsInVCLMBData";

		private int totalDuration = 7 * 86400;
		private GlobalSearchFilter gsFilter;
		private SortCriteria sortCriteria;
		private GlobalSearchManager gsManager;
		private GlobalSearchProvider gsProvider;
		private int gsResultCount;
		private ServiceFilter serviceFilter;
		private ServiceListFactory serviceListFactory;
		private CompositeServiceFilter compositeServiceFilter;
		private EPGServiceList epgServiceList;
		private ServiceLocator[] locator = new ServiceLocator[1];
		private Service service = null;

		private GlobalSearchResultList gsResultList;
		private SearchResultItem seResultItem;

		private boolean exceptionCaught = false;
		private boolean everyThingUninitialized = false;

		private boolean allEventsPresent = true;
		private  int queryStartTime;
		private int queryEndTime;
		
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(testcaseName + "init start");
		configureServiceLocator();

		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];
		originFilters[0] = ContentOriginFilter.getContentOriginFilter(SourceType.BROADCAST);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);

		gsFilter.setContentOriginFilters(originFilters);

		try {
			gsFilter.setLocators(locator);
		} catch (IllegalArgumentException e1) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", IllegalArgumentException is occured !!!!!" + e1.getMessage());
			e1.printStackTrace();
		} catch (InvalidLocatorException e1) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", InvalidLocatorException is occured !!!!!" + e1.getMessageId());
			e1.printStackTrace();
		}

		gsFilter.setSource(SourceType.BROADCAST);
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
		gsManager = GlobalSearchManager.getInstance();

		 queryStartTime = EPGTime.getUTCCurrentTime()  + ParameterExtractor.getIntParamValue(param, "STARTDAY");
		 queryEndTime = EPGTime.getUTCCurrentTime()  + ParameterExtractor.getIntParamValue(param, "ENDDAY");

		gsFilter.setStartTime(queryStartTime);
		gsFilter.setEndTime(queryEndTime);
		gsFilter.setMaxResults(255);
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);

		TestLog.debug(testcaseName + "init ends");

		return true;
	}
		// configuring locator to set in GSA query (gsfilter)

	private void configureServiceLocator() {

		TestLog.debug(testcaseName + "configureServiceLocator start");
		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter.getCompositeServiceFilter();

		try {
			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);
			epgServiceList = serviceListFactory.getEPGServiceList(compositeServiceFilter);

			TestLog.debug(
					testcaseName + ", configureServiceLocator" + ", EpgServiceList size = " + epgServiceList.size());

			service = (Service) epgServiceList.get(0);
			locator[0] = service.getServiceLocator();
			TestLog.debug("service = " + service.getServiceName());

		} catch (InvalidParameterException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", IllegalArgumentException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", ObjectNotCreatedException is occured !!!!!" + e.getMessage());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", InvalidServiceException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug(testcaseName + "configureServiceLocator ends");
	}

	public void execute() {
		TestLog.debug(testcaseName + "execute start");
		try {
			gsProvider.startSearch();
		} catch (GlobalSearchException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", GlobalSearchException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		}
		stall(10000);
		TestLog.debug(testcaseName + "execute ends");
	}

	public void unInit() {
		TestLog.debug(testcaseName + "uninit start");
		cleanUpCode();
		TestLog.debug(testcaseName + " validation start " + " exceptionCaught = " + exceptionCaught  + " everyThingUninitialized = " + everyThingUninitialized + " eventGot = "
				+ allEventsPresent);
		if (!exceptionCaught && everyThingUninitialized && allEventsPresent) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		TestLog.debug(testcaseName + "uninit ends");
	}

	private void cleanUpCode() {

		if (gsManager != null) {
			try {
				if (gsFilter != null) {
					gsFilter = null;
				}
				if (gsProvider != null) {
					TestLog.debug(testcaseName + " gsprovider destroy start ");
					gsProvider.dispose();
					TestLog.debug(testcaseName + " gsprovider destroy successful ");
				}
				if (seResultItem != null) {
					seResultItem = null;
				}
				if (compositeServiceFilter != null) {
					compositeServiceFilter = null;
				}
				if (locator != null) {
					locator = null;
				}
				if (serviceFilter != null) {
					serviceFilter = null;
				}
				if (epgServiceList != null) {
					epgServiceList.destroy();
					epgServiceList = null;
				}
				everyThingUninitialized = true;
			} catch (GlobalSearchException e) {
				exceptionCaught = true;
				TestLog.info(testcaseName + " GlobalSearchException : while dispose " + e.getMessageId() + " message "
						+ e.getMessage());
				e.printStackTrace();
			}
		}

	}
		
	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(testcaseName + "onGlobalSearchStart start status: " + status);

		if (status == SearchStatus.COMPLETED) {
			try {
				gsResultCount = globalSearchProvider.getResultCount();
				TestLog.info(
						testcaseName + "onGlobalSearchStart: globalSearchProvider, gsResuntCount: " + gsResultCount);
				gsResultList = globalSearchProvider.getSearchResultList();
				TestLog.debug(testcaseName + " gs result size = " + gsResultList.size());
				Event event = null;

				if ((gsResultList != null) && (gsResultList.size() > 0)) {
					boolean isValidEvent = true;
					int nextEventStartTime = 0;
					boolean isFirstEvent = true;
					for (int i = 0; i < gsResultList.size(); i++) {
						event = (Event)((SearchResultItem) gsResultList.elementAt(i)).getContent();
						boolean isEventValid = isEventWithInBoundaryRange(event);
						TestLog.debug(testcaseName + " isEventValid = " + isEventValid);
						if (isEventValid) {
							if (isFirstEvent) {
								isFirstEvent = false;
							} else if (event != null && nextEventStartTime != event.getEventStartTime()) {
								isValidEvent = false;
								TestLog.debug(testcaseName + "event = " + event + " current event start time is = "
										+ event.getEventStartTime() + "  not matched with  previous event end time "
										+ nextEventStartTime);
								break;
							}
							if (event != null) {
								TestLog.debug(testcaseName + "event = " + event);
								nextEventStartTime = event.getEventStartTime() + event.getEventDuration() / 1000;
								TestLog.debug(testcaseName + " event name = " + event.getEventName());
								TestLog.debug(testcaseName + " event duration  = " + event.getEventDuration());
							}
						} else {
							TestLog.debug(testcaseName + " Event boundary is not valid" + isValidEvent);
							isValidEvent = false;
							break;
						}
					}
					if (!isValidEvent) {
						allEventsPresent = false;
				}
				} else {
					TestLog.info(testcaseName + "onGlobalSearchStart: globalSearchProvider, ZERO result count = "
							+ gsResultCount);
				}

			} catch (GlobalSearchException e) {
				exceptionCaught = true;
				TestLog.info(testcaseName + "onGlobalSearchStart: GlobalSearchException : while getResultCount "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				exceptionCaught = true;
				TestLog.info(testcaseName + "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
						+ e.getMessage());
			} 
			if (gsProvider != null) {
				try {
					gsProvider.stopSearch();
					TestLog.debug(testcaseName + " gsprovider stop search completed");
					gsProvider.dispose();
					TestLog.debug(testcaseName + " gsprovider dispose search completed");
					gsProvider = null;
				} catch (GlobalSearchException e) {
					exceptionCaught = true;
					TestLog.info(testcaseName + "onGlobalSearchStart: GlobalSearchException : while dispose "
							+ e.getMessageId());
					e.printStackTrace();
				}
			}
		}
		TestLog.info(testcaseName + "onGlobalSearchStart end");
	}

		public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, int status) {
			TestLog.debug(testcaseName + " onGlobalSearchClose : callback");
		}

		public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) {

			TestLog.debug(testcaseName + " onGlobalSearchRetrieval : callback");
		}

		public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider, int status) {
			TestLog.debug(testcaseName + " onGlobalSearchStop : callback");
		}

		public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider, int status) {
			TestLog.debug(testcaseName + " onGlobalSearchError : callback");
		}

		public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status) {
			TestLog.debug(testcaseName + " onGlobalSearchExpand : callback");

		}
		
		private boolean isEventWithInBoundaryRange(Event event) {
			return GlobalSearchQueryUtil.isValidEvent(event, queryStartTime, queryEndTime);
		}
		
	}
