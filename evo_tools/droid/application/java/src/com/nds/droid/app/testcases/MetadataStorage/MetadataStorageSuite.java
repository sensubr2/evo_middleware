/**
 * 
 */
package com.nds.droid.app.testcases.MetadataStorage;

import java.util.Hashtable;
import java.util.Vector;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.metadata.AudioLang;
import com.nds.epg.metadata.AwardInfo;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.ContentDRMDetails;
import com.nds.epg.metadata.Credit;
import com.nds.epg.metadata.CriticsReview;
import com.nds.epg.metadata.DRMDetails;
import com.nds.epg.metadata.Genre;
import com.nds.epg.metadata.GroupInfo;
import com.nds.epg.metadata.Keyword;
import com.nds.epg.metadata.Media;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.metadata.SubtitleLang;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;


/**
 * Common functionalities/variables used in the package GSA
 * 
 */
public class MetadataStorageSuite extends Suite implements GlobalSearchListener, XTVEventListener , TimerListener, MetadataRequestListener{

	/*
	 * Wait period for RMD test cases to perform certain operations.
	 */
	public static final int REQUEST_STALL_TIME = 120000;
	public static final int PAGE_SIZE = 5;
	public static final int CLEAR_TIME = 0;
	public static String REGION_ID_DROID = "255";
	//public static String REGION_ID_DROID = "20496";
	public static int STALL_TIME = 120 * 1000;
	public static int TIMER_WAIT_TIME = 60 * 1000;
	public static String CATALOGUE_ID_DROID = "1";
	
	
	int acqCount;

	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private SearchResultItem gsResultsOne;
	private Content content;
	GlobalSearchResultList gsResult;
	public static EventLocator IPeventLocator;
	private TimerManager timerManager;
	IPDiagnostics ipDiagnostics;
	public static XTVManager xtvMgr;
	public static Vector currLocList;
	public static MetadataDescriptor metadataDescriptor;
	public static BaseContent CMDCbaseContent;
	
