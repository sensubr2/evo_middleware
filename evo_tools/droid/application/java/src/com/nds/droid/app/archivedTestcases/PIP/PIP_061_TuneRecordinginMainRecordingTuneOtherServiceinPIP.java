package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

public class PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP  extends TestCase implements StreamStateListener,ConflictListener{
	
	private StreamManager streamManager = null;
	
	private Service mainService = null;
	private Service service = null;

	private Event mainEvent = null;
	private Event event = null;
		
	private RecordHelper recordHelper = null;
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	private XTVEventLocator xtvEventLocator1 = null;
	private XTVEventLocator xtvEventLocator2 = null;
	
	private boolean isMainTuned = false;
	private boolean isMainRecordingStarted = false;
	private boolean isRecordingStarted = false;
	
	private int liveTuners  = 0;
	private int recordingTuners = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] Inside init()");

		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] Get RecordHelper");
		recordHelper = new RecordHelper();

		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] Delete all recorded events");
		PIPSuite.deleteAllRecordedEvents();
		
		try {
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] Registering Record Listener ");
			recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
			
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] Tune in Main");
			mainService = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			streamManager.tune(mainService.getServiceLocator());
						
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][execute()] Inside execute()");
		
		PlayerContextManager playerContextManager = null;
		PlayerContext[] playerContexts = null;
		PlayerContext playerContext = null;
		int pipContextId = -1;
		PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
		
		if(isRecordingStarted){
			
			try {
			
				TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][execute()] Register RCMListener ");
				recordHelper.registerRCMListener(this);
			
				TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
			
				TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Create playerContextManager");
				//create MainWindow Context
			
				playerContexts = playerContextManager.getContext();
				TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Get PlayerContexts. Size : "+playerContexts.length);
				
				//create PIP context
				for(int index = 0; index < playerContexts.length; index++){
					
					playerContext = playerContexts[index];
					
					if(!playerContext.isPrimary()){
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Add Listener with PIP PlayerContext");
						playerContext.addListener(listener);
						pipContextId = playerContext.getContextID();
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] PIP ContextId : "+pipContextId);
						break;
					} else {
						//mainContextId = playerContext.getContextID();
						pipContextId = playerContext.getContextID();
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Main ContextId : "+pipContextId);
					}
				}
				
				TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Tune to Locator in PIP Window");
				playerContext.select(PIPSuite.getServiceLocator(PIPSuite.OTHER_CHANNEL));
				
									
			} catch (PlayerContextException e) {
				if(e.getMessageId() == PlayerContextException.GET_FAILED){
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Get Player Context Failed");
				}
			} catch (InvalidParameterException e) {
				TestLog.info("[TuneRecordinginMainRecordingTuneOtherServiceinMain][execute()] InvalidException : "+e.getMessage());
			}				
			
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][execute()] Wait for tune in main");
		stall(PIPSuite.TUNE_STALL_TIME);
		
		}
		
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] Inside unInit()");
				
		try {
			
			if(streamManager != null){
				TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(recordHelper != null){
				
				TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
				
				TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] De Register RCMListener ");
				recordHelper.deRegisterRCMListener(this);
				
				if(isMainRecordingStarted){
					TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator1,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator1));
				}
				
				if(isRecordingStarted){
					
					TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator2,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] Delete current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator2));
				}
				
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		streamManager = null;
		mainService = null;
		service = null;
		mainEvent = null;
		event = null;
		recordHelper = null;
		recordXtvEventListenerImpl = null;
		xtvEventLocator1 = null;
		xtvEventLocator2 = null;
		
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][unInit()] Exit from unInit()");
	}
	
	
	class RecordXtvEventListenerImpl implements RecordListener,XTVEventListener{

		
		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Inside recordNotification() ");
			
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "+type);
			if (type == RecordNotificationType.RECORD_STARTED){
				
				if(!isMainRecordingStarted  && isMainTuned){
					isMainRecordingStarted = true;
					
					TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][recordNotification()] Getting Service");
					service = PIPSuite.getService(PIPSuite.PIP_CHANNEL);
					
					TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][recordNotification()] Getting Event");
					event = PIPSuite.getEventfromService(service);
					TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][recordNotification()] Event name : "+event.getEventName());
					
					if(event != null){
						
						try {
							
							TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][recordNotification()] Starting Record");
							recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
							xtvEventLocator2 = recordHelper.currLoc;
							
							stall(PIPSuite.RECORD_STALL_TIME);
							
						} catch (InvalidParameterException e) {
							TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][recordNotification()] InvalidException : "+e.getMessage());
						} catch (BookingException e) {
							TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][recordNotification()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (ConflictException e) {
							TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][recordNotification()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
						}	
										
					}
					
				} else if(isMainRecordingStarted && isMainTuned ){
					isRecordingStarted = true;
					
					stall(PIPSuite.STOP_STALL_TIME);
				}
					
				
		    } else if (type == RecordNotificationType.RECORD_STOPED){
		    	TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Recording Stopped");
			}
			
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Exit from recordNotification() ");
		}

		
		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {
			TestLog.info("[RecordXtvEventListenerImpl][xtvEventNotification()] xtvEventNotification Type : "+type);
			
			if(type == XTVEventNotificationType.BOOKED && !isMainRecordingStarted){
				TestLog
						.info("[RecordXtvEventListenerImpl][xtvEventNotification()] Wait for Recording notification");
				stall(10*1000);
			}
			
		}
		
	}


	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] Getting Event");
				mainEvent = PIPSuite.getEventfromService(mainService);
				TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] Event name : "+mainEvent.getEventName());
				
				if(mainEvent != null){
					
					try {
						
						TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] Starting Record");
						recordHelper.addXTVBooking(mainEvent, BookingType.SCHEDULER_RECORD);
						xtvEventLocator1 = recordHelper.currLoc;
						
						stall(PIPSuite.RECORD_STALL_TIME);
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] InvalidException : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
					}	
									
				}
				
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][streamStateChanged()] Exit from streamStateChanged()");
	}

	public boolean conflictNotification(int xtvConflictType, int conflictIdentifier, int conflictReason) {
		TestLog.debug(" [TuneinMainTuneRecordinginPIPTuneOtherServiceinPIP][conflictNotification()] Inside conflictNotification()");
		Locator[] locators = null;
		DVBServiceLocator locator = null;
		EventList eventList = null;
		XTVEventLocator xtvLocator = null;
		
		TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Xtv Conflict Type : " + xtvConflictType);
		TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Conflict Identifier : " + conflictIdentifier);
		TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Conflict Reason : " + conflictReason);

		try {
			TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Opening session");
			int sessionHandle = ResourceConflictManager.getInstance().openConflictSession(conflictIdentifier);

			TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Getting conflict Event List");
			eventList = ResourceConflictManager.getInstance().getConflictEventList(conflictIdentifier, sessionHandle,QueryType.MONITORING_AFFECTING_SET);
			
			TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Event List Size is : "+eventList.size());
			for(int index = 0; index < eventList.size(); index++){
				
				TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Get XTVLocator ");
				xtvLocator = (XTVEventLocator) eventList.getEventLocatorAt(index);
				
				TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] XTVLocator id  : "+xtvLocator.getXTVEventId());
				
				if(xtvLocator.getXTVEventId() == 10000000){
					
					liveTuners++;
					
				} else {
					TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator1));
					TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator2));
				}
				
				
			}
			
			if(liveTuners > 0){
				TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Get Locators ");
				locators = ResourceConflictManager.getInstance().getConflictLiveLocators();

				TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Live Locators Size : "+locators);
				
				for (int i = 0; i < locators.length; i++) {
					TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Get Locator ");
					locator = (DVBServiceLocator) locators[i];

					TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Locator  : "+ i + " : " + locator.getType());
					TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Locator  : "+ i + " : " +locator.getServiceId());
				}
			}
			
			if(recordingTuners > 0){
				
			}
			
			switch (xtvConflictType) {
			case ConflictType.TUNER_IMMEDIATE:

				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog
							.info("[PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP] [conflictNotification()]"
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					setResult(PASS);
				} else {

					TestLog
							.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictReason);
					setResult(FAIL);
				}

				break;

			default:
				break;
			}

			/* Release ConflictIdentifier */
			// ResourceConflictManager.getInstance().releaseConflictIdentifier(conflictIdentifier);
			
			TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Closing session");
			 ResourceConflictManager.getInstance().closeConflictSession(conflictIdentifier, sessionHandle);
			
		} catch (ConflictException e) {
			TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] ConflictException : "+ e.getMessageId() + " : " + e.getMessage());
			// setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] InvalidLocatorException : "+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info(" [PIP_061_TuneRecordinginMainRecordingTuneOtherServiceinPIP][conflictNotification()] Exit from conflictNotification()");
		return false;
	}
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			
			StreamStateEvent streamStateEvent = null;
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
			
			switch (playerContextEvent.getType()){
			
			case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
				
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
				streamStateEvent = (StreamStateEvent) playerContextEvent;
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
				
				if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
					
					if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stream state started");
					} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stream state stopped");
					}
					
				} else {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				}			
				break;
				
			default:
				break;
			} 
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}
		
		
	}
	
	
}
