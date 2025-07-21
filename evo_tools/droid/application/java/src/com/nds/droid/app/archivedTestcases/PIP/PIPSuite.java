package com.nds.droid.app.testcases.PIP;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.ComponentStatusEvent;
import com.nds.epg.playercontext.ContextSwapStatusListener;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

public class PIPSuite  extends Suite  implements RecordListener,TimerListener{


	public static final int WAIT_START_RECORDING_STALL_TIME = 10*1000;
	public static final int TIMER_WAIT_STALL_RECORDING_STALL_TIME = 5*1000;
	public static final int WAIT_RECORDING_STALL_TIME = 1*70*1000;
	public static final int TIMER_WAIT_RECORDING_STALL_TIME = 1*60*1000;
	public static final int WAIT_SERVICE_STALL_TIME = 2*60*1000;
	public static final int TIMER_WAIT_SERVICE_STALL_TIME = 1*110*1000;
	public static final int TUNE_STALL_TIME = 10*1000;
	public static final int PLAYBACK_STALL_TIME = 10*1000;
	public static final int RB_PLAYBACK_STALL_TIME = 10*1000;
	public static final int WAIT_FOR_RB_CHECK_TIME = 20*1000;
	public static final int STALL_FOR_RB_CHECK_TIME = 15*1000;
	public static final int LIVE_PAUSE_STALL_TIME = 7*1000;
	public static final int LIVE_PAUSE_PLAY_STALL_TIME = 7*1000;
	public static final int STOP_STALL_TIME = 3*1000;
	public static final int SWAP_STALL_TIME = 30*1000;
	public static final int RECORD_STALL_TIME = 50*1000;
	public static final int BLOCKED_CHANNEL_TUNE_STALL_TIME = 10*1000;
	public static final int STANDBY_STALL_TIME = 5*1000;
	public static final int PVR_DISABLE_STALL_TIME = 10*1000;
	public static final int PVR_ENABLE_STALL_TIME = 10*1000;
	public static final int STALL_FOR_STOPALL_STREAMS = 30*1000;
	public static final int WAIT_FOR_STREAMSTATE_CHECK_TIME = 15*1000;
	public static final int STALL_FOR_STREAMSTATE_CHECK_TIME = 10*1000;
	public static final int STALL_CLEAR = 0;
	
	public static final byte[] PASSWORD = {0+48,0+48,0+48,0+48};
	public static final byte[] WRONG_PASSWORD = {25,25,25,25};
	public static final int MAIN_CHANNEL = 0;
	public static final int PIP_CHANNEL = 1;
	public static final int OTHER_CHANNEL = 2;
	public static final int SERVICE_FOR_RECORDING = 3;
	public static final int HIGH_PARENTALRATING_CHANNEL1 = 1;
	public static final int HIGH_PARENTALRATING_CHANNEL2 = 2;
	
	public static final int MAIN_CONTEXT_ID = 0;
	public static final int PIP_CONTEXT_ID = 1;
	
	//public static final int TUNE_STALL_EXTRATIME = 2*1000;
	
	public static final int STB_DEFALT_PARANTEL_RATING = 14;
	
	private TimerManager timerManager = null;
	
	private static EPGServiceList digitalTvServiceList = null;
	private ServiceListHelper serviceListHelper = null;
	
	private RecordHelper recordHelper;
	private DVBService service;
	private DVBEvent event;
	private XTVEvent xtvEvent;
	//private PVRControl pvrControl;
	
	
	
	private static EPGServiceList blockedServiceList = null;
	private static PersistentStoreManager persistentStoreManager = null;

	private boolean isDVBServiceListGot;
	private boolean isRecordStarted;
	private boolean initialisedRecording;
	
	public void init(TestCaseParam param) {
		TestLog.info("[PIPSuite][init()]Inside init");
		
		serviceListHelper = new ServiceListHelper();
		timerManager = TimerManager.getInstace();
		persistentStoreManager = PersistentStoreManager.getInstance();
		
		try {
			
			getBlockedServiceList();
			
			TestLog.info("[PIPSuite][init()] Register Timer Listener");
			timerManager.registerTimerListener(this);
			
			TestLog.info("[PIPSuite][init()]Stall for 2 mins");
			stall(WAIT_SERVICE_STALL_TIME);
			
			TestLog.info("[PIPSuite][init()]TimerManager : Wait for 110 sec");
			timerManager.setWaitTime(TIMER_WAIT_SERVICE_STALL_TIME);
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIPSuite1][init()] InvalidParameterException: "+e.getMessageId());
		}
		
		
		
		
	