	private boolean recordedResult;
	private boolean retrieveInitiated;
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.droid.framework.testapp.Suite#init(com.nds.droid.framework.testapp
	 * .TestCaseParam)
	 */
	public void init(TestCaseParam param) {

		System.out.println("Init suite started");
		
		timerManager = new TimerManager();
		currLocList = new Vector();
		sortCriteria = new SortCriteria();
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		xtvMgr = XTVManager.getInstance();
		
		gsFilter.setMaxResults(1000);
		gsFilter.setRegionId(REGION_ID_DROID);
		gsFilter.setCatalogueId(Integer.parseInt(CATALOGUE_ID_DROID));
		gsFilter.setSearchField(SearchFields.TITLE);
		gsFilter.setLanguage(4, ISO639Lang.English);
		gsFilter.setString("Assets_Trailer110990",GlobalSearchFilter.SEARCH_START_STRING);
		gsFilter.setSource(SourceType.VOD);
		
		 
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		
		try{
			
			RecordHelper recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(null, this);
			timerManager.registerTimerListener(this);
			timerManager.setWaitTime(TIMER_WAIT_TIME); //1 minute
			stall(STALL_TIME);
			
		} catch (InvalidParameterException e1) {
			System.out.println("init(): InvalidParameterException: "
				+ e1.getMessageId());
		}
		
		
		 		
		System.out.println("Init suite end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.Suite#unInit()
	 */
	public void unInit() {
		
		
		System.out.println(" unInit  of suite started");
		
		try {
			xtvMgr.cancelXTVEvent((XTVEventLocator)currLocList.elementAt(0), CancelOption.DELETE);
		} catch (InvalidParameterException e1) {
			System.out.println("InvalidParameterException" + e1.getMessage() );
			e1.printStackTrace();
		} catch (BookingException e1) {
			System.out.println("BookingException" + e1.getMessage() );
		}
		

		
		if(gsProvider != null){
			try {
				gsProvider.dispose();
				
			} catch (GlobalSearchException e) {
				System.out.println("GlobalSearchException raised: while search dispose"
						+ e.getMessageId());
			}
		}
		
		timerManager.deRegisterTimerListener(this);
		currLocList.destroy();
		
		xtvMgr = null;
		ipDiagnostics = null;
		timerManager= null;
		IPeventLocator = null;
		sortCriteria = null;	
		timerManager = null;
		gsFilter = null;
		gsManager = null;
		gsProvider = null;
		gsResult = null;
		gsResultsOne = null;
		currLocList = null;
		content = null;
		
		System.out.println(" unInit  of suite end");
		
	}

	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		System.out.println("onGlobalSearchClose : callback");
		stall(CLEAR_TIME);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		System.out.println("onGlobalSearchError : callback");
		printGlobalSearchErroStatus(status);
		stall(CLEAR_TIME);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		System.out.println("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		
		XTVEventLocator currLoc = null;
		System.out.println("onGlobalSearchRetrieval : callback");

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			recordedResult = true;
		} catch (GlobalSearchException e) {
			System.out.println("GlobalSearchException : while getting results"
					+ e.getMessageId());
			recordedResult = false;
		}

		if (recordedResult == true) {
			System.out.println("gsResult : size" + gsResult.size());
			int n;
			boolean isPDLavail = false;
			if(gsResult.size() >10)
			n=10;
			else
			n= gsResult.size();
			
			for (int i = 0; i < n; i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				if(gsResultsOne !=null){
					content = gsResultsOne.getContent();
					if((content.getSource() != ContentSourceType.TYPE_VOD) ){
						continue;
					}
					isPDLavail = true;
					System.out.println("CurrentIndex: " + gsResult.getCurrentIndex());
					
					currLoc = bookPDLevent(gsResultsOne);
					
					
					
					Event event = null;
	
					event = (IPEvent) content;
					IPeventLocator = event.getEventLocator();
					storeAllAssetProperties(IPeventLocator);
					
					String eventName = event.getEventName();
					System.out.println("eventName: " + eventName);
	
					
					IPeventLocator = event.getEventLocator();
					System.out.println("IP eventLocator of the " + i + "element" +  IPeventLocator.toString()); //  For CMDC query
					System.out.println("XTV eventLocator of the " + i + "element" +  currLoc.toString()); // For XTV query
						
					break; // For testing only one booked event
				}
			}
			if(!isPDLavail){
				
				System.out.println("PDL asset not available");				
			}

		}
		/* Got the retrlieve success notification. Stop the timer. */
		//stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		//System.out.println("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			System.out.println("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			System.out.println("SEARCH INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			System.out.println("SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {

			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					System.out.println("onGlobalSearchStart: getPage() totalResultCount is :  "
									+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(5);

					globalSearchProvider.retrievePage(retrievalConfig);

					retrieveInitiated = true;
					System.out.println("onGlobalSearchStart : retrive sucess "
							+ retrieveInitiated);
					stall(60 * 1000);

				} catch (GlobalSearchException e) {
					System.out.println("onGlobalSearchStart: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}
			} else {
				System.out.println("onGlobalSearchStart :Globlas search provider is null");
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		System.out.println("onGlobalSearchStop : callback");
	}
	public XTVEventLocator bookPDLevent(SearchResultItem gsResult) {
	 XTVEventLocator currLoc = null;
		System.out.println("Inside bookPDLevent");
		
		if (gsResult != null) {
			System.out.println("Is Collapsed: " + gsResult.isCollapsed());
			System.out.println("Result Attributes: " + gsResult.getAttributes());
			System.out.println("Relevency Score: " + gsResult.getRelevancyScore());
			System.out.println("Content: " + gsResult.getContent());

			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				System.out.println("Content Source: " + content.getSource());

				System.out.println("ContentSourceType PDL");
					
					IPEvent ipEvent = (IPEvent) content;
					
					try {
						
						currLoc = addXTVBooking(ipEvent, BookingType.CONTENT_DOWNLOAD); // XTV query
						stall(REQUEST_STALL_TIME); // Stalling for 2 mintues to start download
						
						
					} catch (InvalidParameterException e) {
						
						System.out.println("InvalidParameterException " + e.getMessage());
					} catch (BookingException e) {
						
						System.out.println("BookingException " + e.getMessage());
					} catch (ConflictException e) {
						
						System.out.println("ConflictException " + e.getMessage());
					}
					
					
					System.out.println("Added PDL to booking. Stall for 2 minutes");
					//stall(REQUEST_STALL_TIME);
					
				

			}
		} else {
			System.out.println("NULL SearchResultItem");
			
		}
		return currLoc;
	}

	
	/**
	 * Method to print Search Error compare SourceAndResultSame
	 * 
	 * @param status
	 *            :SearchStatus
	 */

	public static void printGlobalSearchErroStatus(int status) {

		System.out.println("Error status  " + status);
		switch (status) {
		case SearchStatus.FAILED:
			System.out.println("onSearchError: Search FAILED");
			break;
		case SearchStatus.INTERRUPTED:
			System.out.println("onSearchError: Search INTERRUPTED");
			break;
		case SearchStatus.TIMEDOUT:
			System.out.println("onSearchError: Search TIMEDOUT");
			break;
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			System.out.println("onSearchError: Search TIMEDOUT_STOP_FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			System.out.println("onSearchError: Search DISPOSE_FAILED");
			break;
		case SearchStatus.RETRIEVAL_FAILED:
			System.out.println("onSearchError: Search RETRIEVAL_FAILED");
			break;
		case SearchStatus.RETRIEVAL_INSUFFICIENT:
			System.out.println("onSearchError: Search RETRIEVAL_INSUFFICIENT");
			break;
		case SearchStatus.STOP_FAILED:
			System.out.println("onSearchError: Search STOP_FAILED");
			break;
		case SearchStatus.EXPAND_RESULT_FAILED:
			System.out.println("onSearchError: Search EXPAND_RESULT_FAILED");
			break;
		}

	}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		System.out.println("  recordNotification  type " + type + " and reason "
				+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			System.out.println("Download has been started");
		}

		
	}
	
	
	public static boolean printGenre(Genre genre, Genre cmdcGenre) {
		System.out.println("Displaying Genre details--->");
		if (genre != null & cmdcGenre != null && genre.getCategory() != null && cmdcGenre.getCategory() !=null) {
			{
				
				System.out.println(genre.getCategory().getCategory());
				System.out.println(cmdcGenre.getCategory().getCategory());
			/*if(genre.getCategory().getCategory() !=  cmdcGenre.getCategory().getCategory())
				return false;*/
				System.out.println(genre.getCategory().getCategoryMask());
				System.out.println(cmdcGenre.getCategory().getCategoryMask());
			/*if(genre.getCategory().getCategoryMask() !=  cmdcGenre.getCategory().getCategoryMask())
				return false;*/
				System.out.println(genre.getName());
				System.out.println(cmdcGenre.getName());
			/*if(!(genre.getName().equals(cmdcGenre.getName())))
				return false;*/
			}
			
			return true;
		}
		else
			return false;
	}

	/**
	 * Method to display the CreditList details.
	 * 
	 * @param creditList
	 *            CreditList object.
	 */
	public static boolean printGenreList(MetadataList genreList, MetadataList cmdcgenreList) {
		System.out.println("Displaying GenreList details--->");
		if (genreList != null && cmdcgenreList !=null) {
			System.out.println("ListSize: " + genreList.size());
			if (genreList.size() == cmdcgenreList.size() ) {
				for (int count = 0; count < genreList.size(); count++) {
					System.out.println("Genre Item[" + count + "]--->");
					if(!printGenre((Genre) genreList.get(count), (Genre) cmdcgenreList.get(count)))
						return false;
					System.out.println("Continuing");
				}
				return true;
			}
			else 
				return false;
		}
		else
			return false;
	}

	
	public void waitTimeComplete() {
		
		System.out.println("Inside waitTimeComplete()");
		
		int connectionStatus = 0;
		boolean ipAcquired = false;
	
		try {
			ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
			connectionStatus = ipDiagnostics.getIPConnectionStatus();
		} catch (IPException e) {
			
			System.out.println("IPException:" + e.getExceptionId());
		}
        System.out.println("[ToolDemoSuite][waitTimeComplete()] ConnectionStatus: "+ connectionStatus);

        if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
              ipAcquired = true;
              System.out.println("[waitTimeComplete()] ConnectionStatus IPAcquired");
        }
        
        if (ipAcquired == true) {
        	
    			try {
    				
    				gsManager = GlobalSearchManager.getInstance();
    				gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria,
    						this); // wait for 3 minutes
    				gsProvider.startSearch();
    				stall(30 * 1000);
    				System.out.println("start search ");
    			} catch (GlobalSearchException e) {
    				System.out.println("GlobalSearchException  raised: While search start "
    					+ e.getMessageId());
    			}
              
              
        } else if (acqCount <= 10) {
        	System.out.println("Not Acquired IP. Waiting...");
              stall(STALL_TIME);
              timerManager.setWaitTime(TIMER_WAIT_TIME);
              acqCount++;
        }
        System.out.println("End waitTimeComplete()");
	}

