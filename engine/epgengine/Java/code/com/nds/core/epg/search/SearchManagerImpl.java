package com.nds.core.epg.search;

import java.util.Vector;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.search.SearchException;
import com.nds.epg.search.SearchFilter;
import com.nds.epg.search.SearchListener;
import com.nds.epg.search.SearchManager;
import com.nds.epg.si.event.EventList;
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.search.AdvanceSearchList;
import com.nds.epg.search.AdvanceSearchListener;

public class SearchManagerImpl extends SearchManager {

	private static final int SEARCH_FAILED = -1;

	private static final int SEARCH_IN_PROGRESS = 2;

	/**
	 * Cached search type to check whether query has been made to get epg info
	 * event list or AZ event list
	 */
	private byte searchType = SearchFilter.SEARCH_TYPE_INVALID;
	
	public static final boolean featureEnabled = true;


        private EventList resultList = null;
        
	/**
	 * Event search listener handler
	 */
	private SearchHandler instanceOfsearchHandler = null;
//[FEATURE_ADVANCE_SEARCH_START]//	
	private AdvanceSearchHandler instanceOfAdvSearchHandler = null;
	private static final int INVALID_NUM_OF_RESULTS = 0;
	private int totalNumberOfAdvSearchResults = INVALID_NUM_OF_RESULTS;
//[FEATURE_ADVANCE_SEARCH_END]//

	/* ******************************************************* */
	/* Event List Search Handler */
	/* ******************************************************* */

	/**
	 * The <code>SearchHandler</code> handles all registrations and
	 * deregistrations with the Native for callbacks related to Event search
	 */
	private class SearchHandler {

		/**
		 * Vector that maintains the notifications for event search events
		 */
		private Vector notifyEventSearchList = null;

		/**
		 * call back method for the native layer. Called when event search is
		 * succesful.
		 */
		public void eventSearchSuccess(final byte status) {

			for (int i = 0; i < notifyEventSearchList.size(); i++) {
				// Notify event search successful
				((SearchListener) notifyEventSearchList.elementAt(i))
						.searchStatus(status);
			}
		}

		/**
		 * Constructor that constructs an event search object
		 */
		public SearchHandler() {
			notifyEventSearchList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling events realted to event
		 * search.
		 */
		public void addSearchListener(final SearchListener listener) {

			if (notifyEventSearchList.size() == 0) {
				natSetSearchCallback(this);
			}

			// add listener object to the list of listeners registered
			if (!notifyEventSearchList.contains(listener)) {
				notifyEventSearchList.addElement(listener);
			}
		}

		/**
		 * Method to de-register the listener for handling events realted to
		 * event search.
		 * 
		 */
		public void removeSearchListener(final SearchListener listener) {

			if (notifyEventSearchList.size() > 0) {

				// remove listener object from the list of listeners registered
				if (notifyEventSearchList.contains(listener)) {
					notifyEventSearchList.removeElement(listener);
				}

				if (notifyEventSearchList.size() == 0) {
					natSetSearchCallback(null);
				}
			}
		}
	}

	/**
	 * This API starts searching for the list of A-Z Events as per the filter
	 * given. Engine notifies the application when the search is complete and
	 * the list of events is ready and the data can be fetched. For this, it is
	 * mandatory for the application to register the SearchListener.
	 * 
	 * @param searchFilter
	 *            search criteria
	 * @throws InvalidParameterException
	 *             when an invalid filter is used
	 * @throws SearchException
	 *             when : a search is initiated before the previous search is
	 *             completed , or when its unable to start the search with the
	 *             given filter
	 * 
	 */
	public void startSearch(final SearchFilter searchFilter)
			throws InvalidParameterException, SearchException {

		int ret = SEARCH_FAILED;

		if (searchFilter == null) {
			throw new InvalidParameterException(0, "Null Search Filter");
		}
		// Commence the event enquiry in native
		ret = natStartSearch(searchFilter);
		switch (ret) {
		case SEARCH_FAILED:
			throw new SearchException(SearchException.SEARCH_FAILED,
					"Unable to search Event");
		case SEARCH_IN_PROGRESS:
			throw new SearchException(
					SearchException.PREVIOUS_SEARCH_NOT_COMPLETE,
					"Previous search is not completed");
		default:
			break;
		}
		resultList = null;
		this.searchType = searchFilter.getSearchType();
	}

