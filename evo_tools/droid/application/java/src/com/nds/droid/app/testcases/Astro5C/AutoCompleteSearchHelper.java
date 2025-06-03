package com.nds.droid.app.testcases.Astro5C;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.SearchStatus;

public class AutoCompleteSearchHelper {
	
	private final int INVALID = 0;
	private final int MAX_SEARCH_TYPE = 2;
	private final int MAX_SEARCH_LANGUAGE_TYPE = 4;
	
	public AutoCompleteSearchProvider getAutoCompleteSearchProvider(AutoCompleteSearchFilter autoCompleteSearchFilter, AutoCompleteSearchListener listener){
		
		AutoCompleteSearchProvider autoCompleteSearchProvider = null;
		GlobalSearchManager globalSearchManager = null;
		
		
		TestLog.info("[AutoCompleteSearchHelper][getAutoCompleteSearchProvider()] Get globalSearchManager");
		globalSearchManager = GlobalSearchManager.getInstance();
		
		if((listener != null) && (autoCompleteSearchFilter != null)){
			
			TestLog.info("[AutoCompleteSearchHelper][getAutoCompleteSearchProvider()] Get autoCompleteSearchProvider");
			autoCompleteSearchProvider = globalSearchManager.getAutoCompleteSearchProvider(autoCompleteSearchFilter,listener);
			
		} else {
			TestLog.info("[AutoCompleteSearchHelper][getAutoCompleteSearchProvider()] Invalid Listener or AutoCompleteSearchFilter");
		}
		
		
		return autoCompleteSearchProvider;
	}
	
	public AutoCompleteSearchFilter getAutoCompleteSearchFilter(int searchField, int languageType, String language, int searchType){
		AutoCompleteSearchFilter autoCompleteSearchFilter = null;
		
		autoCompleteSearchFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter(); 
		
		TestLog.info("[AutoCompleteSearchHelper][getAutoCompleteSearchFilter()] Get autoCompleteSearchFileter");
		autoCompleteSearchFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
		
		TestLog.info("[AutoCompleteSearchHelper][getAutoCompleteSearchFilter()] Set autoCompleteSearchFilter");
		autoCompleteSearchFilter.setTimeLimit(10*1000);
		autoCompleteSearchFilter.setMaxResults(50);
		autoCompleteSearchFilter.setRegionId(Astro5CSuite.REGIONID);
		autoCompleteSearchFilter.setCatalogueId(Astro5CSuite.CATALOGUEID);
		autoCompleteSearchFilter.setSource(Astro5CSuite.SOURCE_VOD);
		
		autoCompleteSearchFilter.setSearchField(searchField);
		
		if ((language != null) && (language.length() == 3) && (INVALID < searchType) && (MAX_SEARCH_LANGUAGE_TYPE >= searchType) && (autoCompleteSearchFilter != null)) {
			autoCompleteSearchFilter.setLanguage(languageType,language);
		} else {
			autoCompleteSearchFilter = null;
		}
		
		
		
		if((INVALID < searchType) && (MAX_SEARCH_TYPE >= searchType) && (autoCompleteSearchFilter != null)){
			autoCompleteSearchFilter.setSearchType(searchType);
			//autoCompleteSearchFilter.setSearchType(SearchFilter.AUTO_COMPLETE_SEARCH_TYPE_INCREMENTAL);
		} else {
			autoCompleteSearchFilter = null;
		}
		
		
		return autoCompleteSearchFilter;
	}
	
	public void printErrorStatus( int status){
		
		TestLog.info("[AutoCompleteSearchListenerImpl][printErrorStatus()]  Error status : "+status);
		
		switch (status) {
		case SearchStatus.FAILED:
			TestLog.info("[AutoCompleteSearchListenerImpl][printErrorStatus()]  Search FAILED");
			break;
		
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("[AutoCompleteSearchListenerImpl][printErrorStatus()]  Search DISPOSE_FAILED");
			break;
		
		case SearchStatus.STOP_FAILED:
			TestLog.info("[AutoCompleteSearchListenerImpl][printErrorStatus()]  Search STOP_FAILED");
			break;
		
		case SearchStatus.TIMEDOUT:
			TestLog.info("[AutoCompleteSearchListenerImpl][printErrorStatus()]  Search TIMEDOUT");
			break;
		
		case SearchStatus.DISPOSE_SUCCESS:
			TestLog.info("[AutoCompleteSearchListenerImpl][printErrorStatus()]  Search DISPOSE_SUCCESS");
			break;
		
		case SearchStatus.INTERRUPTED:
			TestLog.info("[AutoCompleteSearchListenerImpl][printErrorStatus()]  Search INTERRUPTED");
			break;
		
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("[AutoCompleteSearchListenerImpl][printErrorStatus()]  Search TIMEDOUT_STOP_FAILED");
			break;
		
		default :
			TestLog.info("[AutoCompleteSearchListenerImpl][printErrorStatus()]  Unknown error");
			break;
		}
		
	}
	