public XTVEventLocator addXTVBooking(Event event, int epgBookingType)throws InvalidParameterException, BookingException,ConflictException {
		
			XTVEventLocator currLoc = null;
						
			System.out.println("[MetadataStorageSuite][addXTVBooking()] called ");
				
			if (event == null) {
				System.out.println("[MetadataStorageSuite][addXTVBooking()] event null");
				throw (new InvalidParameterException(0, "Event is null"));
			}
				
			System.out.println("[MetadataStorageSuite][addXTVBooking()] called : "
						+ event.getEventName());
			System.out.println(" [MetadataStorageSuite][addXTVBooking()] Current time = "
						+ EPGTime.getUTCCurrentTime());
			System.out.println(" [MetadataStorageSuite][addXTVBooking()] Event start time = "
						+ event.getEventStartTime());
			BookingOptions options = BookingOptions
							.getBookingOptions(epgBookingType);
				
			currLoc = (XTVEventLocator) xtvMgr.addEventBooking(event, options);
			currLocList.addElement(currLoc);
				
			if (currLoc != null) {
				if (hasRecordConflicts(currLoc)) {
					System.out.println(" [MetadataStorageSuite][addXTVBooking()] Conflict happend ");
					throw new ConflictException(0, "conflict happened");
				} else {
					xtvMgr.commitEventBooking(currLoc,
							BookingCommitOptions.IGNORE_ALL_CONFLICT);
					System.out.println(" [MetadataStorageSuite][addXTVBooking()] Event booked ");
				}
			}
			
			return currLoc;


	}


	private boolean hasRecordConflicts(XTVEventLocator currLoc) throws InvalidParameterException,
	ConflictException {

		int checkConflict = 0;
		boolean isConflictHappen = false;
		
		System.out.println(" [MetadataStorageSuite][hasRecordConflicts()] called ");
		ResourceConflictManager conMgr = ResourceConflictManager.getInstance();
		checkConflict = conMgr.checkConflict(currLoc,
			ResourceConflictManager.MASK_ALL);
		
		if (0 != checkConflict) {
		isConflictHappen = true;
		} else {
		isConflictHappen = false;
		}
		System.out.println(" [MetadataStorageSuite][hasRecordConflicts()] isConflictHappen = "
					+ isConflictHappen);
		return isConflictHappen;
	}
	

	
	/**
	 * Method to display the Credit details.
	 * 
	 * @param credit
	 *            Credit object.
	 */
	public static boolean printCredits(Credit credit, Credit cmdcCredit) {
		System.out.println("Displaying Credit details--->");
		if (credit != null && cmdcCredit !=null) {
			{
			System.out.println("both Credit not null ");
			System.out.println(cmdcCredit.getType());
			System.out.println(credit.getType());
			/*if(credit.getType() != cmdcCredit.getType()){
				System.out.println("getType false ");
				return false;
			}*/
			System.out.println(credit.getPersonTitle());
			System.out.println(cmdcCredit.getPersonTitle());
			/*if(!(credit.getPersonTitle().equals(cmdcCredit.getPersonTitle()))){
				System.out.println("getPersonTitle false ");
				return false;
			}*/
			
			System.out.println(credit.getPersonGivenName());
			System.out.println(cmdcCredit.getPersonGivenName());
			
			/*if(!(credit.getPersonGivenName().equals(cmdcCredit.getPersonGivenName()))){
				System.out.println("getPersonGivenName false ");
				return false;
			}*/
			
			System.out.println(credit.getPersonFamilyName());
			System.out.println(cmdcCredit.getPersonFamilyName());
			/*if(!(credit.getPersonFamilyName().equals(cmdcCredit.getPersonFamilyName()))){
				System.out.println("getPersonFamilyName false ");
				return false;
			}*/
			
			System.out.println(credit.getOrganisationName());
			System.out.println(cmdcCredit.getOrganisationName());
			
			/*if(!(credit.getOrganisationName().equals(cmdcCredit.getOrganisationName()))){
				System.out.println("getOrganisationName false ");
				return false;
			}*/
			}
			
			System.out.println("returning true ");
			return true;
		}
		else
		{
			System.out.println("one Credit ARE NULL");
			return false;
		}
	}

	/**
	 * Method to display the CreditList details.
	 * 
	 * @param creditList
	 *            CreditList object.
	 */
	public static boolean printCreditList(MetadataList creditList, MetadataList cmdcCreditList) {
		System.out.println("Displaying CreditList details--->");
		if (creditList != null && cmdcCreditList !=null) {
			System.out.println("ListSize: " + creditList.size());
			if (creditList.size() == cmdcCreditList.size()) {
				for (int count = 0; count < creditList.size(); count++) {
					System.out.println("Credit Item[" + count + "]--->");
					if(!printCredits((Credit) creditList.get(count), (Credit) cmdcCreditList.get(count)))
						return false;
					System.out.println("Continuing");
				}
				return true;
			}
			else return false;
		}
		else
			return false;
	}
	
	/**
	 * Method to display the Media details.
	 * 
	 * @param media
	 *            Media object.
	 */
	public static void printMedia(Media media) {
		
		System.out.println("Displaying Media details--->");
		System.out.println("MediaType: " + media.getType());
		System.out.println("MediaUri: " + media.getUri());
			
		
	}

	/**
	 * Method to display the MediaList details.
	 * 
	 * @param mediaList
	 *            CreditList object.
	 */
	public static void printMediaList(MetadataList mediaList) {
		System.out.println("Displaying MediaList details--->");
		if (mediaList != null) {
			System.out.println("ListSize: " + mediaList.size());
			if (mediaList.size() > 0) {
				for (int count = 0; count < mediaList.size(); count++) {
					System.out.println("Media Item[" + count + "]--->");
					printMedia((Media) mediaList.get(count));
				}
			}
		}
	}
	

	/**
	 * Method to display and return the Poster details
	 * 
	 * @param media
	 *            Media object.
	 */
	public static boolean printAndGetImageStatus(Media media) {
		int mediatype;
		boolean isImage = false;
		
		System.out.println("printAndGetImageStatus--->");
		mediatype = media.getType();
		String mediauri = media.getUri();
		System.out.println("MediaType: " + mediatype);
		System.out.println("MediaURI: " + mediauri);
		
	
		    
		if(mediatype == Media.POSTER || mediatype == Media.BOX_COVER || mediatype == Media.CHANNEL_LOGO || mediatype == Media.THUMBNAIL){
			
	            System.out.println("It's an image");
	        	isImage = true;
	        }
	        else{ 
	            System.out.println("It's NOT an image");
	            isImage = false;
	        }
		
			
		return isImage;
		
	}

	/**
	 * Method to display and return the Poster details
	 * 
	 * @param mediaList
	 *            CreditList object.
	 */
	public static boolean printAndGetImageListStatus(MetadataList mediaList) {
		boolean isImage = false;
		System.out.println("printAndGetImageListStatus--->");
		if (mediaList != null) {
			System.out.println("ListSize: " + mediaList.size());
			if (mediaList.size() > 0) {
				for (int count = 0; count < mediaList.size(); count++) {
					System.out.println("Media Item[" + count + "]--->");
					isImage = printAndGetImageStatus((Media) mediaList.get(count));
				}
			}
		}
		return isImage;
	}
	
	/**
	 * Method to display the AudioLang details.
	 * 
	 * @param audioLang
	 *            AudioLang object.
	 */
	public static boolean printAudioLang(AudioLang audioLang, AudioLang cmdcAudioLang ) {
		System.out.println("Displaying AudioLang details--->");
		if (audioLang != null && cmdcAudioLang != null) {
			System.out.println("Audio Language: " + audioLang.getAudioLang());
			if(audioLang.getAudioLang().equals(cmdcAudioLang.getAudioLang()))
				return true;
			else
				return false;
		}
		else
			return false;
	}

	/**
	 * Method to display the AudioLangList details.
	 * 
	 * @param audioLangList
	 *            AudioLangList object.
	 */
	public static boolean printAudioLangList(MetadataList audioLangList, MetadataList cmdcAudioLangList) {
		System.out.println("Displaying AudioLangList details--->");
		if (audioLangList != null && cmdcAudioLangList != null) {
			System.out.println("ListSize: " + audioLangList.size());
			System.out.println("cmdcListSize: " + cmdcAudioLangList.size());
			if (audioLangList.size()  == cmdcAudioLangList.size()) {
				for (int count = 0; count < audioLangList.size(); count++) {
					System.out.println("AudioLang Item[" + count + "]--->");
					if(!printAudioLang((AudioLang) audioLangList.get(count), (AudioLang) cmdcAudioLangList.get(count)))
						return false;
				}
				return true;
			}
			else
				return false;
		}
		else
			return false;
	}
	
	
	/**
	 * Method to display the SubtitleLang details.
	 * 
	 * @param subtitleLang
	 *            SubtitleLang object.
	 */
	public static boolean printSubtitleLang(SubtitleLang subtitleLang, SubtitleLang cmdcSubtitleLang) {
		System.out.println("Displaying SubtitleLang details--->");
		if (subtitleLang != null && cmdcSubtitleLang !=null) {
			System.out.println("Sub title language: "
					+ subtitleLang.getSubtitleLang()+ "CMDC:" + subtitleLang.getSubtitleLang());
			if(subtitleLang.getSubtitleLang().equals(cmdcSubtitleLang.getSubtitleLang()))
				return true;
			else 
				return false;
			
		}
		else
			return false;
	}

	/**
	 * Method to display the SubtitleLangList details.
	 * 
	 * @param subtitleLangList
	 *            SubtitleLangList object.
	 */

	public static boolean printSubtitleLangList(MetadataList subtitleLangList, MetadataList cmdcSubtitleLangList) {
		System.out.println("Displaying SubtitleLangList details--->");
		if (subtitleLangList != null && cmdcSubtitleLangList != null) {
			System.out.println("ListSize: " + subtitleLangList.size());
			if (subtitleLangList.size() == cmdcSubtitleLangList.size()) {
				for (int count = 0; count < subtitleLangList.size(); count++) {
					System.out
							.print("SubtitleLangList Item[" + count + "]--->");
					if(!printSubtitleLang((SubtitleLang) subtitleLangList.get(count),(SubtitleLang) subtitleLangList
							.get(count) ))
						return false;
				}
				return true;
			}
			else
				return false;
		}
		else
			return false;
	}
	
	

	/**
	 * Method to display the DRMDetails details.
	 * 
	 * @param drmFlags
	 *            DRMDetails object.
	 */
	public static void printDRMDetails(DRMDetails drmDetails) {
		System.out.println("Displaying DRMDetails details--->");
		if (drmDetails != null) {
			System.out.println("isIPPV: " + drmDetails.isIPPV());
			System.out.println("isOPPV: " + drmDetails.isOPPV());
			System.out.println("isSubscription: " + drmDetails.isSubscription());
			System.out.println("isFree: " + drmDetails.isFree());
			System.out.println("Price: " + drmDetails.getPrice());
			System.out.println("CurrencySymbol: " + drmDetails.getCurrencySymbol());
			System.out.println("isISU: " + drmDetails.isISU());
			System.out.println("rentalDuration: " + drmDetails.getRentalDuration());
		}
	}

	/**
	 * Method to display the ContentDRMDetails details.
	 * 
	 * @param contentDrmDetails
	 *            DRMDetails object.
	 */
	public static void printContentDRMFlags(ContentDRMDetails contentDrmDetails) {
		System.out.println("Displaying ContentDRMDetails details--->");
		if (contentDrmDetails != null) {
			printDRMDetails(contentDrmDetails.getDRMDetails());
			System.out.println("OfferEndDateTime: "
					+ contentDrmDetails.getOfferEndDateTime());
		}
	}
	
	
	/**
	 * Method to display the CriticsReview details.
	 * 
	 * @param criticsReview
	 *            CriticsReview object.
	 */
	public static boolean printCriticsReview(CriticsReview criticsReview, CriticsReview cmdcCriticsReview) {
		System.out.println("Displaying CriticsReview details--->");
		if (criticsReview != null && cmdcCriticsReview != null) {
			System.out.println("Critics Review: " + criticsReview.getCriticsReview());
			if(criticsReview.getCriticsReview().equals(cmdcCriticsReview.getCriticsReview()))
				return true;
			else
				return false;
		}
		else
			return false;
	}

	/**
	 * Method to display the CriticsReviewList details.
	 * 
	 * @param criticsReviewList
	 *            CriticsReviewList object.
	 */

	public static boolean printCriticsReviewList(MetadataList criticsReviewList, MetadataList cmdcCriticsReviewList) {
		System.out.println("Displaying CriticsReviewList details--->");
		if (criticsReviewList != null && cmdcCriticsReviewList != null) {
			System.out.println("ListSize: " + criticsReviewList.size());
			if (criticsReviewList.size() == cmdcCriticsReviewList.size()) {
				for (int count = 0; count < criticsReviewList.size(); count++) {
					System.out.println("CriticsReview Item[" + count + "]--->");
					if(!printCriticsReview((CriticsReview) criticsReviewList
							.get(count), (CriticsReview) cmdcCriticsReviewList
							.get(count)))
						return false;
				}
				return true;
			}
			else
				return false;
		}
		else
			return false;
	}
	
	
	
	/**
	 * Method to display the AwardInfo details.
	 * 
	 * @param awardInfo
	 *            AwardInfo object.
	 */
	public static boolean printAwardInfo(AwardInfo awardInfo,AwardInfo cmdcAwardInfo) {
		System.out.println("Displaying AwardInfo details--->");
		if (awardInfo != null && cmdcAwardInfo != null) {
			System.out.println("Award Info: " + awardInfo.getAwardInfo());
			if( awardInfo.getAwardInfo().equals(cmdcAwardInfo.getAwardInfo()))
				return true;
			else
				return false;
		}
		else
			return false;
	}

	/**
	 * Method to display the AwardInfoList details.
	 * 
	 * @param awardInfoList
	 *            AwardInfoList object.
	 */
	public static boolean printAwardInfoList(MetadataList awardInfoList, MetadataList cmdcAwardInfoList) {
		System.out.println("Displaying AwardInfoList details--->");
		if (awardInfoList != null && cmdcAwardInfoList != null) {
			System.out.println("ListSize: " + awardInfoList.size());
			if (awardInfoList.size() == cmdcAwardInfoList.size()) {
				for (int count = 0; count < awardInfoList.size(); count++) {
					System.out.println("AwardInfo Item[" + count + "]--->");
					if(!printAwardInfo((AwardInfo) awardInfoList.get(count), (AwardInfo) cmdcAwardInfoList.get(count)))
							return false;
				}
				return true;
			}
			else
				return false;
		}
		else
			return false;
	}

	
	/**
	 * Method to display the Keyword details.
	 * 
	 * @param keyword
	 *            Keyword object.
	 */
	public static boolean printKeyword(Keyword keyword, Keyword cmdcKeyword) {
		System.out.println("Displaying Keyword details--->");
		if (keyword != null && cmdcKeyword != null) {
			System.out.println("Key word: " + keyword.getKeyword());
			if(keyword.getKeyword().equals(cmdcKeyword.getKeyword()))
				return true;
			else
				return false;
		}
		return true;
	}

	/**
	 * Method to display the KeywordList details.
	 * 
	 * @param keywordList
	 *            KeywordList object.
	 */
	public static boolean printKeywordList(MetadataList keywordList, MetadataList cmdcKeywordList) {
		System.out.println("Displaying KeywordList details--->");
		if (keywordList != null && cmdcKeywordList != null) {
			System.out.println("ListSize: " + keywordList.size());
			if (keywordList.size() == cmdcKeywordList.size()) {
				for (int count = 0; count < keywordList.size(); count++) {
					System.out.println("Keyword Item[" + count + "]--->");
					if(!printKeyword((Keyword) keywordList.get(count), (Keyword) keywordList.get(count)))
						return false;
						
				}
				return true;
			}
			else
				return false;
		}
		else
			return false;
	}
	
	
	
	public static int getBookedPDLEventSize() {
		
		//XTVEventLocator eventLocator = null;
		
		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.CONTENT_DOWNLOAD_ALL);
		XTVEventList xtvEventList = null;
		try {
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_DOWNLOADED_FIRST);
		} catch (InvalidParameterException e) {
			System.out.println("[MetadataStorageSuite][getBookedPDLSize()] InvalidParameterException");
		} catch (BookingException e) {
			System.out.println("[MetadataStorageSuite][getBookedPDLSize()] BookingException");
		}

		if ((xtvEventList == null) || (xtvEventList.size() <= 0)) {
			System.out.println("[MetadataStorageSuite][getBookedPDLSize()] Booked event list size is zero");
		}


		return xtvEventList.size();

	}

	
	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		System.out.println("Got xtvEventNotification  : ");
		System.out.println("Event Lacator : "+eventLocator);
				
		 if(type == XTVEventNotificationType.BOOKED){
			 System.out.println("BOOKED  : ");
			 //currLocList.addElement(eventLocator);
			 
			 //System.out.println("BOOKED  : ");
		 }
		 else if(type == XTVEventNotificationType.CANCELED){
				 System.out.println("The above Event booking was CANCELLED");
			 
		 }
		 else if(type == XTVEventNotificationType.UPDATED){
			 System.out.println("The above Event booking was UPDATED");
		 
		 }
		 
		
	}
	
	public void storeAllAssetProperties(EventLocator currLoc){
		
		
		System.out.println("[MetadataStorageSuite] Inside storeAllAssetProperties:");
		
		MetadataManager manager = null;

		RequestInfo requestInfo = null;

		Hashtable hashtable = null;

		MetadataRequest metadataRequest = null;

		ParamBag paramBag = null;

		int[] paramArr  = new int[13];
		
		try {
			System.out.println("0 ");
			manager = MetadataManager.getInstance();
			System.out.println("1 ");
			requestInfo = manager.createRequestInfo();
			System.out.println("2 ");
			hashtable = new Hashtable();
			System.out.println("3 ");
			
			
			hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					currLoc); //TODO Simbu: XTV query current locator
			System.out.println("4");
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					MetadataStorageSuite.CATALOGUE_ID_DROID);
			System.out.println("5 ");
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					MetadataStorageSuite.REGION_ID_DROID );
			System.out.println("6 ");
			paramArr = new int[13];
			System.out.println("6.25");
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
			paramArr[3] = MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS;
			paramArr[4] = MetadataPropertyType.PROPERTY_MEDIA_LIST;
			paramArr[5] = MetadataPropertyType.PROPERTY_GENRE_LIST;
			paramArr[6] = MetadataPropertyType.PROPERTY_WEBKEY_LIST;
			paramArr[7] = MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST;
			paramArr[8] = MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST;
			paramArr[9] = MetadataPropertyType.PROPERTY_CRITICS_REVIEW_LIST;
			paramArr[10] = MetadataPropertyType.PROPERTY_AWARD_INFO_LIST;
			paramArr[11] = MetadataPropertyType.PROPERTY_MARKETING_MESSAGE;
			paramArr[12] = MetadataPropertyType.PROPERTY_KEYWORD_LIST;
			System.out.println("6.5");
			paramBag = manager.createParamBag(paramArr);
			System.out.println("7 ");

			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
			System.out.println("8 ");
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			System.out.println("9 ");
			metadataRequest.registerMetadataRequestListener(this);
			System.out.println("10 ");
			metadataRequest.send();
			stall(5000);
			
		} catch (IllegalArgumentException e) {
			System.out.println("IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e1) {
			System.out.println("MetadataException " + e1.getMessage());
		}catch(Exception e2){
			System.out.println("Exception " + e2.getMessage());
		}
		
		System.out.println("[MetadataStorageSuite] Exiting  storeAllAssetProperties:");
	}

	
	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		// TODO Auto-generated method stub

		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;
		System.out.println("notifyMetadataResponse(): statusEvent: "
				+ statusEvent);
		if (statusEvent != null) {
			reqStatus = statusEvent.getRequestStatus();
		}

		if (reqStatus != null) {
			switch (reqStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				// Get the metadatadescriptor list.
				mdList = statusEvent.getDescriptorList();

				if (mdList != null) {
					System.out.println("notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);
						try {
							CMDCbaseContent = (BaseContent) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
														
						} catch (IllegalArgumentException e) {
							System.out.println(" IllegalArgumentException "
											+ e.getMessage());
							
						} catch (MetadataException e) {
							System.out.println(" MetadataException "
									+ e.getMessageId());
						}
					}	
				}
						
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				System.out.println("\n\n\n CANNOT GET CMDC PROPERTIES.ALL TEST CASES WILL FAIL! Status:"
								+ reqStatus.getStatus() + "\n\n\n");
				break;
			}
		}
		
		//stall(0);
	
	}
	
