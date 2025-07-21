package com.nds.droid.app.testcases.NegativeSIData.validator;

import java.util.Hashtable;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.si.event.Event;

/**
 * This validator shall check the following.
 * 
 * 1. Event name.
 * 2. Event synopsys.
 * 
 * @author Subrata Saha
 *
 */
public class GridEventMetaDataValidator implements INegativeGuideValidator {
	
    private static final String testclassName = "GridEventMetaDataValidator";
    
	public boolean validateNegativeData(NegativSIDataValidatorPayLoad payload) {
		boolean isValidMetaDataFound = false;
		
		GlobalSearchResultList gsResultList = payload.getSerachResultList();
		Hashtable serviceList = payload.getServiceList();
		
		for (int i = 0; i < gsResultList.size(); i++) {
			SearchResultGridItem gsGridItem = (SearchResultGridItem) gsResultList.elementAt(i);
			if (gsGridItem != null) {
				ContentIterator contentIterator = gsGridItem.getGridItemContents();
				isValidMetaDataFound = true;
				while (contentIterator.hasNext()) {
					Event event = (Event) contentIterator.next();
					if(!isEventNameValid(event) || !isEventSynopsysValid(event)){
						
						TestLog
								.debug(testclassName
										+ " *************** validateNegativeData() the event meta data is not valid, so test case will FAIL !! *****************");
						printEventMetaData(event);
						isValidMetaDataFound = false;
						break;
					}
				}
			}
		}
		return isValidMetaDataFound;
	}

	private void printEventMetaData(Event event) {
		if (event != null) {
			TestLog.debug(testclassName
					+ " *************** printEventMetaData() event name ::"
					+ event.getEventName() + " event description ::"
					+ event.getEventDescription());
		} else {
			TestLog.debug(testclassName
					+ " *************** printEventMetaData() event is null !!");
		}
	}
	
	private boolean isEventNameValid(Event event) {
		return event != null && event.getEventName() != null
				&& !event.getEventName().equals("");
	}

	private boolean isEventSynopsysValid(Event event) {
		return event != null && event.getEventDescription() != null
				&& !event.getEventDescription().equals("");
	}

}
