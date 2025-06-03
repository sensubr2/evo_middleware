//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.droid.app.helper.gsa;

import java.util.Enumeration;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchCriteriaFlags;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.ServiceLocator;
/**
 * Singleton class to build Global search query.
 * 
 * This class was developed for Grid GSA query but can be easily enhanced to Content list query.
 * Only onNextPage() and onPreviousPage() shall be implemented and it is complete.
 * 
 * @author Subrata Saha
 *
 */
public class GlobalSearchQueryBuilder implements IGSAQueryBuilder,GlobalSearchListener{
	
	public static IGSAQueryBuilder instance = null;
	private GlobalSearchFilter gsFilter;
	private GlobalSearchProvider gsProvider;
	private boolean initialized = false;
	private int queryType = -1;
	private IGlobalSearchResultListener listener = null;
	
	public static final int ORIGIN_FILTERS = 1;
	public static final int RESULT_ELEMENT_TYPE = 2;
	public static final int GRID_ELEMENT_TYPE = 3;
	public static final int START_TIME_END_TIME = 4;
	public static final int LOCATORS = 5;
	public static final int SOURCE = 6; 
	public static final int DIRECTION = 7; 
	public static final int MAX_EVENT = 8; 
	public static final int DVB_SERVICE_LOCATORS = 9;
	public static final int REGION_ID = 10;
	public static final int CATALOGUE_ID = 12;
	public static final int SEARCH_CRITERIA_FLAG = 11;
	

	//////////////////////////////////////////////PUBLIC API START//////////////////////////////////////
	
	public void build(int queryType) {
		if (gsFilter == null || gsProvider == null
				|| (queryType != IGSAQueryBuilder.GRID_QUERY
				&& queryType != IGSAQueryBuilder.CONTENT_QUERY)) {
			TestLog.debug("GlobalSearchQueryBuilder.build() :: gsFilter is null or gsProvider is null , find out the right usage of API !!");
			throw new GlobalSearchQueryBuilderException(" Filter and Provider object is not initialized correctly !!");
		}
		this.queryType = queryType;
		initialized = true;
	}

	public IGSAQueryBuilder buildGlobalSearchFilter() {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		return this;
	}

	public IGSAQueryBuilder buildGlobalSearchParameter(GlobalSearchParamBag bag) {
		if(bag != null){
			setGlobalSearchParameter(bag);
		}
		return this;
	}