		TestLog.info("[PIPSuite][init()] Exit from init()");
	}

	public void waitTimeComplete() {
		TestLog
				.info("[PIPSuite1][waitTimeComplete()] Inside waitTimeComplete()");
		
		
		try {
			
			if(!isDVBServiceListGot && !initialisedRecording){
				isDVBServiceListGot = true;
				
				TestLog.info("[PIPSuite][waitTimeComplete()] Get ServiceList");
				digitalTvServiceList = serviceListHelper.getDigitalTvServiceList();
				
				/*stall(WAIT_START_RECORDING_STALL_TIME);
				timerManager.setWaitTime(TIMER_WAIT_STALL_RECORDING_STALL_TIME);*/
				stall(0);
				
			} else if(isDVBServiceListGot && !initialisedRecording){
				initialisedRecording = true;
				
				TestLog.info("[PIPSuite][waitTimeComplete()]Initialise recording");
				recordHelper = new RecordHelper();
				
				recordHelper.registerRecordListener(this, null);
				TestLog.info("[PIPSuite][waitTimeComplete()] Register RecordListener for record event");
								
				TestLog.info("[PIPSuite][waitTimeComplete()] Get Service");
				service = (DVBService) getService(SERVICE_FOR_RECORDING);
				
				TestLog.info("[PIPSuite][waitTimeComplete()] Recording starting");
				startRecording(recordHelper, service);
				
				stall(RECORD_STALL_TIME);
								
			} else if (isDVBServiceListGot && initialisedRecording && isRecordStarted){
				
				cancelCurrentRecordingEvents();
				
				TestLog.info("[PIPSuite][waitTimeComplete()] De Register RecordListener");
				recordHelper.deRegisterRecordListener(this, null);
				
				TestLog.info("[PIPSuite][waitTimeComplete()] De Register TimerListener");
				timerManager.deRegisterTimerListener(this);
				
			}
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIPSuite1][waitTimeComplete()] InvalidParameterException: "+e.getMessageId());
		} catch (ObjectNotCreatedException e) {
			TestLog.info("[PIPSuite1][waitTimeComplete()] ObjectNotCreatedException: "+e.getMessage());
		}
				
		
		TestLog
				.info("[PIPSuite1][waitTimeComplete()] Exit from waitTimeComplete()");
	}
	
	public void startRecording(RecordHelper helper, Service service){
		
		TestLog.info("[PIPSuite1][startRecording()] Inside startRecording()");
		
		DVBEventFilter eventFilter = null;
		DVBEventList eventList = null;
		
		if((helper != null) && (service != null)){
			
			try {
				TestLog.info("[PIPSuite][startRecording()]Deleted all recordings");
				helper.deleteAllRecords();
				
				TestLog.info("[PIPSuite][startRecording()] Get EventFilter");
				eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
				
				TestLog.info("[PIPSuite][startRecording()] Set Event filter start time");
				eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
				
				TestLog.info("[PIPSuite][startRecording()] Set Event filter duration");
				eventFilter.setEventFilterDuration(6 * 60 * 60*1000);

				TestLog.info("[PIPSuite][startRecording()] Get Service Event List");
				eventList = (DVBEventList) service.getServiceEventList(eventFilter);

				TestLog.info("[PIPSuite][startRecording()]eventList size is : "+ eventList.size());

				if (eventList.size() > 0) {
					
					TestLog.info("[PIPSuite][startRecording()] Get Event");
					event = (DVBEvent) eventList.elementAt(0);
					
					TestLog.info("[PIPSuite][startRecording()] Add XTV Booking");
					helper.addXTVBooking(event,BookingType.SCHEDULER_RECORD);

				} else {
					TestLog.info("[PIPSuite][startRecording()] Event List is empty");
				}
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIPSuite1][startRecording()] InvalidParameterException : "+e.getMessageId());
			} catch (BookingException e) {
				TestLog.info("[PIPSuite1][startRecording()] BookingException : "+e.getMessageId());
			} catch (InvalidServiceException e) {
				TestLog.info("[PIPSuite1][startRecording()] InvalidServiceException : "+e.getMessageId());
			} catch (InvalidEventFilterException e) {
				TestLog.info("[PIPSuite1][startRecording()] InvalidEventFilterException : "+e.getMessageId());
			} catch (ConflictException e) {
				TestLog.info("[PIPSuite1][startRecording()] ConflictException : "+e.getMessageId());
			}
			
		} else {
			TestLog.info("[PIPSuite][startRecording()] Invalid service. Service : "+service);
		}
		
		TestLog
				.info("[PIPSuite1][startRecording()] Exit from startRecording()");
	}


	public void cancelCurrentRecordingEvents() {
		TestLog.info("[PIPSuite][cancelCurrentRecordingEvents()] Inside cancelCurrentRecordingEvents()");
		
		TestLog.info("[PIPSuite1][cancelCurrentRecordingEvents()] Getting Recorded EventList");
		XTVEventList recordedEventList = getRecordedEventList();
				
		TestLog.info("[PIPSuite][cancelCurrentRecordingEvents()]recordedEventList size : " + recordedEventList.size());

		if(recordedEventList != null){
			
			for (int i = 0; i < recordedEventList.size(); i++) {
				TestLog.info("[PIPSuite][cancelCurrentRecordingEvents()] Get xtvEvent");
				xtvEvent = (XTVEvent) recordedEventList.elementAt(i);
				
				try {
					TestLog.info("[PIPSuite][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent["+i+"]");
					XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator(),	CancelOption.USER_RECORD_SUSPEND);
				} catch (InvalidParameterException e) {
					TestLog.info("[PIPSuite][cancelCurrentRecordingEvents()]ConflictException : " + e.getMessageId()+" : "+e.getMessage());
				} catch (BookingException e) {
					TestLog.info("[PIPSuite][cancelCurrentRecordingEvents()]ConflictException : " + e.getMessageId()+" : "+e.getMessage());
				}

				TestLog.info("[PIPSuite][cancelCurrentRecordingEvents()] CANCELLED SUCESSFULLY ");
				
			}
		} else {
			TestLog.info("[PIPSuite][cancelCurrentRecordingEvents()] XTV Event List is empty");
		}
		
		TestLog.info("[PIPSuite][cancelCurrentRecordingEvents()] Exit from cancelCurrentRecordingEvents()");
	}
	
	public void recordNotification(EventLocator eventLocator, int type, int reason) {
		TestLog.info("[PIPSuite][recordNotification()] Inside recordNotification()");

		TestLog.info("[PIPSuite][recordNotification()] Got recordNotification  : Event ID : "+ ((XTVEventLocator) eventLocator).getXTVEventId()+ ": type : " + type + "reason : " + reason);

		if (!isRecordStarted && type == RecordNotificationType.RECORD_STARTED) {
			TestLog.info("[PIPSuite][recordNotification()] TimerManager : Wait for 1 min");
			stall(WAIT_RECORDING_STALL_TIME);
			timerManager.setWaitTime(TIMER_WAIT_RECORDING_STALL_TIME);
			isRecordStarted = true;
		}

		TestLog.info("[PIPSuite][recordNotification()] Exit from recordNotification()");
	}

	public void unInit() {
		TestLog.info("[PIPSuite][unInit()] Inside unInit()");

		if(recordHelper != null){
			
			TestLog.info("[PIPSuite][unInit()] Deleting all records ");
			try {
				recordHelper.deleteAllRecords();
			} catch (InvalidParameterException e) {
				TestLog.info("[PIPSuite1][unInit()] InvalidParameterException : "+e.getMessageId());
			} catch (BookingException e) {
				TestLog.info("[PIPSuite1][unInit()] BookingException : "+e.getMessageId());
			}
			
			
			/*try {
				TestLog.info("[PIPSuite][unInit()] Deleting all records ");
				//recordHelper.deleteAllRecords();
				deleteAllRecordedEvents();

			} catch (InvalidParameterException e) {
				TestLog.info("[PIPSuite][unInit()]InvalidParameterException : " + e.getMessage());
			} catch (BookingException e) {
				TestLog.info("[PIPSuite][unInit()]BookingException : " + e.getMessage());
			}*/
		}
		
		if(blockedServiceList != null){
			TestLog.info("[PIPSuite][unInit()] Destroy blockedServiceList");
			blockedServiceList.destroy();
		}
		
		timerManager = null;
		recordHelper = null;
		service = null;
		event = null;
		xtvEvent = null;		
		digitalTvServiceList = null;
		serviceListHelper = null;
		blockedServiceList = null;
		persistentStoreManager = null;
		//pvrControl = null;
		
		TestLog.info("[PIPSuite][unInit()] Exit from unInit()");
	}
	
	public static Locator getServiceLocator(int index){
		TestLog.info("[PIPSuite][getServiceLocator()] Inside getServiceLocator()");
		
		Locator locator = null;
		Service s = null;
		 
		s = getService(index);
		if(s != null){
			TestLog.info("[PIPSuite][getServiceLocator()] Get ServiceLocator");
			locator = s.getServiceLocator();
		} else {
			TestLog.info("[PIPSuite][getServiceLocator()] Invalid Service. Service : "+s);
		}
		
		TestLog.info("[PIPSuite][getServiceLocator()] Exit from getServiceLocator()");
		
		return locator;
		
	}	
	
	public static Service getService(int index){
		TestLog.info("[PIPSuite][getService()] Inside getService()");
		Service service = null;
		if(digitalTvServiceList != null){
			TestLog.info("[PIPSuite][getService()] digitalTvServiceList size : "+digitalTvServiceList.size());
			if (digitalTvServiceList.size() > 0) {
				
				TestLog.info("[PIPSuite][getService()] Get Service");
				service = (Service)digitalTvServiceList.get(index);
				try {
					TestLog.info("[PIPSuite][getService()] Service Name : "+service.getServiceName());
				} catch (InvalidServiceException e) {
					TestLog.info("[PIPSuite][getService()] Invalid Service Exception in get Service Name");
				}
				
			} else {
				TestLog.info("[PIPSuite][getService()] digitalTvService List is empty");
			}
			
		} else {
			TestLog.info("[PIPSuite][getService()] Invalid digitalTvServiceList. digitalTvServiceList : "+digitalTvServiceList);
		}
		
		
		TestLog.info("[PIPSuite][getService()] Exit from getService()");
		
		return service;
		
	}
	
	public static ServiceLocator getService(int index, String s){
		TestLog.info("[PIPSuite][getService()] Inside getService()");
		Service service = null;
		ServiceListHelper helper = new ServiceListHelper();
		EPGServiceList list = null;
		try {
			list = helper.getDigitalTvServiceList();
		} catch (InvalidParameterException e1) {
			
		} catch (ObjectNotCreatedException e1) {
			
		}
		if(list != null){
			TestLog.info("[PIPSuite][getService()] List size : "+list.size());
			if (list.size() > 0) {
				
				TestLog.info("[PIPSuite][getService()] Get Service");
				service = (Service)list.get(index);
				
				try {
					TestLog.info("[PIPSuite][getService()] Service Name : "+service.getServiceName());
				} catch (InvalidServiceException e) {
					TestLog.info("[PIPSuite][getService()] Invalid Service Exception in get Service Name");
				}
				
			} else {
				TestLog.info("[PIPSuite][getService()] digitalTvService List is empty");
			}
			
		} else {
			TestLog.info("[PIPSuite][getService()] Invalid digitalTvServiceList. digitalTvServiceList : "+digitalTvServiceList);
		}
		
		
		TestLog.info("[PIPSuite][getService()] Exit from getService()");
		
		return service.getServiceLocator();
		
	}
	
	
	public static Event getEventfromService(int serviceIndex){
		TestLog.info("[PIPSuite][getEventfromService()] Inside getEventfromService()");
		
		Event event = null;
		DVBService service = null;
				
		if(digitalTvServiceList != null){
			
			TestLog.info("[PIPSuite][getEventfromService()] digitalTvServiceList size : "+digitalTvServiceList.size());
			if (digitalTvServiceList.size() > 0) {
				
				TestLog.info("[PIPSuite][getEventfromService()] Get Service");
				service = (DVBService)digitalTvServiceList.get(serviceIndex);
				
				TestLog.info("[PIPSuite][getEventfromService()] Get Event from service");
				event = getEventfromService(service);
					
			} else {
				TestLog.info("[PIPSuite][getEventfromService()] digitalTvService list is empty");
			}
			
		} else {
			TestLog.info("[PIPSuite][getEventfromService()] Invalid digitalTvServiceList, digitalTvServiceList : "+digitalTvServiceList);
		}
		
		TestLog.info("[PIPSuite][getEventfromService()] Exit from getEventfromService()");
		
		return event;
		
	}
	
	public static Event getEventfromService(Service service){
		TestLog.info("[PIPSuite][getEventfromService()] Inside getEventfromService()");
		
		Event event = null;
		DVBService dvbService = null;
		DVBEventFilter dvbEventFilter = null;
		DVBEventList dvbEventList = null;
				
		if(service != null){
			
			TestLog.info("[PIPSuite][getEventfromService()] Get dvbService");
			dvbService = (DVBService)service;
			
			TestLog.info("[PIPSuite][getEventfromService()] Get EventFilter");
			dvbEventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
			
			try {
				
				TestLog.info("[PIPSuite][getEventfromService()] Set Event filter start time");
				dvbEventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
				
				//TestLog.info("[PIPSuite][getEventfromService()] Set Event filter duration");
				//dvbEventFilter.setEventFilterDuration(6 * 60 * 60);
				
				TestLog.info("[PIPSuite][getEventfromService()] Get Service Event List");
				dvbEventList = (DVBEventList) dvbService.getServiceEventList(dvbEventFilter);
				
				TestLog.info("[PIPSuite][getEventfromService()]eventList size is : "+ dvbEventList.size());
				if (dvbEventList.size() > 0) {
					TestLog.info("[PIPSuite][getEventfromService()] Get event");
					event = (DVBEvent) dvbEventList.elementAt(0);
					TestLog.info("[PIPSuite][getEventfromService()] Service Name : "+event.getEventName());
				} else {
					TestLog.info("[PIPSuite][getEventfromService()] Event List is empty");
				}
				
				TestLog.info("[PIPSuite][getEventfromService()] Service Name : "+dvbService.getServiceName());
				
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIPSuite][getEventfromService()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (InvalidEventFilterException e) {
				TestLog.info("[PIPSuite][getEventfromService()] InvalidEventFilterException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (InvalidServiceException e) {
				TestLog.info("[PIPSuite][getEventfromService()] InvalidServiceException : "+e.getMessageId()+" : "+e.getMessage());
			}
			
		} else {
			TestLog.info("[PIPSuite][getEventfromService()] Invalid service, service : "+service);
		}
		
		TestLog.info("[PIPSuite][getEventfromService()] Inside getEventfromService()");
		
		return event;
		
	}

	
	public static EPGServiceList getServiceList(){
		
		return digitalTvServiceList;
		
	}
	
	public static void removeBlockedServices(){
		TestLog.info("[PIPSuite][removeBlockedServices()] Inside removeBlockedServices()");
		
		boolean removedAll = false;
		
		if((blockedServiceList != null) && (persistentStoreManager != null)){
			try {
				TestLog.info("[PIPSuite][removeBlockedServices()] remove all blocked Services");
				removedAll = blockedServiceList.removeAll();
				
				if (removedAll) {
					TestLog.info("[PIPSuite][removeBlockedServices()] commit");
					persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
				} else {
					TestLog.info("[PIPSuite][removeBlockedServices()] Couldnt remove all blocked channels "+removedAll);
				}

			} catch (InvalidParameterException e) {
				TestLog.info("[PIPSuite][removeBlockedServices()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (PersistentStoreException e) {
				TestLog.info("[PIPSuite][removeBlockedServices()] PersistentStoreException : "+e.getMessage());
			}
		} else {
			TestLog.info("[PIPSuite][removeBlockedServices()] Invalid blockedServiceList or persistentStoreManager");
		}
				
		TestLog.info("[PIPSuite][removeBlockedServices()] Exit from removeBlockedServices()");
		
	}
	
	public static boolean blockService(DVBService dvbs){
		TestLog.info("[PIPSuite][blockService()] Inside blockService()");
		boolean success = false;
		
		PersistentStoreManager persistentStoreManager = PersistentStoreManager.getInstance();
		
		TestLog.info("[PIPSuite][blockService()]Service added to blocked list");
		if(blockedServiceList.add(dvbs)){
			
			try {
				TestLog.info("[PIPSuite][blockService()] Commit for add blocked Service");
				persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
				success = true;
			} catch (PersistentStoreException e) {
				TestLog.info("[PIPSuite][blockService()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
			} catch (InvalidParameterException e) {
				TestLog.info("[PIPSuite][blockService()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (FeatureNotSupportedException e){
				TestLog.info("[PIPSuite][blockService()] FeatureNotSupportedException : "+e.getMessage());
			}
		} else {
			TestLog.info("[PIPSuite][blockService()] Adding Service to blockedServiceList is failed");
		}
		
		TestLog.info("[PIPSuite][blockService()] Exit from blockService()");
		return success;
	}
	
	public static XTVEventList getRecordedEventList(){
		TestLog.info("[PIPSuite][getRecordedEventList()] Inside getRecordedEventList()");
		XTVEventFilter xtvEventFilter = null;
		XTVEventList recordedEventList = null;
		
		TestLog.info("[PIPSuite][getRecordedEventList()] Get XTVEvent Filter");
		xtvEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		
		TestLog.info("[PIPSuite][getRecordedEventList()] Set XTVEventFilter Type with Record");
		xtvEventFilter.setXTVFilterType(XTVFilterType.RECORD);

		try {
			TestLog.info("[PIPSuite][getRecordedEventList()] Get XTVEvent List");
			recordedEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xtvEventFilter,XTVSortType.EVENT_START_TIME);
		} catch (InvalidParameterException e) {
			TestLog.info("[PIPSuite][getRecordedEventList()] InvalidParameterException : "+e.getMessageId()+" : " + e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIPSuite][getRecordedEventList()] BookingException : "+e.getMessageId()+" : " + e.getMessage());
		}
		
		TestLog.info("[PIPSuite][getRecordedEventList()] RecordedEventList Size : "+recordedEventList.size());
		
		TestLog.info("[PIPSuite][getRecordedEventList()] Exit from getRecordedEventList()");
		return recordedEventList;
		
	}
	
	
	public static void deleteAllRecordedEvents(){
		TestLog.info("[PIPSuite][deleteAllRecordedEvents()] Inside deleteAllRecordedEvents()");
		XTVEvent xtvEvent = null;
		
		TestLog.info("[PIPSuite][deleteAllRecordedEvents()] Get Recorded Events List");
		XTVEventList recordedEventsList = getRecordedEventList(); 
		
		if(recordedEventsList != null){
			TestLog.info("[PIPSuite][deleteAllRecordedEvents()] Recorded EventList Size : "+recordedEventsList.size());
			if(recordedEventsList.size() > 2){
				/* Remove all the booked events */
				for (int index = 2; index < recordedEventsList.size(); index++) {
					TestLog.info("[PIPSuite][deleteAllRecordedEvents()] Get xtvEvent");
					xtvEvent = (XTVEvent) recordedEventsList.elementAt(index);
					TestLog.info("[PIPSuite][deleteAllRecordedEvents()] "+ xtvEvent.getName());
					TestLog.info("[PIPSuite][deleteAllRecordedEvents()] event type"+ xtvEvent.getEventType());
					try {
						TestLog.info(" [PIPSuite][deleteAllRecordedEvents()] Event deleted ");
						XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator(),CancelOption.DELETE);
						
					} catch (BookingException e) {
						TestLog.info("[PIPSuite][deleteAllRecordedEvents()] BookingException: "+e.getMessageId()+" : "+e.getMessage()+"for event no:"+ index);
					} catch (InvalidParameterException e) {
						TestLog.info("[PIPSuite][deleteAllRecordedEvents()] InvalidParameterException: "+e.getMessageId()+" : "+e.getMessage()+"for event no:"+ index);
					}
				}
			} else {
				TestLog.info("[PIPSuite][deleteAllRecordedEvents()] Recorded Event List is empty");
			}
			
		} else {
			TestLog.info("[PIPSuite][deleteAllRecordedEvents()] Invalid recordedEventsList : "+recordedEventsList);
		}
		TestLog.info("[PIPSuite][deleteAllRecordedEvents()] Exit from deleteAllRecordedEvents()");
	}

	public static boolean comparePlayerContexts(PlayerContext p1,PlayerContext p2){
		TestLog.info("[PIPSuite][comparePlayerContexts()] Inside comparePlayerContexts()");
		ComponentStatusEvent csv1 = null;
		ComponentStatusEvent csv2 = null;
		PlayerContextEvent pce1 = null;
		PlayerContextEvent pce2 = null;
		StreamStateEvent sse1 = null;
		StreamStateEvent sse2 = null;
		
		boolean isComponentStatus = false;
		boolean isSameLocator = false;
		boolean success = false;
		
		if(p1 != null && p2 != null){
			TestLog.info("[PIPSuite][comparePlayerContexts()] Get Componet Status");
            try{
			csv1 = p1.getComponentStatus(ComponentStatusEvent.COMPONENT_TYPE_VIDEO);
			csv2 = p2.getComponentStatus(ComponentStatusEvent.COMPONENT_TYPE_VIDEO);
            }catch (Exception e)
                    {
                    System.out.println("Exception in suite");
                    }
			if(csv1.getComponentType() == csv2.getComponentType()){
				if(csv1.getComponentStatus() == csv2.getComponentStatus()){
					isComponentStatus= true;
				}else {
					TestLog.info("[PIPSuite][comparePlayerContexts()] Component statuses are not equal");
				}
			}else {
				TestLog.info("[PIPSuite][comparePlayerContexts()] Component types are not equal");
			}
			
			if(isComponentStatus){
				try {
					TestLog.info("[PIPSuite][comparePlayerContexts()] Compare Locator");
					isSameLocator = p1.getLocator().compareLocator(p2.getLocator());
				} catch (InvalidLocatorException e) {
					TestLog.info("[PIPSuite][comparePlayerContexts()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
				} catch (PlayerContextException e) {
					TestLog.info("[PIPSuite][comparePlayerContexts()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
				}
			}else {
				TestLog.info("[PIPSuite][comparePlayerContexts()] Service Locators not equal");
			}
			
			if(isSameLocator){
               try{
				pce1 = p1.getCurrentStatus(PlayerContextEventType.EVENT_TYPE_STREAM_STATE);
				pce2 = p2.getCurrentStatus(PlayerContextEventType.EVENT_TYPE_STREAM_STATE);
                }catch (Exception e)
                    {
                    System.out.println("Exception in suite");
                    }
				if(pce1.getType() == PlayerContextEventType.EVENT_TYPE_STREAM_STATE){
					sse1 = (StreamStateEvent)pce1;
				}else {
					TestLog.info("[PIPSuite][comparePlayerContexts()] PlayerContext1 EventType is not StreamState");
				}
				if(pce2.getType() == PlayerContextEventType.EVENT_TYPE_STREAM_STATE){
					sse2 = (StreamStateEvent)pce2;
				}else {
					TestLog.info("[PIPSuite][comparePlayerContexts()]  PlayerContext2 EventType is not StreamState");
				}
				
				if(sse1.getStreamType() == sse2.getStreamType()){
					if((sse1.getState() == StreamStateEvent.STREAM_STATE_STARTED)&&(sse1.getState() == sse2.getState())){
						success = true;
					}else {
						TestLog.info("[PIPSuite][comparePlayerContexts()]");
					}
				}else {
					TestLog.info("[PIPSuite][comparePlayerContexts()] PlayerContexts EventType are not equal");
				}
				
			}
			
		} else {
			success = false;
			TestLog.info("[PIPSuite][comparePlayerContexts()] PlayerContexts are not valid. PlayerContext1 = "+p1+", PlayerContext2 = "+p2);
		}	
		
		TestLog.info("[PIPSuite][comparePlayerContexts()] Exit from comparePlayerContexts()");
		
		return success;
	}
	
	public static void getBlockedServiceList(){
		
		TestLog.info("[PIPSuite][getBlockedServiceList()] Inside getBlockedServiceList()");
		
		EPGServiceListFilter blockedServiceListFilter = null;
		CompositeServiceFilter compositeServiceFilter = null;
		ServiceListFactory serviceListFactory = null;
				
		boolean isAdded = false;
		
		try {

			TestLog.info("[PIPSuite][getBlockedServiceList()] Creating epgservicelistfilter");
			blockedServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter.getEPGServiceListFilter();

			TestLog.info("[PIPSuite][getBlockedServiceList()] Setting networktype broadcaster network");
			blockedServiceListFilter.setNetworkType(EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

			TestLog.info("[PIPSuite][getBlockedServiceList()] Setting List type AUTO");
			blockedServiceListFilter.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

			TestLog.info("[PIPSuite][getBlockedServiceList()] Set block");
			blockedServiceListFilter.setBlock(EPGServiceListFilter.BLOCK);

			TestLog.info("[PIPSuite][getBlockedServiceList()] Create composite filter");
			compositeServiceFilter = CompositeServiceFilter.getCompositeServiceFilter();

			TestLog.info("[PIPSuite][getBlockedServiceList()] Add epgserviceservicefilter to composite filter");
			isAdded = compositeServiceFilter.add(blockedServiceListFilter);

			if (isAdded) {
				TestLog.info("[PIPSuite][getBlockedServiceList()] Create servicelistfactory");
				serviceListFactory = ServiceListFactory.getInstance();

				TestLog.info("[PIPSuite][getBlockedServiceList()] Get blockedServiceList");
				blockedServiceList = serviceListFactory.getEPGServiceList(compositeServiceFilter);
				
				TestLog.info("[PIPSuite][getBlockedServiceList()] BlockedServiceList size : "+blockedServiceList.size());
				
			} else {
				TestLog.info("[PIPSuite][getBlockedServiceList()] Add epgserviceservicefilter to composite filter failed");
			}

		} catch (InvalidParameterException e) {
			TestLog.info("[PIPSuite][getBlockedServiceList()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (ObjectNotCreatedException e) {
			TestLog.info("[PIPSuite][getBlockedServiceList()] ObjectNotCreatedException : "+e.getMessage());
		}
		
		TestLog.info("[PIPSuite][getBlockedServiceList()] Exit from getBlockedServiceList()");
		
	}
	
	public static void changeSTBParentalRating(int parentalRating){
		
		TestLog.info("[PIPSuite][changeSTBParentalRating()] Inside changeSTBParentalRating()");
		
		byte[] password = new byte[4];
		boolean passwordVerify = false;
		VideoGuardControl videoGuardControl = null;
		
		password  = PASSWORD;
		
		try {
			
			TestLog.info("[PIPSuite][setSTBInLowParentalRating()] Get videoGuardControl");
			videoGuardControl = SystemManager.getInstance().getVideoGuardControl();
			
			TestLog.info("[PIPSuite][setSTBInLowParentalRating()] Current ParentalRating = " +videoGuardControl.getParentalRating() );
			
			TestLog.info("[PIPSuite][setSTBInLowParentalRating()] Verify Password");
			passwordVerify = VideoGuardManager.getInstance().verifyPassword(password);

			TestLog.info("[PIPSuite][setSTBInLowParentalRating()] PasswordVerify = " + passwordVerify);

			if (passwordVerify) {
				
				TestLog.info("[PIPSuite][setSTBInLowParentalRating()] Set ParentRating Low");
				videoGuardControl.setParentalRating(parentalRating);
					
				TestLog.info("[PIPSuite][setSTBInLowParentalRating()] Set VideoGuardControl");
				SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
				

			} else {
				TestLog.info("[PIPSuite][setSTBInLowParentalRating()] Invalid Password");
			}
			
		} catch (PersistentStoreException e) {
			TestLog.info("[PIPSuite][setSTBInLowParentalRating()] PersistentStoreException : " +e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIPSuite][setSTBInLowParentalRating()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
		}
		
		TestLog.info("[PIPSuite][setSTBInLowParentalRating()] After changing ParentalRating = " +videoGuardControl.getParentalRating() );
		
		TestLog.info("[PIPSuite][changeSTBParentalRating()] Exit from changeSTBParentalRating()");
		
	}
	
	public static void setSTBInLowParentalRating(){
		TestLog.info("[PIPSuite][setSTBInLowParentalRating()] Inside setSTBInLowParentalRating()");
		
		TestLog.info("[PIPSuite][setSTBInLowParentalRating()] Changing STB Parental Rating");
		changeSTBParentalRating(0);
		
		TestLog.info("[PIPSuite][setSTBInLowParentalRating()] Exit from setSTBInLowParentalRating()");
	}
	
		
	public static XTVEventLocator addXTVBooking(Event event, int epgBookingType, boolean forceConflict) throws InvalidParameterException, BookingException,ConflictException {

		TestLog.debug("[PIPSuite][addXTVBooking()] Inside  addXTVBooking()");
		
		XTVEventLocator xtvEventLocator = null;
		
		TestLog.debug("[PIPSuite][addXTVBooking()] Get XTV Manager");
		XTVManager xtvManager = XTVManager.getInstance();
		
		if (event == null) {
			
			TestLog.debug("[PIPSuite][addXTVBooking()] event null");
			throw (new InvalidParameterException(0, "Event is null"));
		}

		TestLog.debug("[PIPSuite][addXTVBooking()] Event Name is :  " + event.getEventName());
		TestLog.debug(" [PIPSuite][addXTVBooking()] Current time = " + EPGTime.getUTCCurrentTime());
		TestLog.debug(" [PIPSuite][addXTVBooking()] Event start time = " + event.getEventStartTime());

		if (epgBookingType == BookingType.SCHEDULER_RECORD || epgBookingType == BookingType.SERIES_RECORD || epgBookingType == BookingType.MANUAL_RECORD) {

			TestLog.debug("[PIPSuite][addXTVBooking()] Get booking option");
			BookingOptions options = BookingOptions.getBookingOptions(epgBookingType);

			TestLog.debug("[PIPSuite][addXTVBooking()] Add event to booking ");
			xtvEventLocator = (XTVEventLocator) xtvManager.addEventBooking(event, options);

			if (xtvEventLocator != null) {
				
				TestLog.debug(" [PIPSuite][addXTVBooking()] Commit event booking ");
				
				xtvManager.commitEventBooking(xtvEventLocator,BookingCommitOptions.IGNORE_ALL_CONFLICT);
		
		   		TestLog.debug(" [PIPSuite][addXTVBooking()] Event Commited successfully ");
		   		
			} else {
				TestLog.debug(" [PIPSuite][addXTVBooking()] Invalid XTVEventLocator  : "+xtvEventLocator);
			}
		} else {
			TestLog.debug(" [PIPSuite][addXTVBooking()] Invalid Booking type  : "+epgBookingType);
		}
		
		TestLog.debug("[PIPSuite][addXTVBooking()] Exit  addXTVBooking()");
		
		return xtvEventLocator;
	}
	
	public XTVEventLocator addManualTBRXTVBooking(Event event) throws InvalidParameterException, BookingException,ConflictException {

		TestLog.debug("[RecordHelper][addXTVBooking()] called ");

		XTVEventLocator xtvEventLocator = null;
		RecordHelper recordHelper = new RecordHelper();
		XTVManager xtvManager = XTVManager.getInstance();
		int startTime = 0, endTime = 0;
		
		int checkConflict = 0;
		boolean isConflictHappen = false;
		
		if (event == null) {
			TestLog.debug("[RecordHelper][addXTVBooking()] event null");
			throw (new InvalidParameterException(0, "Event is null"));
		}

		startTime = EPGTime.getUTCCurrentTime();
		endTime = startTime + (5*60*1000);
		
		TestLog.debug("[RecordHelper][addXTVBooking()] called : "+ event.getEventName());
		TestLog.debug(" [RecordHelper][addXTVBooking()] Current time = " +startTime);
		TestLog.debug(" [RecordHelper][addXTVBooking()] Event start time = "+ event.getEventStartTime());



		BookingOptions options = BookingOptions.getBookingOptions(BookingType.MANUAL_RECORD);

		options.setManualRecordStartTime(startTime);
		options.setManualRecordEndTime(endTime);
		options.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		
		xtvEventLocator = (XTVEventLocator) xtvManager.addEventBooking(event, options);

		if (xtvEventLocator != null) {
			
			TestLog.debug(" [RecordHelper][hasRecordConflicts()] called ");
			ResourceConflictManager conMgr = ResourceConflictManager.getInstance();
			checkConflict = conMgr.checkConflict(xtvEventLocator,ResourceConflictManager.MASK_ALL);

			if (0 != checkConflict) {
				isConflictHappen = true;
			} else {
				isConflictHappen = false;
			}
			
			
			if (isConflictHappen) {
				TestLog.debug(" [RecordHelper][addXTVBooking()] Conflict happend ");
				throw new ConflictException(0, "conflict happened");
			} else {
				recordHelper.commit();
				TestLog	.debug(" [RecordHelper][addXTVBooking()] Event booked ");
			}
		}

		return xtvEventLocator;
		
	}
	
	public static boolean compareLocator(Locator locator1, Locator locator2){
		
		boolean status = false;
		
		TestLog.info("[PIPSuite][compareLocator()] Locator1 Type"+locator1.getType()+"Locator2 Type"+locator2.getType());
		
		if((locator1 != null) && (locator2 != null)){
			if(locator1.getType() == locator2.getType()){
				if((locator1.getType() == Locator.LOCATOR_TYPE_DVB_SERVICE) && (locator2.getType() == Locator.LOCATOR_TYPE_DVB_SERVICE)){
					
					DVBServiceLocator dsl1 = (DVBServiceLocator)locator1;
					DVBServiceLocator dsl2 = (DVBServiceLocator)locator2;
					
					TestLog.info("[PIPSuite][compareLocator()] Locator1 Type Service Id : "+dsl1.getServiceId()+"Locator2 Service Id : "+dsl2.getServiceId());
					
					if(dsl1.getServiceId() == dsl2.getServiceId()){
						status = true;
					}
				}
			}
		}
		
		return status;
	}
	
	public static DVBServiceLocator getLocatorFromPlyerContextArray(int contextId){
		
		DVBServiceLocator locator = null;
		
		if(((contextId == MAIN_CONTEXT_ID)|(contextId == PIP_CONTEXT_ID))){
			
			PlayerContext playerContext = getPlayerContextFromPlayerContextArray(contextId);
			
			if(playerContext != null){
				locator = getLocatorFromPlyerContext(playerContext);
			}
										
		}
			
		return locator;
		
	}
	
	private static DVBServiceLocator getLocatorFromPlyerContext(PlayerContext context){
		
		DVBServiceLocator locator = null;
		
		if(context != null){
			
			try {
				TestLog.info("[PIP_029_SwapWindows][getLocatorFromPlyerContext()] Get Locator");
				
				if(context.getLocator().getType() == Locator.LOCATOR_TYPE_DVB_EVENT){
					
					DVBEventLocator dvbEventLocator = (DVBEventLocator) context.getLocator();
					locator = (DVBServiceLocator) dvbEventLocator.getServiceLocator();
					
				}
									
			} catch (PlayerContextException e) {
				TestLog.info("[PIP_029_SwapWindows][getLocatorFromPlyerContext()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIP_029_SwapWindows][getLocatorFromPlyerContext()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
			}
			
		}
		
		return locator;
	}
	
	public static PlayerContext getPlayerContextFromPlayerContextArray(int contextId){
		
		PlayerContext context = null;
		
		PlayerContext[] playerContexts = getPlayerContextArray();
		
		if((playerContexts != null) && (playerContexts.length >1) && ((contextId == MAIN_CONTEXT_ID) | (contextId == PIP_CONTEXT_ID))){
			
			switch (contextId) {
			
			case MAIN_CONTEXT_ID:
				
				for(int index = 0; index < playerContexts.length; index++){
					
					context = playerContexts[index];
										
					if(context.isPrimary()){
						break;
					}
				}
				break;
				
			case PIP_CONTEXT_ID:
				
				for(int index = 0; index < playerContexts.length; index++){
					
					context = playerContexts[index];
										
					if(!context.isPrimary()){
						break;
					}
					
				}
				break;

			default:
				break;
				
			}
			
		}
						
		return context;
	}
	
	private static PlayerContext[] getPlayerContextArray(){
		
		PlayerContextManager manager = PlayerContextManager.getInstance();
		PlayerContext[] contexts = null;
		
		try {
			if(manager != null){
				contexts = manager.getContext();
			}
		} catch (PlayerContextException e) {
			TestLog.info("[PIPSuite][getPlayerContextArray()] PlayerContextException : "+e.getMessageId());
		}		
		
		return contexts;
		
	}
	
	public static int getPlayerContextId(int contextId){
		
		int id = -1;
		
		if(((contextId == MAIN_CONTEXT_ID)|(contextId == PIP_CONTEXT_ID))){
			id = getPlayerContextFromPlayerContextArray(contextId).getContextID();
		}
				
		return id;
	}
	
	public static PlayerContext getPlayerContextWithPlayerContextID(int contextId){
		PlayerContext context = null;
		PlayerContextManager manager = PlayerContextManager.getInstance();
		
		try {
			if(((contextId == MAIN_CONTEXT_ID)|(contextId == PIP_CONTEXT_ID))){
				context = manager.getContext(getPlayerContextId(contextId));
			}
		} catch (PlayerContextException e) {
			TestLog.info("[PIPSuite][getPlayerContextWithPlayerContextID()] PlayerContextException : "+e.getMessageId());
		}			
		
		return context;
		
	}
	
	public static void printPlayerContextArray(){
		
		PlayerContext[] playerContexts = null;
		
		playerContexts = getPlayerContextArray();
		
		if(playerContexts != null){
			for(int i = 0; i < playerContexts.length; i++){
				
				printPlayerContext(playerContexts[i]);
				
			}
		}
		
	}
	
	private static void printPlayerContext(PlayerContext context){
		if(context != null){
			
			try {
				
				TestLog.info("[PIPSuite][printPlayerContext()] Is Primary : "+context.isPrimary());
				TestLog.info("[PIPSuite][printPlayerContext()] Context ID "+context.getContextID());
				TestLog.info("[PIPSuite][printPlayerContext()] Locator : "+context.getLocator().toString());
				
				if(context.getLocator().getType() == Locator.LOCATOR_TYPE_DVB_EVENT){
					
					DVBEventLocator dvbEventLocator = (DVBEventLocator) context.getLocator();
					TestLog.info("[PIPSuite][printPlayerContext()] EventId : "+dvbEventLocator.getEventId());
					
					DVBServiceLocator locator = (DVBServiceLocator) dvbEventLocator.getServiceLocator();
					
					TestLog.info("[PIPSuite][printPlayerContext()] ServiceId : "+locator.getServiceId());
					TestLog.info("[PIPSuite][printPlayerContext()] TransportStreamId : "+locator.getTransportStreamId());
					TestLog.info("[PIPSuite][printPlayerContext()] OriginalNetworkId : "+locator.getOriginalNetworkId());
					
				}
				
				
			} catch (PlayerContextException e) {
				TestLog.info("[PIPSuite][printPlayerContext()] PlayerContextException : "+e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIPSuite][printPlayerContext()] InvalidLocatorException : "+e.getMessageId());
			}			
		}
	}
	
	public static void swapPlayerContext(ContextSwapStatusListener listener){
		
		if(listener != null){
			
			try {
				
				PlayerContextManager manager = PlayerContextManager.getInstance();
				
				if(manager != null){
					
					TestLog.info("[PIPSuite][swapPlayerContext()] Before Swap Context Values :");
					PIPSuite.printPlayerContextArray();
								
					TestLog.info("[PIPSuite][swapPlayerContext()] Swap context");
					manager.swapContext(PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.MAIN_CONTEXT_ID), PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID), listener);
					
				}
				
				
			} catch (PlayerContextException e) {
				TestLog.info("[PIPSuite][swapPlayerContext()]PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
			} catch(IllegalArgumentException e){
				TestLog.info("[SwappingWindows][execute()] IllegalArgumentException : "+e.getMessage());
			}
			
		}		
		
	}
	
}