	/**
	 * This API stops searching the list of A-Z Events and closes the search
	 * session.
	 * 
	 * @throws SearchException
	 *             when the search session was unable to be stopped.
	 */
	public void stopSearch() throws SearchException {

		int ret = JNI.ERROR;

		ret = natStopSearch();

		if (ret != JNI.OK) {
			throw new SearchException(SearchException.SEARCH_FAILED,
					"stopping search failed");
		}
		this.searchType = SearchFilter.SEARCH_TYPE_INVALID;
//[FEATURE_ADVANCE_SEARCH_START]//
		totalNumberOfAdvSearchResults = INVALID_NUM_OF_RESULTS;
//[FEATURE_ADVANCE_SEARCH_END]//
	}

	/**
	 * Registers the application to receive the notification when the event
	 * search is complete and the data is ready to eb retrieved.
	 * 
	 * @param listener
	 */
	public void registerSearchListener(final SearchListener listener)
			throws InvalidParameterException {

		if (listener != null) {
			if (instanceOfsearchHandler == null) {
				instanceOfsearchHandler = new SearchHandler();
			}
			instanceOfsearchHandler.addSearchListener(listener);
		} else {
			throw new InvalidParameterException(0, "Listener object is null");
		}
	}

	/**
	 * Deregisters the application from recieving the notification from Engine
	 * for event search completion
	 * 
	 * @param listener
	 */
	public void deRegisterSearchListener(final SearchListener listener)
			throws InvalidParameterException {
		if (listener != null) {
			if (instanceOfsearchHandler != null) {
				instanceOfsearchHandler.removeSearchListener(listener);
			}
		} else {
			throw new InvalidParameterException(0, "Listener object is null");
		}
	}

	/**
	 * Gets the list of A-Z events once the search success notification is
	 * received.
	 * 
	 * @see com.nds.epg.si.SIManager#getEventList()
	 */
	public EventList getEventList() throws SearchException {

		if ((this.searchType == SearchFilter.SEARCH_TYPE_EPG_INFO)
				|| (this.searchType == SearchFilter.SEARCH_TYPE_GENRE)) {
			if (resultList == null) {
				resultList = new SearchListImpl();
			}
		} else if (this.searchType == SearchFilter.SEARCH_TYPE_AZ) {
			//[FEATURE_AZ_SEARCH_START]//
			if (featureEnabled) {
				resultList = new AZEventListImpl();
			} else
			//[FEATURE_AZ_SEARCH_END]//
			{
				throw new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_AZ_SEARCH);
			}
		} else {
			throw new SearchException(SearchException.INVALID_SEARCH_TYPE);
		}

		return resultList;
	}

//[FEATURE_ADVANCE_SEARCH_START]//	
	private class AdvanceSearchHandler{
		/**
		 * Vector that maintains the notifications for event search events
		 */
		private Vector notifyAdvanceSearchList = null;

		/**
		 * call back method for the native layer. Called when event search is
		 * succesful.
		 */
		public void advanceSearchSuccess(final byte status,final int resultCount) {

			totalNumberOfAdvSearchResults = resultCount;							
			for (int i = 0; i < notifyAdvanceSearchList.size(); i++) {				

				// Notify event search successful
				((AdvanceSearchListener) notifyAdvanceSearchList.elementAt(i))
						.searchStatus(status,resultCount);
			}
		}

