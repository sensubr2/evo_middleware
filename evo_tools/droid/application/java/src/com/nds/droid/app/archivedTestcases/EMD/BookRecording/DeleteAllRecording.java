package com.nds.droid.app.testcases.EMD.BookRecording;

import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;

import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchFields;

import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.Event;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;

/**
 * TestDescription:- Delete all recorded events 
 * Steps:- 1.) Search all the planner events
 * 2.) delete all the events one by one
 * 3.) Make again GSA request to fetch planner events
 * 4.) If no. of events is 0 then pass the test case  
 */

public class DeleteAllRecording extends TestCase {

	private SortCriteria sortCriteria;
	private String testcaseName = "DeleteAllRecording ";
	private GSASearchHelper gsaHelper;
	private int initialPlannerList = 0;
	private int plannerListAfterCanecl = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		// make gsa search to fetch all the recorded or recording
		log("Enter Init");
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

		gsaHelper = new GSASearchHelper();
		searchPlannerEvent();
		stall(120000);// wait for 2 minute to search and delete all the recoded
						// or recording events
		return true;
	}

	private void searchPlannerEvent() {
		int sourceType = SourceType.RECORDED;
		int searchField = SearchFields.TITLE;
		String languageCode = "eng";

		GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(sourceType,
				searchField, languageCode);
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);
		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(), true);
	}

	public GlobalSearchFilter getGSPlannerFilter(int sourceType,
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

	public void execute() {
		// search again the 
		log("Enter execute");
		searchPlannerEvent();
		stall(120000);
		log("Exit execute");
	}

	public void unInit() {
		// again make gsa request if list is empty pass the test case
		log("Enter unInit");
		log("plannerListAfterCanecl = "+plannerListAfterCanecl);
		if (plannerListAfterCanecl == 0) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		log("Exit unInit");
	}
	private void log(String msg) {
		System.out.println(msg);
		TestLog.info(testcaseName + " ::  " + msg);
	}

	private class gsaSearchListener implements GSAResultListener {

		private XTVEvent plannerEvent;

		public void onGSACallback(GlobalSearchResultList list) {
			SearchResultItem resultItem = null;
			log(" getPDLAssetsList " + list.size());
			if (list.size() > 0) {
				if (initialPlannerList == 0) {
					initialPlannerList = list.size();
				} else if (plannerListAfterCanecl == 0) {
					plannerListAfterCanecl = list.size();
				}
				while (list.hasNext()) {
					resultItem = (SearchResultItem) list.next();
					XTVEvent event = (XTVEvent) resultItem.getContent();
					log("GSAListener ::  Event " + event.getName()
							+ " Resolution " + event.getEventResolutionType());
					plannerEvent = event;					
					deleteRecordedContent(plannerEvent);
				}
			}
		}
	}

	private void deleteRecordedContent(Event plannerEvent) {
		try {
			if (plannerEvent != null) {
				XTVManager xtvMgr = XTVManager.getInstance();
				xtvMgr.cancelXTVEvent(plannerEvent.getEventLocator(),
						CancelOption.DELETE);
				log("deleteRecordedContent :: Cancel requested to XTVManager");
			} else {
				log("deleteRecordedContent: Event to cancel is null");
			}
		} catch (InvalidParameterException e) {
			log("InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("BookingException " + e.getMessageId());
		}
	}
}
