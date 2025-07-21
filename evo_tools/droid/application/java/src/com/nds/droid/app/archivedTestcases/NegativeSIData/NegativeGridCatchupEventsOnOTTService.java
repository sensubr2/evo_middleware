package com.nds.droid.app.testcases.NegativeSIData;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.core.content.ContentOriginType;
import com.nds.droid.app.helper.gsa.GlobalSearchParamBag;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryBuilder;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.app.helper.gsa.IGSAQueryBuilder;
import com.nds.droid.app.helper.gsa.IGlobalSearchResultListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.GridQueryDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;

/**
 * This class shall test the following.
 * 1. catch up events in First 6 hour negative SI data for IP service.
 * 
 * @author Ravikumaras
 *
 */
public class NegativeGridCatchupEventsOnOTTService extends TestCase implements IGlobalSearchResultListener{

	private String testcaseName = "NegativeGridCatchupEventsOnOTTService";
	private int[] duration = new int[2];
	private boolean testResult = true;
	private int catchupEvtCnt = 0;
	private static final int LOCATOR_SIZE = 7;
	Hashtable srvList = null;
	private GlobalSearchQueryBuilder  queryBuilder = null;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");
		srvList = GlobalSearchQueryUtil.getEPGServiceList(LOCATOR_SIZE,Service.DELIVERY_TYPE_IP);
		if (srvList == null || srvList.size() != LOCATOR_SIZE) {
			TestLog.debug(testcaseName
					+ " init() service list is null or size id not "
					+ LOCATOR_SIZE + " , so it will FAIL !!");
			testResult = false;
			return true;
		}
		duration = getDuration();

		GlobalSearchParamBag paramBag = new GlobalSearchParamBag();
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.ORIGIN_FILTERS),
				getContentOriginalFilter());
		paramBag.setParam(new Integer(
				GlobalSearchQueryBuilder.RESULT_ELEMENT_TYPE), new Integer(
				SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM));
		paramBag.setParam(new Integer(
				GlobalSearchQueryBuilder.GRID_ELEMENT_TYPE), new Integer(
				SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE));
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.SOURCE),
				new Integer(SourceType.BROADCAST));
		paramBag.setParam(new Integer(
				GlobalSearchQueryBuilder.START_TIME_END_TIME), duration);
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.LOCATORS),
				getLocators(srvList));
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.DIRECTION),
				new Integer(GridQueryDirection.GRID_QUERY_DIRECTION_REVERSE));

		queryBuilder = new GlobalSearchQueryBuilder();
		queryBuilder.buildGlobalSearchFilter()
				.buildGlobalSearchParameter(paramBag)
				.buildGlobalSearchProvider(getSortCriteria()).build(IGSAQueryBuilder.GRID_QUERY);

		TestLog.debug(testcaseName + " Global search query is created !!");
		stall(1000);
		return true;
	}
	
	
	
	public void unInit() {
		TestLog.debug(testcaseName + " unInit started !!");
		cleanUpCode();
		stall(1000);
		if ((testResult) && (catchupEvtCnt > 0)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		TestLog.debug(testcaseName + "catchupcount::"+catchupEvtCnt+":testResult:"+testResult+" unInit ends !!");
	}

	public void execute() {		
		TestLog.debug(testcaseName + " execute start , startSearch is initiated !!");
		if(testResult){
			queryBuilder.startSearch(this);
		}
		testResult = false;
		stall(10000);
		TestLog.debug(testcaseName + " execute ends");	
	}
	
	
	public void onResult(GlobalSearchProvider globalSearchProvider) {
		TestLog.debug(testcaseName + " onResult results came for global search query !!");
		testResult = true;
		if(globalSearchProvider != null){
			try {
				if(globalSearchProvider.getResultCount() != LOCATOR_SIZE){
					testResult = false;
					TestLog.debug(testcaseName + " onResult the result count is not what is expexted, so it will FAIL !!");
				}else{
					GlobalSearchResultList gsResultList = globalSearchProvider.getSearchResultList();
					if ((gsResultList != null) && (gsResultList.size() > 0)) {
						checkValidityForAllEvents(gsResultList);
					} 
				}
			} catch (Exception e) {
				testResult = false;
				TestLog.debug(testcaseName
						+ ", onResult, Exception is happened message is ::"
						+ e.getMessage()+" , so the test case will FAIL !!");
			} 
		}else{
			testResult = false;
			TestLog.debug(testcaseName + " onResult results object is null, so test case will FAIL !!");
		}	
	}
	
	private void checkValidityForAllEvents(GlobalSearchResultList gsResultList) {
		for (int i = 0; i < gsResultList.size(); i++) {
			SearchResultGridItem gsGridItem = (SearchResultGridItem) gsResultList.elementAt(i);
			if (gsGridItem != null) {
				Service service = gsGridItem.getGridItem();
				if(!srvList.containsKey(service)){
					TestLog
							.debug(testcaseName
									+ " checkValidityForAllEvents Service ::"
									+ service
									+ " not found in actual request list, so test case will FAIL !!");
					testResult = false;
					break;
				}
				ContentIterator contentIterator = gsGridItem.getGridItemContents();
				while (contentIterator.hasNext()) {
					Event event = (Event) contentIterator.next();
					if(!GlobalSearchQueryUtil.isValidEvent(event,duration[0],duration[1])){
						TestLog
								.debug(testcaseName
										+ " *************** checkValidityForAllEvents the event is not valid, so test case will FAIL !! *****************");
						testResult = false;
						break;
					}else if (isCatchupEvent(event)){
						catchupEvtCnt++ ;
					}		
				}
			}
		}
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
			
			
			
			
	/**
	 * This will give us past 6 hour window duration.
	 * 
	 * start time is  = current time - 6 hour
	 * end time is  = start time.
	 * 
	 * @return
	 */
	private int[] getDuration() {
		int currentTime = EPGTime.getUTCCurrentTime();
		int startTime = currentTime - 6*60*60;
		int[] duration = new int[] {startTime , currentTime };
		return duration;
	}

	
	
	/**
	 * Get the Sort critera.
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
	 * @return
	 */
	private ContentOriginFilter[] getContentOriginalFilter() {
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.BROADCAST);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);
		return originFilters;
	}

	private void cleanUpCode() {
		duration = null;
		if (queryBuilder != null){
			queryBuilder.stopSearch();
			queryBuilder = null;
		}
		if(srvList != null){
			srvList.clear();
			srvList = null;
		}
	}
	
	private ServiceLocator[] getLocators(Hashtable epgServiceList){
		ServiceLocator[] locator = new ServiceLocator[LOCATOR_SIZE];
		Enumeration keys = epgServiceList.keys();
		int index = 0;
		while (keys.hasMoreElements()) {
			Service key = (Service) keys.nextElement();
			locator[index] = (ServiceLocator)epgServiceList.get(key);
			index++ ;
		}
		return locator;
	}

}
