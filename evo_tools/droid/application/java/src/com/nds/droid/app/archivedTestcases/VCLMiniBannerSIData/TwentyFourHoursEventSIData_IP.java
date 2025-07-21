package com.nds.droid.app.testcases.VCLMiniBannerSIData;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.core.content.ContentOriginType;
import com.nds.droid.app.helper.gsa.GlobalSearchParamBag;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryBuilder;
import com.nds.droid.app.helper.gsa.IGSAQueryBuilder;
import com.nds.droid.app.helper.gsa.IGlobalSearchResultListener;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
/**
 * This class shall test the following.
 * 1. 24 hours SI data for IP service from EPG service list.
 * 
 * @author Madhu Shree
 *
 */
public class TwentyFourHoursEventSIData_IP extends TestCase implements
			IGlobalSearchResultListener {

		private String testcaseName = "TwentyFourHoursEventSIData_IP";

		// two and half hour duration (24*60*60)
		private static final int DURATION = 86400;
		private static final int LOCATOR_SIZE = 1;
		
		private int[] duration = new int[2];
		private boolean testResult = true;
		private Hashtable serviceList = null;
		private GlobalSearchQueryBuilder  queryBuilder = null;
		
		
		public boolean init(String sequenceId, TestCaseParam param) {
			TestLog.debug(testcaseName + "init start");
			serviceList = GlobalSearchQueryUtil.getEPGServiceList(LOCATOR_SIZE, Service.DELIVERY_TYPE_IP
					);
			if (serviceList == null || serviceList.size() != LOCATOR_SIZE) {
				TestLog.debug(testcaseName
						+ " init() service list is null or size id not "
						+ LOCATOR_SIZE + " , so it will FAIL !!");
				testResult = false;
				return true;
			}
			
			duration = getDuration();
			GlobalSearchParamBag paramBag = new GlobalSearchParamBag();
			
			paramBag.setParam(new Integer(
					GlobalSearchQueryBuilder.START_TIME_END_TIME), duration);
			paramBag.setParam(new Integer(GlobalSearchQueryBuilder.SOURCE),
					new Integer(SourceType.BROADCAST));
			paramBag.setParam(new Integer(GlobalSearchQueryBuilder.MAX_EVENT),
					new Integer(255));
			paramBag.setParam(new Integer(
					GlobalSearchQueryBuilder.DVB_SERVICE_LOCATORS),
					getLocators(serviceList));
			paramBag.setParam(new Integer(GlobalSearchQueryBuilder.ORIGIN_FILTERS),
					getContentOriginalFilter());
			paramBag.setParam(new Integer(GlobalSearchQueryBuilder.REGION_ID),
					getRegionID());

			try{
				queryBuilder = new GlobalSearchQueryBuilder();
				queryBuilder.buildGlobalSearchFilter()
					.buildGlobalSearchParameter(paramBag)
					.buildGlobalSearchProvider(getSortCriteria())
					.build(IGSAQueryBuilder.CONTENT_QUERY);
			TestLog.debug(testcaseName + " Global search query is created !!");
			}catch(Exception e){
				TestLog.debug(""
						+ "Exception) "+e.getMessage());
			}

			stall(10000);
			return true;
		}

		public void execute() {
			TestLog.debug(testcaseName
					+ " execute start , startSearch is initiated !!");
			if (testResult) {
				queryBuilder.startSearch(this);
			}
			testResult = false;
			stall(15000);
			TestLog.debug(testcaseName + " execute ends");
		}

		public void unInit() {
			TestLog.debug(testcaseName + " unInit started !!");
			cleanUpCode();
			stall(1000);
			if (testResult) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
			TestLog.debug(testcaseName + " unInit ends !!");
		}

		public void onResult(GlobalSearchProvider globalSearchProvider) {
			TestLog.debug(testcaseName
					+ " onResult results came for global search query !!");
			if (globalSearchProvider != null) {
				try {
					GlobalSearchResultList gsResultList = globalSearchProvider
							.getSearchResultList();
					TestLog.debug(testcaseName + " size = "
							+ gsResultList.size());
					if ((gsResultList != null) && (gsResultList.size() > 0)) {
						checkData(gsResultList);
					} else {
						testResult = false;
					}

				} catch (Exception e) {
					testResult = false;
					TestLog.debug(testcaseName
							+ ", onResult, Exception is happened message is ::"
							+ e.getMessage() + " , so the test case will FAIL !!");
				}
			} else {
				testResult = false;
				TestLog.debug(testcaseName
						+ " onResult results object is null, so test case will FAIL !!");
			}
		}

		private void checkData(GlobalSearchResultList gsResultList) {
			TestLog.debug("queryList size "+gsResultList.size());
			if(gsResultList.size() > 1){
				SearchResultItem resultFirstItem = (SearchResultItem) gsResultList
						.elementAt(0);
				SearchResultItem resultLastItem = (SearchResultItem) gsResultList
						.elementAt(gsResultList.size()-1);
				try {
					DVBEvent firstEventObj = (DVBEvent) resultFirstItem.getContent();
					DVBEvent lastEventObj = (DVBEvent) resultLastItem.getContent();
					DVBService firstServiceObj = (DVBService) firstEventObj.getSerivce();
					DVBService lastServiceObj = (DVBService) lastEventObj.getSerivce();
					print(firstEventObj,firstServiceObj);
					print(lastEventObj,lastServiceObj);
					int startTime = firstEventObj.getEventStartTime();
					int endTime = lastEventObj.getEventStartTime() + (lastEventObj.getEventDuration()/1000) ;
					TestLog.debug(testcaseName+" startTime: "+startTime);
					TestLog.debug(testcaseName+" endTime :"+endTime);
					int diff = endTime - startTime;
					TestLog.debug(testcaseName+" diff: "+diff);
					if(diff >= DURATION){
						System.out
								.println("test result passed as the last event end time is greater than 24 hours");
						testResult = true;
					}else{
						System.out
						.println("test result passed as the last event end time is lesser than 24 hours");
						testResult = false;
					}
				} catch (Exception e) {
					TestLog.debug("Exception " + e.getMessage());
					testResult = false;
				}
			}else{
				TestLog.debug("Test failed as list size is less than 1");
				testResult = false;
			}
		}
		
		private void print(DVBEvent event,DVBService service) {
			try {
				TestLog.debug("Eventname = " + event.getEventName()
							+ " duration = " + event.getEventDuration()
							+ " StartTime = " + event.getEventStartTime()
							+ " EndTime = "+(event.getEventStartTime()+(event.getEventDuration()/1000))
							+ " Event Locator" + event.getEventLocator());
				TestLog.debug("Event description "+event.getEventDescription());
				TestLog.debug("ServiceType = " + service.getServiceType());
				TestLog.debug("ServiceLocator = "
							+ service.getAssociatedDeliveryType());
				TestLog.debug("Service name " + service.getServiceName()
							+ " Channel number "
							+ service.getServiceChannelNumber());
				
			} catch (InvalidServiceException e) {
				e.printStackTrace();
			}
		}

		private String getRegionID() {
			String regionId = null;
			try {
				regionId = String.valueOf(VideoGuardManager.getInstance()
						.getBouquetID()
						+ ClientProfile.getInstance()
								.getClientBouquetOffsetForHybrid());
				TestLog.debug("getRegionID : regionId = " + regionId);
			} catch (VideoGuardException e) {
				TestLog.debug("getRegionID : Region id is not set");
				e.printStackTrace();
			}
			return regionId;
		}
		
		/**
		 * This will give us current window duration.
		 * 
		 * start time is = current time  end time is = current time + 24 hours.
		 * 
		 * @return
		 */
		private int[] getDuration() {
			int startTime = EPGTime.getUTCCurrentTime();;
			int[] duration = new int[] { startTime, startTime + DURATION };
			return duration;
		}

		
		/**
		 * Get the Sort criteria.
		 * 
		 * @return
		 */
		private SortCriteria getSortCriteria() {
			SortCriteria sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
			return sortCriteria;
		}

		/**
		 * Get the content filter object.
		 * 
		 * @return
		 */
		private ContentOriginFilter[] getContentOriginalFilter() {
			ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
			int[] origins = new int[2];
			originFilters[0] = ContentOriginFilter
					.getContentOriginFilter(SourceType.BROADCAST);
			origins[0] = ContentOriginType.LOCAL;
			origins[1] = ContentOriginType.REMOTE_NETWORK;
			originFilters[0].setOrigin(origins);
			return originFilters;
		}

		private void cleanUpCode() {
			duration = null;
			if (queryBuilder != null) {
				queryBuilder.stopSearch();
				queryBuilder = null;
			}
			if (serviceList != null) {
				serviceList.clear();
				serviceList = null;
			}
		}

		private DVBServiceLocator[] getLocators(Hashtable epgServiceList) {
			DVBServiceLocator[] locator = new DVBServiceLocator[LOCATOR_SIZE];
			Enumeration keys = epgServiceList.keys();
			int index = 0;
			while (keys.hasMoreElements()) {
				Service key = (Service) keys.nextElement();
				locator[index] = (DVBServiceLocator) epgServiceList.get(key);
				index++;
			}
			return locator;
		}
	}