	public void disposeSearchSession(AutoCompleteSearchProvider autoCompleteSearchProvider){
		
		if(autoCompleteSearchProvider != null){
			
			try {
				TestLog.info("[AutoCompleteSearchHelper][disposeSearchSession()] Dispose Session");
				autoCompleteSearchProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException raised: while search dispose"
						+ e.getMessageId());
			}
			
		}
		
	}
	
	public boolean validateResultItem(AutoCompleteSearchResultItem autoCompleteSearchResultItem, String searchString, boolean isStartWith){
		
		boolean success = false;
		
		if(autoCompleteSearchResultItem != null){
			TestLog.info("[AutoCompleteSearchHelper][validateResultItem()] AutoComplte String : "+autoCompleteSearchResultItem.getAutoCompletedString());
			TestLog.info("[AutoCompleteSearchHelper][validateResultItem()] Number of instances : "+autoCompleteSearchResultItem.getNumInstance());
			TestLog.info("[AutoCompleteSearchHelper][validateResultItem()] Source : "+autoCompleteSearchResultItem.getResultSource());
			
			success = compare(autoCompleteSearchResultItem.getAutoCompletedString(), searchString, isStartWith);
		}
		
		return success;
		
	}
	
	public boolean compare(String string1, String string2, boolean isStartWith){
		
		boolean success = false;
		
		if((string1 != null) &&(string2 != null)){
			
			string1 = string1.trim().toLowerCase();
			string2 = string2.trim().toLowerCase();
			
			TestLog.info("[AutoCompleteSearchHelper][compare()] isStartWith : "+isStartWith);
			TestLog.info("[AutoCompleteSearchHelper][compare()] Autocomplete result search string : "+string1);
			TestLog.info("[AutoCompleteSearchHelper][compare()] Autocomplete input search string : "+string2);
			
			if(isStartWith){
				if(string1.indexOf(string2) == 0){
					TestLog.info("[AutoCompleteSearchHelper][compare()] string comparision successful with isStartWith as true:");
					success = true;
				}
			} else {
				if(string1.indexOf(string2) >= 0){
					TestLog.info("[AutoCompleteSearchHelper][compare()] string comparision successful with isStartWith as false:");
					success = true;
				}
			}
			if(!success){
				TestLog.info("[AutoCompleteSearchHelper][compare()] string comparision FAILED!!!");
			}
		}
		
		return success;
		
	}

	public boolean validateResultList(AutoCompleteSearchResultList autoCompleteSearchResultList, String searchString, boolean isStartWith){
		boolean success = false;
		AutoCompleteSearchResultItem autoCompleteSearchResultItem = null;
		
		if(autoCompleteSearchResultList != null){
			
			TestLog.info("[AutoCompleteSearchHelper][validateResultList()] Search Result Size : "+autoCompleteSearchResultList.size());
			
			if(autoCompleteSearchResultList.size() > 0) {
				
				for(int index = 0; index <  autoCompleteSearchResultList.size(); index++){
					
					autoCompleteSearchResultItem = (AutoCompleteSearchResultItem)autoCompleteSearchResultList.elementAt(index);
					
					if(validateResultItem(autoCompleteSearchResultItem, searchString, isStartWith)){
						success = true;
					} else {
						success = false;
						break;
					}
					
				}
				
			} else if (autoCompleteSearchResultList.size() == 0){
				
				if(searchString.equals(" ") || (searchString.indexOf(" ") > -1)){
					success = true;
				} else {
					success = false;
				}
				
			}
			
			
			
		}		
		return success;
	}
}
