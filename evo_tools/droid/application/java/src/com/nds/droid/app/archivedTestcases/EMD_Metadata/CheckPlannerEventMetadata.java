/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 EMD
 * 	 File Name			:	 CheckPlannerEventMetadata.java            
 * 	 Author				:	 Pratap S                  
 * 	 Date				:	 Jun 15, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_Metadata;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.ResolutionType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 *
 * 1) Get Event list of a Service
 * 2) Get one Future Event To book Reminder.
 * 3) Book the Event for Reminder.
 * 4) Get Planner List from GSA.
 * 5) Get the event booked for Reminder.
 * 6) Compare Metadata of Event before and after Booking Reminder
 */
public class CheckPlannerEventMetadata extends TestCase {

    private String testcaseName = "CheckPlannerEventMetadata";
    private GSASearchHelper gsaHelper;
    private SortCriteria sortCriteria;

    private Event preEvent;
    private XTVEvent postEvent;
    private int preServiceType;

    public boolean init(String sequenceId, TestCaseParam param) {

        sortCriteria = new SortCriteria();
        sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
        sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

        gsaHelper = new GSASearchHelper();
        getServiceItemGrid();
        stall(50 * 1000);
        return true;
    }

    private void getServiceItemGrid() {

        int startEventQueryTime = EPGTime.getUTCCurrentTime();
        int endEventQueryTime = EPGTime.getUTCCurrentTime() + (24 * 60 * 60);

        GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
        int[] origins = new int[]{ContentOriginType.LOCAL};
        ContentOriginFilter[] originFilters = new ContentOriginFilter[]{ContentOriginFilter
                .getContentOriginFilter(SourceType.BROADCAST)};
        originFilters[0].setOrigin(origins);

        gsFilter.setContentOriginFilters(originFilters);
        gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
        gsFilter.setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);
        gsFilter.setStartTime(startEventQueryTime);
        gsFilter.setEndTime(endEventQueryTime);
        gsFilter.setSource(SourceType.BROADCAST);

        try {
            gsFilter.setLocators(configureServiceLocator());
        } catch (InvalidLocatorException e) {
            log("InvalidLocatorException ");
        }

