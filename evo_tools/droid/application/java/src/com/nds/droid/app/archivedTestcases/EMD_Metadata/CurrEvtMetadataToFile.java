/*****************************************************************************
 *  
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 EMD_Metadata
 * 	 File Name			:	 CurrEvtMetadataToFile.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 July 17, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_Metadata;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.droid.Metadata;
import com.nds.epg.globalsearch.*;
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
import com.nds.epg.stream.*;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.XTVEvent;

import java.io.IOException;
import java.util.NoSuchElementException;

/**
 *
 * 1) Tune to a service with Dolby Sound Events. 2) Pick Current event of Tuned
 * service 3) Event Must have Dobly Sound.
 *
 */
/*
 * This is a sample test code to test writing metadata to a file which is in the network.
 * On test run, the metadata properties available will be passed to app engine API,
 * this app engine API will perform opening of file for the file path mentioned 
 * and writing of metadata to that file, file path is read from droid.cfg file.
 * 
 * locally testing is done by creating/opening file in "innpfiler01/basawarajb/evoinfra" folder
 * along with writing and reading metadata from file.
 * 
 * below extra mount commands also used after running general mount commands
 * 
 * mkdir test
 * chmod 777 test
 * mount -t nfs -o nolock 10.126.62.132:/vol/home/basawarajb/evoinfra/test test     
 */

public class CurrEvtMetadataToFile extends TestCase {

	private String testcaseName = "CurrentEventMetadata";
	private GSASearchHelper gsaHelper;
	private SortCriteria sortCriteria;

	private Event preEvent;
	private XTVEvent postEvent;
	private int preServiceType;

	private EventMetadata evtMetadata;

	//DroidFileOpr fOpr = DroidFileOpr.getInstance();
	Metadata mData = Metadata.getInstance();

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

		GlobalSearchFilter gsFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		int[] origins = new int[] { ContentOriginType.LOCAL };
		ContentOriginFilter[] originFilters = new ContentOriginFilter[] { ContentOriginFilter
				.getContentOriginFilter(SourceType.BROADCAST) };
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
			int channelIndex = epgServiceList
					.findService(EMD_MetadataSuite.Service_live);
			log(" Channel Index " + channelIndex);
			Service service = (Service) epgServiceList.get(channelIndex);
			locator[0] = service.getServiceLocator();
			log(service.getServiceName());
			tundeToChannel(service);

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

	private void tundeToChannel(Service service) {

		try {
			StreamManager.getInstance().tune(service.getServiceLocator(), true);
		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			e.printStackTrace();
			log(" InvalidLocatorException " + e.getMessageId());
		} catch (StreamException e) {
			e.printStackTrace();
			log(" Streamexception " + e.getMessageId());
		}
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
										+ " type " + s1.getServiceType());
							} catch (InvalidServiceException e) {
								e.printStackTrace();
							}
							preServiceType = s1.getServiceType();
							// get the event list in iterator of the service
							ContentIterator contentIterator = gridItem
									.getGridItemContents();
							// take First Event
							Event event = (Event) contentIterator.next();
							log(" Event Selected " + event.getEventName());
							preEvent = event;
							stall(10000);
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
						Event event = (Event) resultItem.getContent();
						log("GSAListener ::  Event " + event.getEventName()
								+ " Resolution "
								+ ((DiskEvent) event).getEventResolutionType());
						postEvent = (XTVEvent) event;
					}

				}
			}

		}
	}

	private boolean getEventDetails(Event event) {

		boolean retVal = true;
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
		log(" Genre Category : " + category.getCategory());
		log(" Rating : " + event.getEventRating());
		log(" long Description : " + event.getEventLongDescription());

		evtMetadata = new EventMetadata();
		evtMetadata.setEventName(event.getEventName());
		evtMetadata.setStartTime(event.getEventStartTime());
		evtMetadata.setDuration(event.getEventDuration());
		evtMetadata.setRating(event.getEventRating());
		evtMetadata.setType(event.getEventType());
		//evtMetadata.setDescription(event.getEventDescription());
		
		System.out.println(" evtMetadata.eventName : "
				+ evtMetadata.getEventName());
		System.out.println(" evtMetadata.startTime : "
				+ evtMetadata.getStartTime());
		System.out.println(" evtMetadata.duration  : "
				+ evtMetadata.getDuration());
		System.out.println(" evtMetadata.rating : " + evtMetadata.getRating());
		System.out.println(" evtMetadata.type : " + evtMetadata.getType());
		//System.out.println(" evtMetadata.description  : "
			//	+ evtMetadata.getDescription());
		System.out.println(" filePath  : " + EMD_MetadataSuite.filePath);

		try {
			int status = mData.eventMetadata(EMD_MetadataSuite.filePath,
					evtMetadata.getEventName(), evtMetadata.getStartTime(),
					evtMetadata.getDuration(), evtMetadata.getRating(),
					evtMetadata.getType());
			System.out.println("status = " + status);
		} catch (InvalidParameterException e1) {
			System.out.println("InvalidParameterException for eventMetadata");
			e1.printStackTrace();
		}

		try {
			TrackList trackList = StreamManager.getInstance().getStream()
					.getAudioTrackList();
			int iAudioTrackType = ((AudioTrack) trackList.getActive())
					.getAudioTrackType();
			log("Audio Track Type " + iAudioTrackType);

			log("IsDolby " + isDolbyStream());

		} catch (StreamException e) {
			e.printStackTrace();
		}

		if (!isDolbyStream())
			retVal = false;

		return retVal;
	}

	public boolean isDolbyStream() {
		boolean bAudioTrackTypeAC3 = false;
		try {
			Stream stream = StreamManager.getInstance().getStream();
			TrackList trackList = stream.getAudioTrackList();
			if (trackList.hasMoreElements()) {
				int iAudioTrackType = ((AudioTrack) trackList.getActive())
						.getAudioTrackType();
				bAudioTrackTypeAC3 = iAudioTrackType == AudioTrack.AUDIO_TRACK_TYPE_AC3_AUDIO;
			}

		} catch (StreamException e) {

		} catch (NoSuchElementException e) {

		}
		log(" isDolby returns " + bAudioTrackTypeAC3);
		return bAudioTrackTypeAC3;
	}

	public void execute() {

		log("  execute ");
		if (getEventDetails(preEvent))
			setResult(PASS);
		else
			setResult(FAIL);

		stall(3000);
	}

	public GlobalSearchFilter getGSFilter(int sourceType, int searchField,
			String languageCode) {

		GlobalSearchFilter globalSearchFilter = null;
		globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
		globalSearchFilter.setSource(sourceType);
		// globalSearchFilter.setSearchField(searchField);
		globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
		// globalSearchFilter.setSearchLanguage(languageCode);
		globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);

		return globalSearchFilter;

	}

	public void unInit() {

	}

	private void log(String msg) {

		// System.out.println(msg);
		TestLog.info(testcaseName + " ::  " + msg);
	}
}
