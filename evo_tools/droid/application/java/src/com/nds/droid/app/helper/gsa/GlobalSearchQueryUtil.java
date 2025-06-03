//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.droid.app.helper.gsa;

import java.util.Hashtable;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.util.Locator;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultGridItem;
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
 * Utility class for Global search query.
 * @author Subrata Saha
 *
 */
public class GlobalSearchQueryUtil {
	
	private static final String testClassName = "GlobalSearchQueryUtil";
	
	public static final int DELIVERY_TYPE_CHECK_NOT_REQUIRED = -1;

	/**
	 * Returns the service list object having service as key and locator as value in the hashtable.
	 * Note : It returns locator only for type LOCATOR_TYPE_DVB_REF_SERVICE or LOCATOR_TYPE_DVB_SERVICE.
	 *
	 * @param size
	 * @return
	 */
	public static Hashtable getEPGServiceList(int size) {
		TestLog.debug(testClassName + "getEPGServiceList start !!");
		return getEPGServiceList(size,DELIVERY_TYPE_CHECK_NOT_REQUIRED);
	}
	
	public static Hashtable getEPGServiceList(int listSize,int deliveryType) {
		TestLog
				.debug(testClassName
						+ "getEPGServiceList start !!");
		Hashtable serviceList = new Hashtable();
		int size = 0;
		EPGServiceList epgServiceList = getEpgServiceList();
		int serviceListSize = epgServiceList.size();
		boolean deliveryTypeSupported = true;

		if (serviceListSize != 0) {
			try {
				for (int serviceIdx = 0; serviceIdx < serviceListSize; serviceIdx++) {
					Service service = (Service) epgServiceList.get(serviceIdx);
					ServiceLocator serviceLocator = service.getServiceLocator();
					
					if(deliveryType != DELIVERY_TYPE_CHECK_NOT_REQUIRED){
						deliveryTypeSupported = (service.getAvailableDeliveryTypeMask() == deliveryType);
					}
					
					TestLog.debug(testClassName
							+ "getEPGServiceList deliveryTypeSupported ::"
							+ deliveryTypeSupported +" and the type is ::"+deliveryType);

					if (isDVBServiceLocator(serviceLocator) && deliveryTypeSupported ) {
						serviceList.put(service, serviceLocator);
						size++;
						
						if (size == listSize) {
							break;
						}
						
						TestLog.debug(testClassName
								+ "getEPGServiceList service being added ::"
								+ service.getServiceName());
					}
				}
			} catch (InvalidServiceException e) {
				TestLog.debug(testClassName
						+ ", getEPGServiceList"
						+ ", Exception is occured !!!!!" + e.getMessage());
			} finally {
			    if(epgServiceList != null){
					epgServiceList.destroy();
				}
			}
		}
		return serviceList;
	}
	/*Time beiging we added subtype as string. We need to Implement getABRSubType method in EpgEngine*/
	public static Hashtable getEPGServiceList(int listSize, int deliveryType, String subType) {
		TestLog
				.debug(testClassName
						+ "getEPGServiceList start !!");
		Hashtable serviceList = new Hashtable();
		int size = 0;
		EPGServiceList epgServiceList = getEpgServiceList();
		int serviceListSize = epgServiceList.size();
		boolean deliveryTypeSupported = true;

		if (serviceListSize != 0) {
			try {
				for (int serviceIdx = 0; serviceIdx < serviceListSize; serviceIdx++) {
					Service service = (Service) epgServiceList.get(serviceIdx);
					ServiceLocator serviceLocator = service.getServiceLocator();
					
					if(deliveryType != DELIVERY_TYPE_CHECK_NOT_REQUIRED){
						deliveryTypeSupported = (service.getAvailableDeliveryTypeMask() == deliveryType);
					}
					
					TestLog.debug(testClassName
							+ "getEPGServiceList deliveryTypeSupported ::"
							+ deliveryTypeSupported +" and the type is ::"+deliveryType);

					if (isDVBServiceLocator(serviceLocator) && deliveryTypeSupported && subType.equals(service.getServiceName())) {
						serviceList.put(service, serviceLocator);
						size++;
						
						if (size == listSize) {
							break;
						}
						
						TestLog.debug(testClassName
								+ "getEPGServiceList service being added ::"
								+ service.getServiceName());
					}
				}
			} catch (InvalidServiceException e) {
				TestLog.debug(testClassName
						+ ", getEPGServiceList"
						+ ", Exception is occured !!!!!" + e.getMessage());
			} finally {
			    if(epgServiceList != null){
					epgServiceList.destroy();
				}
			}
		}
		return serviceList;
	}
	
	public static boolean isValidEvent(Event event,int winStartTime,int winEndTime){
		boolean result = false;
		if(event != null){
			int eventStartTime = event.getEventStartTime();
			int eventEndTime = eventStartTime + event.getEventDuration()/1000;
			
			
			
			if(eventStartTime < winStartTime){
				eventStartTime = winStartTime;
			}
			
			if(eventEndTime > winEndTime){
				eventEndTime = winEndTime;
			}
			
			if (eventStartTime != eventEndTime && eventStartTime >= winStartTime
					&& eventEndTime <= winEndTime) {
				result = true;
			}
			
			TestLog.debug(testClassName + " isValidEvent event :: "
					+ event.getEventName() + " event startTime "
					+ eventStartTime + " event endTime :: " + eventEndTime
					+ " requested start time ::" + winStartTime
					+ " requested endTime ::" + winEndTime + " result ::"
					+ result);
		}
		return result;
	}