		gsaHelper.startGSASearch(gsFilter, sortCriteria, new gsaSearchListener(
				0), false);
	}

    private ServiceLocator[] configureServiceLocator() {

		log("configureServiceLocator start");
		ServiceFilter serviceFilter = EPGServiceListFilter
				.getEPGServiceListFilter();
		ServiceListFactory serviceListFactory = ServiceListFactory
				.getInstance();
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		ServiceLocator[] locator = new ServiceLocator[1];
		try {
			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);
			EPGServiceList epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);

			log("configureServiceLocator" + ", EpgServiceList size = "
					+ epgServiceList.size());
			log(" Service Number" + EMD_MetadataSuite.Service_live);
			int channelIndex = epgServiceList
					.findService(EMD_MetadataSuite.Service_live);
			log(" Channel Index " + channelIndex);
			Service service = (Service) epgServiceList.get(channelIndex);
			locator[0] = service.getServiceLocator();
			log(service.getServiceName());

        } catch (InvalidParameterException e) {

			log("init" + ", IllegalArgumentException is occured !!!!!"
					+ e.getMessageId());

        } catch (ObjectNotCreatedException e) {

			log("init" + ", ObjectNotCreatedException is occured !!!!!"
					+ e.getMessage());

        } catch (InvalidServiceException e) {

			log("init" + ", InvalidServiceException is occured !!!!!"
					+ e.getMessageId());

        }
        log("configureServiceLocator ends");
        return locator;
    }

    private class gsaSearchListener implements GSAResultListener {
        private int SEARCH_TYPE_GRID = 0;
        private int SEARCH_TYPE_REMINDER = 1;

        private int searchType;

        public gsaSearchListener(int type) {
            this.searchType = type;
        }

        public void onGSACallback(GlobalSearchResultList list) {

			if (searchType == SEARCH_TYPE_GRID) {
				// SERVICE EVENT LIST GSA SEARCH PROCESSING
				SearchResultGridItem resultItem = null;
				log(" onGSACallback " + list.size());
				if (list.size() > 0) {
					while (list.hasNext()) {
						resultItem = (SearchResultGridItem) list.next();
						if (resultItem != null) {
							SearchResultGridItem gridItem = resultItem;
							int itemType = gridItem.getType();
							// get the service from grid item
							Service s1 = gridItem.getGridItem();
							try {
								log("service Name  = " + s1.getServiceName()
										+ " Service type "
										+ s1.getServiceType());

							} catch (InvalidServiceException e) {
								log(" onGSACallback :: InvalidServiceException "+e.getMessageId());
							}
							preServiceType = s1.getServiceType();
							log(" onGSACallback :: preServiceTYpe"+preServiceType);
							// get the event list in iterator of the service
							ContentIterator contentIterator = gridItem
									.getGridItemContents();
							log(" onGSACallback :: contentIterator :: "+contentIterator);
							// iterate the events
							contentIterator.next();
							contentIterator.next();
							log( "ONGSACallBack third Element");
							Event event = (Event) contentIterator.next();
							log(" Event Selected " + event.getEventName());
							preEvent = event;
							bookReminder(event);
						}
					}
				}
			} else {
				// REMINDER FROM PLANNER GSA SEARCH PROCESSING
				SearchResultItem resultItem = null;
				log(" getPDLAssetsList " + list.size());
				if (list.size() > 0) {
					while (list.hasNext()) {

						resultItem = (SearchResultItem) list.next();
						XTVEvent event = (XTVEvent) resultItem.getContent();
						log("GSAListener ::  Event " + event.getName()
								+ " Resolution "
								+ event.getEventResolutionType());
						postEvent = event;
					}

                }
            }

        }
    }

    private void getEventDetails(Event event) {

        log(" getEventDetails:: Name " + event.getEventName());
        int eventRating = event.getEventRating();
        int eventStartTime = event.getEventStartTime();
        int duration = event.getEventDuration();
        String description = event.getEventLongDescription();
        EventCategory category = event.getEventCategory();
        int type = event.getEventType();
        log(" StartTime : " + eventStartTime);
        log(" duration : " + duration);
        log(" descripton : " + description);
        log(" Event Type : " + type);
//        log(" Resolution " + eventResolutionType);
        log(" Genre Category : " + category.getCategory());
        log(" Rating : " + event.getEventRating());
        log(" long Description : " + event.getEventLongDescription());
    }

    private void bookReminder(Event event) {
        try {
            ReminderOperartion.addXTVBooking(event, BookingType.REMIND);
        } catch (InvalidParameterException e) {
            log(" InvalidParameter " + e.getMessageId());
        } catch (BookingException e) {
            log("BookingExcepion " + e.getMessageId());
        } catch (ConflictException e) {
            log(" Conflict Exc " + e.getMessageId());
        }
        log(" Bookind Done :: Calling reminder List");

        reminderGSASearch();
    }

    public void execute() {

        log("  execute ");
        if (preEvent != null && postEvent != null) {
            if (compareEventDetails(preEvent, postEvent))
                setResult(PASS);
            else
                setResult(FAIL);
        } else
            setResult(FAIL);
    }


    private boolean compareEventDetails(Event preEvent, XTVEvent postEvent) {

		boolean retVal = true;
		log(" Pre Booking Event Details ----------------");
		getEventDetails(preEvent);
		log("Post Booking Event Details -----------------");
		getEventDetails(postEvent);
		if (preEvent.getEventName() != postEvent.getName()) {
			retVal = false;
			log("name not mathced ");
		} else if (preEvent.getEventDescription() != postEvent
				.getEventDescription()) {
			retVal = false;
			log("description not mathced");
		} else if (preEvent.getEventDuration() != postEvent.getEventDuration()) {
			retVal = false;
			log("duation not matched");
		} else if (preEvent.getEventStartTime() != postEvent
				.getEventStartTime()) {
			retVal = false;
			log(" startTime not matched");
		} else if (preEvent.getEventCategory().getCategory() != postEvent
				.getEventCategory().getCategory()) {
			retVal = false;
			log(" category not matched");
		} else if (preEvent.getEventType() != postEvent.getEventType()) {
			log(" type not matched ");
			retVal = false;
		} else if (preEvent.getEventRating() != postEvent.getEventRating()) {
			log(" Event Rating not matched ");
			retVal = false;
		} else if (preEvent.getEventLongDescription() != postEvent
				.getEventLongDescription()) {
			retVal = false;
			log(" Long Description not Mathced ");
		} else if (postEvent.getEventResolutionType() != ResolutionType.TYPE_HD) {
			log(" pOsEvent Resolution " + postEvent.getEventResolutionType());
			retVal = false;
			log(" Resolution is not HD ");

        }
        log(" compare result " + retVal);
        return retVal;
    }

    private void reminderGSASearch() {
        int sourceType = SourceType.RECORDED;
        int searchField = SearchFields.TITLE;
        String languageCode = "eng";

		GlobalSearchFilter globalSearchFilter = getGSReminderFilter(sourceType,
				searchField, languageCode);
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);

		globalSearchFilter.setDVRFilters(dvrFilters);
		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(1), true);
	}

	public GlobalSearchFilter getGSReminderFilter(int sourceType,
			int searchField, String languageCode) {

		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		globalSearchFilter.setSource(sourceType);
		// globalSearchFilter.setSearchField(searchField);
		globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
		// globalSearchFilter.setSearchLanguage(languageCode);
		globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);

        return globalSearchFilter;

    }


    public void unInit() {

        try {
            XTVManager xtvMgr = XTVManager.getInstance();
            xtvMgr.cancelXTVEvent(postEvent.getEventLocator(),
                    CancelOption.DELETE);
        } catch (InvalidParameterException e) {
            e.printStackTrace();
        } catch (BookingException e) {
            e.printStackTrace();
        }
    }

    private void log(String msg) {

       // System.out.println(msg);
        TestLog.info(testcaseName + " ::  " + msg);
    }
}
