package com.nds.droid.app.testcases.NegativeSIData.validator;

import java.util.Hashtable;

import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.Service;

/**
 * This strategy shall check 
 * 
 * 1. The event boundary for which data fetch was initiated.
 * 2. The number of service should be matching with the result list services.
 * 
 * @author Subrata Saha
 *
 */
public class GridEventBoundaryValidator implements INegativeGuideValidator {
	
    private final String testclassName = "GridEventBoundaryStrategy";
    
	public boolean validateNegativeData(NegativSIDataValidatorPayLoad payload) {
		boolean invalid = false;
		if (payload != null) {
			invalid = isValidEventBoundary(payload);
		}
		return invalid;
	}
	
	private boolean isValidEventBoundary(NegativSIDataValidatorPayLoad payload) {
		boolean testResult = true;
		GlobalSearchResultList gsResultList = payload.getSerachResultList();
		Hashtable serviceList = payload.getServiceList();
		
		for (int i = 0; i < gsResultList.size(); i++) {
			SearchResultGridItem gsGridItem = (SearchResultGridItem) gsResultList.elementAt(i);
			if (gsGridItem != null) {
				Service service = gsGridItem.getGridItem();
				if(!serviceList.containsKey(service)){
					TestLog
							.debug(testclassName
									+ " checkValidityForAllEvents Service ::"
									+ service
									+ " not found in actual request list, so test case will FAIL !!");
					testResult = false;
					break;
				}
				ContentIterator contentIterator = gsGridItem.getGridItemContents();
				while (contentIterator.hasNext()) {
					Event event = (Event) contentIterator.next();
					if(!GlobalSearchQueryUtil.isValidEvent(event,payload.getWindowStartTime(),payload.getWindowEndTime())){
						TestLog
								.debug(testclassName
										+ " *************** checkValidityForAllEvents the event is not valid, so test case will FAIL !! *****************");
						testResult = false;
						break;
					}
				}
			}
		}
		return testResult;
	}

}
