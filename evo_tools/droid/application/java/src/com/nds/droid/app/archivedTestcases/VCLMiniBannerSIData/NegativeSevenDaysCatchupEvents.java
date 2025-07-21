package com.nds.droid.app.testcases.VCLMiniBannerSIData;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.core.content.ContentOriginType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.gsa.GlobalSearchParamBag;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryBuilder;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.app.helper.gsa.IGSAQueryBuilder;
import com.nds.droid.app.helper.gsa.IGlobalSearchResultListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.GridQueryDirection;
import com.nds.epg.globalsearch.SearchCriteriaFlags;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
/**
 * This class shall test the following.
 * 1. This test case is used to verify the negative seven days catch up events on VCL-MB.
 * 
 * @author Surya Surampudi
 *
 */
public class NegativeSevenDaysCatchupEvents extends TestCase implements IGlobalSearchResultListener {


	private String testcaseName = "NegativeSevenDaysCatchupEvents";

	// 24 hour duration (24*60*60)
	private static final int LOCATOR_SIZE = 7;
	
	private int[] duration = new int[2];
	private boolean testResult = false;
	private GlobalSearchQueryBuilder  queryBuilder = null;
	private TestCaseParam testCaseParam;

	
	public boolean init(String sequenceId, TestCaseParam testCaseParam) {
		TestLog.debug(testcaseName + "init start");
		
		this.testCaseParam = testCaseParam;
		ServiceParamsWithDuration serviceParamsWithDuration = getServicePramsWithDuration();
		
		Hashtable serviceList = GlobalSearchQueryUtil.getEPGServiceList(LOCATOR_SIZE, serviceParamsWithDuration.getChannelDeliveryType());
		
		if (serviceList == null || serviceList.size() != LOCATOR_SIZE) {
			TestLog.debug(testcaseName
					+ " init() service list is null or size id not "
					+ LOCATOR_SIZE + " , so it will FAIL !!");
			return true;
		}
		
		duration[0] = serviceParamsWithDuration.getStartTimeOfDay();
		duration[1] = serviceParamsWithDuration.getEndTimeOfday();
		
		GlobalSearchParamBag paramBag = new GlobalSearchParamBag();
		
		paramBag.setParam(new Integer(
				GlobalSearchQueryBuilder.START_TIME_END_TIME), duration);
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.SOURCE),
				new Integer(SourceType.BROADCAST));
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.MAX_EVENT),
				new Integer(255));
		paramBag.setParam(new Integer(
				GlobalSearchQueryBuilder.DVB_SERVICE_LOCATORS),
				getLocators(serviceList,serviceParamsWithDuration.getChannelNumber()));
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.ORIGIN_FILTERS),
				getContentOriginalFilter());
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.REGION_ID),
				getRegionID());
		paramBag.setParam(new Integer(
				GlobalSearchQueryBuilder.SEARCH_CRITERIA_FLAG), new Integer(
				SearchCriteriaFlags.FLAG_CATCHUP_AVAILABLE_TV_CONTENT));
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.DIRECTION),
				new Integer(GridQueryDirection.GRID_QUERY_DIRECTION_REVERSE));

		try{
			queryBuilder = new GlobalSearchQueryBuilder();
			queryBuilder.buildGlobalSearchFilter()
				.buildGlobalSearchParameter(paramBag)
				.buildGlobalSearchProvider(getSortCriteria())
				.build(IGSAQueryBuilder.CONTENT_QUERY);
			testResult = true;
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
			testResult = false;
			queryBuilder.startSearch(this);
		}
		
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
				} 

			} catch (Exception e) {
				testResult = false;
				TestLog.debug(testcaseName
						+ ", onResult, Exception is happened message is ::"
						+ e.getMessage() + " , so the test case will FAIL !!");
			}
		} else {
			TestLog.debug(testcaseName
					+ " onResult results object is null, so test case will FAIL !!");
		}
	}

	private void checkData(GlobalSearchResultList gsResultList) {
		TestLog.debug(testcaseName + ", checkData,queryList size "+gsResultList.size());
		int listSize = gsResultList.size();
		if(listSize > 0){
			for (int i = 0; i < listSize; i++) {
				DVBEvent dvbEvent = (DVBEvent)((SearchResultItem)gsResultList.elementAt(i)).getContent();
				if (GlobalSearchQueryUtil.isValidEvent(dvbEvent, duration[0], duration[1])  && isCatchupEvent(dvbEvent)){
					testResult = true;
				} else {
					testResult = false;
					break;
				}
			}
		}else{
			TestLog.debug(testcaseName + ", checkData, Test failed as list size is zero ");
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
		int[] origins = new int[1];
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.BROADCAST);
		origins[0] = ContentOriginType.REMOTE_NETWORK;
		originFilters[0].setOrigin(origins);
		return originFilters;
	}

	private void cleanUpCode() {
		duration = null;
		if (queryBuilder != null) {
			queryBuilder.stopSearch();
			queryBuilder = null;
		}
	}

	private DVBServiceLocator[] getLocators(Hashtable epgServiceList,
			int serviceNo) {
		DVBServiceLocator[] locator = new DVBServiceLocator[1];
		Enumeration keys = epgServiceList.keys();
		int index = 0;
		while (keys.hasMoreElements()) {
			Service key = (Service) keys.nextElement();
			if (((DVBService) key).getServiceChannelNumber() == serviceNo) {
				locator[index] = (DVBServiceLocator) epgServiceList.get(key);
				break;
			}
		}
		return locator;
	}
	
	private boolean isCatchupEvent(Event event) {
		boolean isCatchup = false;
		DVBEvent dvbevent = (DVBEvent)event;	
		isCatchup = dvbevent.isCatchUpAvailable();
		TestLog.debug(testcaseName + " isCatchupEvent event :: "
				+ event.getEventName() + " event startTime "
				+ dvbevent.getEventStartTime() + " catch up flag ::"
				+ isCatchup);
		return isCatchup;
	}
	
	private ServiceParamsWithDuration getServicePramsWithDuration() {

		int channelNumber = 0;
		int channelDeliveryType = 0;
		int startTimeofDay = 0;
		int endTimeOfDay = 0;

		try {

			channelNumber = ParameterExtractor.getIntParamValue(testCaseParam,
					"CHANNELNUM");
			TestLog.debug(testcaseName
					+ " getServicePramsWithDuration()  channelNumber : "
					+ channelNumber);

			channelDeliveryType = ParameterExtractor.getIntParamValue(
					testCaseParam, "CHANNELTYPE");
			TestLog.debug(testcaseName
					+ " getServicePramsWithDuration()  channelDeliveryType: "
					+ channelDeliveryType);

			int currentTime = EPGTime.getUTCCurrentTime();
			TestLog.debug(testcaseName
					+ " getServicePramsWithDuration currentTime ::"
					+ currentTime);
			int startDay = ParameterExtractor.getIntParamValue(testCaseParam,
					"STARTDAY");

			TestLog.debug(testcaseName
					+ " getServicePramsWithDuration()  startDay: " + startDay);
			int endDay = ParameterExtractor.getIntParamValue(testCaseParam,
					"ENDDAY");
			TestLog.debug(testcaseName
					+ " getServicePramsWithDuration()  endDay: " + endDay);
			startTimeofDay = currentTime - endDay;
			endTimeOfDay = currentTime - startDay;
			TestLog.debug(testcaseName
					+ " getServicePramsWithDuration startTime ::"
					+ startTimeofDay + "end Time::" + endTimeOfDay);

		} catch (Exception e) {
			TestLog.debug(" getServicePramsWithDuration() Exception Caught: Exception :"
					+ e.getClass());

		}

		return new ServiceParamsWithDuration(channelNumber,
				channelDeliveryType, startTimeofDay, endTimeOfDay);
	}

}