	private static EPGServiceList getEpgServiceList() {
		TestLog.info(testClassName + "getEpgServiceList, start");

		EPGServiceList epgServiceList = null;
		ServiceFilter serviceFilter = EPGServiceListFilter
				.getEPGServiceListFilter();
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();

		try {
			compositeServiceFilter.add(serviceFilter);

			epgServiceList = ServiceListFactory.getInstance()
					.getEPGServiceList(compositeServiceFilter);

			TestLog.info(testClassName
					+ "getEpgServiceList epgServiceList size = "
					+ epgServiceList.size());

		} catch (ObjectNotCreatedException e) {
			TestLog
					.info(testClassName
							+ "getEpgServiceList, ObjectNotCreatedException is occured !!!!! "
							+ e.getMessage());
		}

		TestLog.info(testClassName + "getEpgServiceList, end");
		return epgServiceList;
	}
	
	private static boolean isDVBServiceLocator(ServiceLocator serviceLocator) {
		return (serviceLocator.getType() == Locator.LOCATOR_TYPE_DVB_REF_SERVICE) || (serviceLocator
				.getType() == Locator.LOCATOR_TYPE_DVB_SERVICE);
	}
	
	public static boolean validateAllEvents(String testcaseName, GlobalSearchProvider globalSearchProvider, int queryStartTime, int queryEndTime) {
		boolean allEventsPresent = true;
		TestLog.info(testcaseName + "validateAllEvents: Search COMPLETED");
		try {
			int gsResultCount = globalSearchProvider.getResultCount();
			TestLog.info(testcaseName + "onGlobalSearchStart: globalSearchProvider, gsResuntCount: " + gsResultCount);
			GlobalSearchResultList gsResultList = globalSearchProvider.getSearchResultList();
			TestLog.debug(testcaseName + " gs result size = " + gsResultList.size());
			Event event = null;
			Service s1 = null;
			if ((gsResultList != null) && (gsResultList.size() > 0)) {

				boolean isValidEvent = true;
				int nextEventStartTime = 0;
				for (int i = 0; i < gsResultList.size(); i++) {

					SearchResultGridItem gsGridItem = (SearchResultGridItem) gsResultList.elementAt(i);
					if (gsGridItem != null) {
						// service is got
						s1 = gsGridItem.getGridItem();
						TestLog.debug(testcaseName + "service Name  = " + s1.getServiceName());
						// Event list is got
						ContentIterator contentIterator = gsGridItem.getGridItemContents();
						boolean isFirstEvent = true;
						while (contentIterator.hasNext()) {
							event = (Event) contentIterator.next();
							boolean isEventValid = isValidEvent(event, queryStartTime, queryEndTime);
							if (isEventValid) {
								if (isFirstEvent) {
									isFirstEvent = false;
								} else if (nextEventStartTime != event.getEventStartTime()) {
									isValidEvent = false;
									TestLog.debug(testcaseName + "event = " + event + " current event start time is = "
											+ event.getEventStartTime() + "  not matched with  previous event end time "
											+ nextEventStartTime);
									break;
								}
								if (event != null) {
									nextEventStartTime = event.getEventStartTime() + event.getEventDuration() / 1000;
								}
							} else {
								TestLog.debug(testcaseName + "event is not with in boundary");
								isValidEvent = false;
								break;
							}
						}

						if (!isValidEvent) {
							allEventsPresent = false;
							break;
						}
					}
				}
				if (isValidEvent) {
					allEventsPresent = true;
				} else {
					TestLog.debug(testcaseName + " eventGot  " + allEventsPresent);
					allEventsPresent = false;
				}

			} else {
				TestLog.info(testcaseName + "onGlobalSearchStart: globalSearchProvider, ZERO result count = "
						+ gsResultCount);
			}

		} catch (GlobalSearchException e) {
			allEventsPresent = false;
			TestLog.info(testcaseName + "validateAllEvents: GlobalSearchException : while getResultCount "
					+ e.getMessageId() + " message " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			allEventsPresent = false;
			TestLog.info(testcaseName + "validateAllEvents: IllegalArgumentException : while retrievePage "
					+ e.getMessage());
		} catch (InvalidServiceException e) {
			allEventsPresent = false;
			TestLog.info(testcaseName + "validateAllEvents: InvalidServiceException : while retrievePage"
					+ e.getMessage());
			e.printStackTrace();
		}
		if (globalSearchProvider != null) {
			try {
				globalSearchProvider.stopSearch();
				TestLog.debug(testcaseName + " gsprovider stop search completed");

			} catch (GlobalSearchException e) {
				allEventsPresent = false;
				TestLog.info(testcaseName + "validateAllEvents: GlobalSearchException : while dispose "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}
		return allEventsPresent;
	}	
	
}
//[FEATURE_GLOBAL_SEARCH_END]//