public static XTVEventLocator getDownloadedPDLEventLocator() {
		
		XTVEventLocator eventLocator = null;
		
		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.CONTENT_FULLY_DOWNLOADED_AND_FAILED);
		XTVEventList xtvEventList = null;
		try {
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_DOWNLOADED_FIRST);
		} catch (InvalidParameterException e) {
			System.out.println("[MetadataStorageSuite][getBookedPDLEventLocator()] InvalidParameterException");
		} catch (BookingException e) {
			System.out.println("[MetadataStorageSuite][getBookedPDLEventLocator()] BookingException");
		}

		if ((xtvEventList == null) || (xtvEventList.size() <= 0)) {
			System.out.println("[MetadataStorageSuite][getBookedPDLEventLocator()] recorded event list size is zero");
			return null;
		}

		else {
			System.out.println("recorded event list size:" +  xtvEventList.size());
			eventLocator = (XTVEventLocator) xtvEventList
					.getEventLocatorAt(0);
		}

		return eventLocator;

	}



public static void printGroupInfo(GroupInfo grpInfo) {
	TestLog.info("Displaying GroupInfo details--->");
	if (grpInfo != null) {
		TestLog.info("SeriesId: " + grpInfo.getId());
		TestLog.info("Parent Locator: " + grpInfo.getParentLocator());
		TestLog.info("GroupType: " + grpInfo.getType());
		TestLog.info("EpisodeTitle: " + grpInfo.getEpisodeTitle());
		TestLog.info("SeasonNumber: " + grpInfo.getSeasonNumber());
		TestLog.info("EpisodeNumber: " + grpInfo.getEpisodeNumber());
		TestLog.info("MemberCount: " + grpInfo.getMemberCount());
	}
}