		/**
		 * Constructor that constructs an advance search callback object
		 */
		public AdvanceSearchHandler() {
			notifyAdvanceSearchList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling events realted to advanced
		 * search.
		 * @param listener - listener to be added for advance search
		 */
		public void addAdvanceSearchListener(final AdvanceSearchListener listener) {

			if (notifyAdvanceSearchList.size() == 0) {
				natSetAdvanceSearchCallback(this);
			}
			// add listener object to the list of listeners registered
			if (!notifyAdvanceSearchList.contains(listener)) {
				notifyAdvanceSearchList.addElement(listener);
			}
		}

		/**
		 * Method to de-register the listener for handling events realted to
		 * advanced search.
		 * @param listener -listener to be removed 
		 */
		public void removeAdvanceSearchListener(final AdvanceSearchListener listener) {
			if (notifyAdvanceSearchList.size() > 0) {

				// remove listener object from the list of listeners registered
				if (notifyAdvanceSearchList.contains(listener)) {
					notifyAdvanceSearchList.removeElement(listener);
				}
				//if there are no listeners, clear the entry from the native
				if (notifyAdvanceSearchList.size() == 0) {
					natSetAdvanceSearchCallback(null);
				}
			}
		}
	}
//[FEATURE_ADVANCE_SEARCH_END]//	
	/**
	 * Registers the Listener from the application to send notification 
	 * once the search is completed.
	 * @param listener 
	 * @throws InvalidParameterException
	 **/
	
	public void registerAdvanceSearchListener(final AdvanceSearchListener listener)
	throws InvalidParameterException
	{
//[FEATURE_ADVANCE_SEARCH_START]//		
		if(featureEnabled)
		{
		if(listener!=null){
			if (instanceOfAdvSearchHandler == null){
				instanceOfAdvSearchHandler = new AdvanceSearchHandler();
			}
			instanceOfAdvSearchHandler.addAdvanceSearchListener(listener);
		}else{
			throw new InvalidParameterException(0,"Advance search Listener object null");
			}
		}else
//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}		
	}
	
	/**
	 * Deregisters the Listener that application registered already for search status
	 * @param listener
	 * @throws InvalidParameterException
	 **/
	
	public void deregisterAdvanceSearchListener(final AdvanceSearchListener listener)
	throws InvalidParameterException
	{
//[FEATURE_ADVANCE_SEARCH_START]//		
		if(featureEnabled)
		{
		if(listener!=null){
			if(instanceOfAdvSearchHandler!= null){
				instanceOfAdvSearchHandler.removeAdvanceSearchListener(listener);
			}				
		}else{
			throw new InvalidParameterException(0,"Advance search Listener object null");
			}	
		}else
//[FEATURE_ADVANCE_SEARCH_END]//		
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}		
	}
	
	/**
	 * API to Get the list of search results. Application need to give the offset
	 * from which a list of result is required.The size of list is client configurable
	 * and need to be mentioned in client.h.e.g., if offset =20, then starting from
	 * 20th element, get list of result.
	 * @param offset - offset for total no of results,i.e., point from where to get result
	 * @throws searchException 
	 **/
	public AdvanceSearchList getEventList(final int offset) throws SearchException
	{
//[FEATURE_ADVANCE_SEARCH_START]//		
		if(featureEnabled)
		{
			if((this.searchType >= SearchFilter.SEARCH_TYPE_WORD) && (this.searchType <= SearchFilter.SEARCH_TYPE_START_WORD)) {
				if((offset >= 0) && (offset < totalNumberOfAdvSearchResults)){
					return new AdvanceSearchListImpl(offset);
				}else{
					throw new SearchException(SearchException.RESULT_LIST_CREATION_FAILED,"search results not available or invalid offset");
				}
			}else{
				throw new SearchException(SearchException.INVALID_SEARCH_TYPE);
			}
		}else
//[FEATURE_ADVANCE_SEARCH_END]//		
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}		
	}
	/**
	 * Native method to start the Event search
	 * 
	 * @param searchFilter
	 * @return 0 if success
	 */
	 private static native int natStartSearch(
			SearchFilter searchFilter);

	/**
	 * Native method to stop the Event search
	 * 
	 * @return
	 */
	 private static native int natStopSearch();

	/**
	 * Native method to register the events search callback
	 * 
	 * @param instanceOfSearchHandler
	 */
	 private static native int natSetSearchCallback(
			SearchHandler instanceOfSearchHandler);
//[FEATURE_ADVANCE_SEARCH_START]//		

	/**
	 * Native method to register the Advance search callback
	 * 
	 * @param instanceOfSearchHandler
	 */

	private static native int natSetAdvanceSearchCallback(
			AdvanceSearchHandler instanceOfAdvSearchHandler);
//[FEATURE_ADVANCE_SEARCH_END]//	
}