	public IGSAQueryBuilder buildGlobalSearchProvider(SortCriteria sortCriteria) {
		GlobalSearchManager gsManager = GlobalSearchManager.getInstance();
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria,this);
		return this;
	}
	
	public void startSearch(IGlobalSearchResultListener listener) {
		if(!initialized){
			TestLog.debug("GlobalSearchQueryBuilder.startSearch() :: not initialized , find out the right usage of API !!");
			throw new GlobalSearchQueryBuilderException(" GlobalSearchQueryBuilder is not initialized !!");
		}
		
		if(listener == null){
			TestLog.debug("GlobalSearchQueryBuilder.startSearch() :: listener is null , find out the right usage of API !!");
			throw new GlobalSearchQueryBuilderException(" GlobalSearchQueryBuilder result listener can not be null !!");
		}
		
		this.listener = listener;
		
		try {
			gsProvider.startSearch();
		} catch (Exception e) {
			TestLog.debug("GlobalSearchQueryBuilder.startSearch() :: Error happened !! message ::"+e.getMessage());
			notifyClient(null);
			dispose();
		}
	}
	
	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("GlobalSearchQueryBuilder.onGlobalSearchStart() :: START/END !! status ::"
				+ status);
		if ((status == SearchStatus.COMPLETED || status == SearchStatus.COMPLETED_AND_DATA_READY)) {
			handleGlobalSearchStart(globalSearchProvider);
		}
	}

	private void handleGlobalSearchStart(GlobalSearchProvider globalSearchProvider){
		if(queryType == IGSAQueryBuilder.GRID_QUERY){
			notifyClient(globalSearchProvider);
		}else{
			handleContentQuery(globalSearchProvider);
		}
	}
	
	private void handleContentQuery(GlobalSearchProvider globalSearchProvider) {
		try {

			RetrievalConfig retrievalConfig = new RetrievalConfig();
			retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
			retrievalConfig.setSize(globalSearchProvider.getResultCount());

			//stall(10000);
			globalSearchProvider.retrievePage(retrievalConfig);
			TestLog.debug("GlobalSearchQueryBuilder.onGlobalSearchStart() :: PageRetrived DONE ::");
		} catch (Exception e) {
			TestLog.debug("onGlobalSearchStart"
					+ ", onResult, Exception is happened message is ::"
					+ e.getMessage() + " , so the test case will FAIL !!");
		}
	}
	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("GlobalSearchQueryBuilder.onGlobalSearchClose() :: START/END !!");
		notifyClient(null);
		dispose();
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("GlobalSearchQueryBuilder.onGlobalSearchError() START/END !!");
		notifyClient(null);
		dispose();
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("GlobalSearchQueryBuilder.onGlobalSearchExpand() START/END !!");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("GlobalSearchQueryBuilder.onGlobalSearchRetrieval() START/END !!");
		if(queryType == IGSAQueryBuilder.CONTENT_QUERY){
			notifyClient(globalSearchProvider);
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) { 
		TestLog.debug("GlobalSearchQueryBuilder.onGlobalSearchStop() START/END !!");
		notifyClient(null);
		dispose();
	}

	public void stopSearch() {
		TestLog.debug("GlobalSearchQueryBuilder.stopSearch() START/END !!");
		dispose();
	}
	
	
	//////////////////////////////////////////////PUBLIC API END//////////////////////////////////////
	
	private void notifyClient(GlobalSearchProvider globalSearchProvider){
		if(listener != null){
			TestLog.debug("GlobalSearchQueryBuilder.notifyClient() START/END !!");
			listener.onResult(globalSearchProvider);
		}
	}
	
	private void setGlobalSearchParameter(GlobalSearchParamBag bag){
		Enumeration keys = bag.getKeys();
		while (keys.hasMoreElements()) {
			int key = ((Integer) keys.nextElement()).intValue();
			setEachGlobalSearchFilter(key,bag.getParamValue(key));
		}
	}

	private void setEachGlobalSearchFilter(int key, Object value) {
		
		switch (key) {
		case ORIGIN_FILTERS:
			gsFilter.setContentOriginFilters((ContentOriginFilter[]) value);
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [ORIGIN_FILTERS] :: "
					+ key);
			break;
		case RESULT_ELEMENT_TYPE:
			gsFilter.setResultElementType(((Integer) value).intValue());
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [RESULT_ELEMENT_TYPE] :: "
					+ value);
			break;
		case GRID_ELEMENT_TYPE:
			gsFilter.setResultElementGridItemType(((Integer) value).intValue());
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [GRID_ELEMENT_TYPE] ::"
					+ value);
			break;
		case START_TIME_END_TIME:
			int[] startEndTimeRange = (int[]) value;
			gsFilter.setStartTime(startEndTimeRange[0]);
			gsFilter.setEndTime(startEndTimeRange[1]);
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for start time :: "
					+ startEndTimeRange[0]
					+ " end time ::"
					+ startEndTimeRange[1]);
			break;
		case SOURCE:
			gsFilter.setSource(((Integer) value).intValue());
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [SOURCE] :: "
					+ value);
			break;
		case DIRECTION:
			gsFilter.setGridQueryDirection(((Integer) value).intValue());
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [DIRECTION] ::"
					+ value);
			break;
		case LOCATORS:
			try {
				gsFilter.setLocators((ServiceLocator[]) value);
				TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [LOCATORS]");
			} catch (Exception e) {
				TestLog.debug("ERROR in setting the locator ::"
						+ e.getMessage());
			}
			break;
		case DVB_SERVICE_LOCATORS:
			try {
				gsFilter.setLocators((DVBServiceLocator[]) value);
				TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [DVB_SERVICE_LOCATORS]");
			} catch (Exception e) {
				TestLog.debug("ERROR in setting the locator ::"
						+ e.getMessage());
			}
			break;
		case MAX_EVENT:
			gsFilter.setMaxResults(((Integer) value).intValue());
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [MAX_EVENT] :: "
					+ value);
			break;
		
		case REGION_ID:
			gsFilter.setRegionId((String) value);
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [REGION_ID] :: "
					+ value);
			break;
		
		case CATALOGUE_ID:
			gsFilter.setCatalogueId(((Integer)value).intValue());
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [CATALOGUE_ID] :: "
					+ value);
			break;
			
		case SEARCH_CRITERIA_FLAG:
			gsFilter.setCriteriaFlags(((Integer)value).longValue());
			TestLog.debug("GlobalSearchQueryBuilder.setEachGlobalSearchFilter() for [SEARCH_CRITERIA] :: "
					+ value);
			break;
		}
	}		
	
	
	private void dispose() {
		TestLog.debug("GlobalSearchQueryBuilder.dispose() :: disposing the objects as the work is done !!");
		if (gsFilter != null) {
			gsFilter = null;
		}

		if (gsProvider != null) {
			try {
				gsProvider.dispose();
				gsProvider = null;
			} catch (GlobalSearchException e) {
				TestLog.info(" GlobalSearchException : while clear "
						+ e.getMessageId() + " message " + e.getMessage());
			}
		}
		
		if (listener != null){
			TestLog.info(" GlobalSearchQueryBuilder.dispose (): disposing listener ");
			listener = null;
		}
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