public static void printBaseContent(BaseContent baseContent) {
	TestLog.info("Displaying BaseContent details--->");
	if (baseContent != null) {
		/* TestLog.info("ContentId: " + baseContent.getContentId()); */
		TestLog.info("Content type: " + baseContent.getType());

		TestLog.info("Locator : " + baseContent.getLocator());
		
		
		TestLog.info("isAdult: " + baseContent.isAdult());
		TestLog.info("ContentSource: " + baseContent.getSource());
		/*
		 * TestLog.info("ContentInstanceId: " +
		 * baseContent.getInstanceId());
		 */TestLog.info("EventId: " + baseContent.getEventId());
		TestLog.info("ParentalRating: " + baseContent.getParentalRating());
		TestLog.info("ContentTitle: " + baseContent.getTitle());
		TestLog.info("GroupInfo: " + baseContent.getGroupInfo());
		TestLog.info("Service: " + baseContent.getService());
		TestLog.info("ContentDuration: " + baseContent.getDuration());
		TestLog.info("ContentStartTime: " + baseContent.getStartTime());
		TestLog.info("StarRating: " + baseContent.getStarRating());
		TestLog.info("AudioType: " + baseContent.getAudioType());
		TestLog.info("AspectRatio: " + baseContent.getAspectRatio());
		TestLog.info("VideoFormat: " + baseContent.getVideoFormat());
		TestLog
				.info("EndAvailibility: "
						+ baseContent.getEndAvailibility());
		TestLog.info("ProductionYear: " + baseContent.getProductionYear());
		TestLog.info("ProductionLocation: "
				+ baseContent.getProductionLocation());
		TestLog.info("isCatchup: " + baseContent.isCatchup());
		printGroupInfo(baseContent.getGroupInfo());
	}
}


public static void printCredits(Credit credit) {
	TestLog.info("Displaying Credit details--->");
	if (credit != null) {
		TestLog.info("CreditType: " + credit.getType());
		TestLog.info("PersonTitle: " + credit.getPersonTitle());
		TestLog.info("PersonGivenName: " + credit.getPersonGivenName());
		TestLog.info("PersonFamilyName: " + credit.getPersonFamilyName());
		TestLog.info("OrganisationName: " + credit.getOrganisationName());
		// Media List.
		try {
			printMediaList(credit.getMediaList());
		} catch (MetadataException e) {
			TestLog.info("Getting the Media List failed.");
		}
	}
}

public static void printCreditList(MetadataList creditList) {
	TestLog.info("Displaying CreditList details--->");
	if (creditList != null) {
		TestLog.info("ListSize: " + creditList.size());
		if (creditList.size() > 0) {
			for (int count = 0; count < creditList.size(); count++) {
				TestLog.info("Credit Item[" + count + "]--->");
				printCredits((Credit) creditList.get(count));
			}
		}
	}
}
	

public static void printGenre(Genre genre) {
	TestLog.info("Displaying Genre details--->");
	if (genre != null) {
		TestLog.info("Category: " + genre.getCategory());
		if (genre.getCategory() != null) {
			TestLog.info("CategoryValue: "
					+ genre.getCategory().getCategory());
			TestLog.info("CategoryMask: "
					+ genre.getCategory().getCategoryMask());
		}
		TestLog.info("GenreName: " + genre.getName());
	}
}

public static void printGenreList(MetadataList genreList) {
	TestLog.info("Displaying GenreList details--->");
	if (genreList != null) {
		TestLog.info("ListSize: " + genreList.size());
		if (genreList.size() > 0) {
			for (int count = 0; count < genreList.size(); count++) {
				TestLog.info("Genre Item[" + count + "]--->");
				printGenre((Genre) genreList.get(count));
			}
		}
	}
}


public static void printAwardInfo(AwardInfo awardInfo) {
	TestLog.info("Displaying AwardInfo details--->");
	if (awardInfo != null) {
		TestLog.info("Award Info: " + awardInfo.getAwardInfo());
	}
}


public static void printAwardInfoList(MetadataList awardInfoList) {
	TestLog.info("Displaying AwardInfoList details--->");
	if (awardInfoList != null) {
		TestLog.info("ListSize: " + awardInfoList.size());
		if (awardInfoList.size() > 0) {
			for (int count = 0; count < awardInfoList.size(); count++) {
				TestLog.info("AudioLang Item[" + count + "]--->");
				printAwardInfo((AwardInfo) awardInfoList.get(count));
			}
		}
	}
}

public static void printSubtitleLang(SubtitleLang subtitleLang) {
	TestLog.info("Displaying SubtitleLang details--->");
	if (subtitleLang != null) {
		TestLog.info("Sub title language: "
				+ subtitleLang.getSubtitleLang());
	}
}


public static void printSubtitleLangList(MetadataList subtitleLangList) {
	TestLog.info("Displaying SubtitleLangList details--->");
	if (subtitleLangList != null) {
		TestLog.info("ListSize: " + subtitleLangList.size());
		if (subtitleLangList.size() > 0) {
			for (int count = 0; count < subtitleLangList.size(); count++) {
				System.out
						.print("SubtitleLangList Item[" + count + "]--->");
				printSubtitleLang((SubtitleLang) subtitleLangList
						.get(count));
			}
		}
	}
}


public static void printKeyword(Keyword keyword) {
	TestLog.info("Displaying Keyword details--->");
	if (keyword != null) {
		TestLog.info("Key word: " + keyword.getKeyword());
	}
}


public static void printKeywordList(MetadataList keywordList) {
	TestLog.info("Displaying KeywordList details--->");
	if (keywordList != null) {
		TestLog.info("ListSize: " + keywordList.size());
		if (keywordList.size() > 0) {
			for (int count = 0; count < keywordList.size(); count++) {
				TestLog.info("Keyword Item[" + count + "]--->");
				printKeyword((Keyword) keywordList.get(count));
			}
		}
	}
}
	
}
