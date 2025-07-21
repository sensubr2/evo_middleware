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
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

public class PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP  extends TestCase implements StreamStateListener,ConflictListener{
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	
	private Service mainService = null;
	private Service pipService = null;
	
	private Event mainEvent = null;
	private Event pipEvent = null;
	
	
	private RecordHelper recordHelper = null;
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	private XTVEventLocator xtvEventLocator1 = null;
	private XTVEventLocator xtvEventLocator2 = null;
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isMainRecordingStarted = false;
	private boolean isPIPRecordingStarted = false;
	
	private int pipContextId = -1;
	private int liveTuners = 0;
	private int recordingTuners = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Inside init()");

		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Get RecordHelper");
		recordHelper = new RecordHelper();

		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Delete all recorded events");
		PIPSuite.deleteAllRecordedEvents();
		
		try {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Tune in Main");
			mainService = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			streamManager.tune(mainService.getServiceLocator());
						
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][execute()] Inside execute()");
		if(isPIPRecordingStarted){
			
			try {
				
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][execute()] Register RCMListener ");
				recordHelper.registerRCMListener(this);
				
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Tune in Pip");
				playerContext.select(PIPSuite.getServiceLocator(PIPSuite.OTHER_CHANNEL));
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][execute()] InvalidException : "+e.getMessage());
			}  catch (PlayerContextException e) {
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
			}
			
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][init()] Wait for tune in Pip");
			stall(PIPSuite.TUNE_STALL_TIME);
			
		}
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] Inside unInit()");
				
		try {
			
			if(streamManager != null){
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(recordHelper != null){
				
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
				
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] De Register RCMListener ");
				recordHelper.deRegisterRCMListener(this);
				
				if(isMainRecordingStarted){
					TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator1,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] Delete current Recorded event ");
					recordHelper.deleteRecord((XTVEvent)XTVManager.getInstance().getXTVEvent(xtvEventLocator1));
				}
				
				if(isPIPRecordingStarted){
					
					TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator2,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] Delete current Recorded event ");
					recordHelper.deleteRecord((XTVEvent)XTVManager.getInstance().getXTVEvent(xtvEventLocator2));
					
				}
			}
			
			if(playerContextManager != null && playerContext != null){
				
				if(isPIPTuned){
					TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] Stop PIP Player Context");
					playerContext.stop();
				}
				
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] Remove Listener from PlayerContext");
				playerContext.removeListener(listener);			
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		listener = null;
		mainService = null;
		pipService = null;
		mainEvent = null;
		pipEvent = null;
		recordHelper = null;
		recordXtvEventListenerImpl = null;
		xtvEventLocator1 = null;
		xtvEventLocator2 = null;
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][unInit()] Exit from unInit()");
	}
	
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			
			StreamStateEvent streamStateEvent = null;
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
			
			switch (playerContextEvent.getType()){
			
			case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
				
				TestLog
					.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
				streamStateEvent = (StreamStateEvent) playerContextEvent;
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
				
				if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
					
					if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
						isPIPTuned = true;
						
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Getting Event");
						pipEvent = PIPSuite.getEventfromService(pipService);
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event name : "+pipEvent.getEventName());
						
						if(pipEvent != null){
							
							try {
									
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Starting Record");
								recordHelper.addXTVBooking(pipEvent, BookingType.SCHEDULER_RECORD);
								xtvEventLocator2 =  recordHelper.currLoc;
								
								stall(PIPSuite.RECORD_STALL_TIME);
								
							} catch (InvalidParameterException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] InvalidException : "+e.getMessage());
							} catch (BookingException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
							} catch (ConflictException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
							}	
											
						}
						
					} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stream state stopped");
						isPIPTuned = false;
					}
					
				} else {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
					isPIPTuned = false;
				}			
				break;
				
			default:
				break;
			} 
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is PIP status : "+isPIPTuned);
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}
		
		
	}


	class RecordXtvEventListenerImpl implements RecordListener,XTVEventListener{

		
		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "+type);
			if (type == RecordNotificationType.RECORD_STARTED){
				
				if((!isMainRecordingStarted && !isPIPRecordingStarted) && isMainTuned){
					isMainRecordingStarted = true;
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Create playerContextManager");
					//create MainWindow Context
					try {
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
						pipService = PIPSuite.getService(PIPSuite.PIP_CHANNEL);
						playerContext.select(pipService.getServiceLocator());
						
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Wait for tune in pip");
						stall(20*1000);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Get Player Context Failed");
						}
					}
					
				} else if((isMainRecordingStarted && !isPIPRecordingStarted) && (isMainTuned && isPIPTuned)){
					isPIPRecordingStarted = true;
				}
				
				//TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] TestCase is Passing");
				//setResult(PASS);
				
		    } else {
		    	TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Recording is not statrted");
				//setResult(FAIL);
			}
		}

		
		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {
			TestLog.info("[RecordXtvEventListenerImpl][xtvEventNotification()] xtvEventNotification Type : "+type);
			
		}
		
	}


	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] Getting Event");
				mainEvent = PIPSuite.getEventfromService(mainService);
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] Event name : "+mainEvent.getEventName());
				
				if(mainEvent != null){
					
					try {
						
						TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] Registering Record Listeners ");
						recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
						
						TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] Starting Record");
						recordHelper.addXTVBooking(mainEvent, BookingType.SCHEDULER_RECORD);
						xtvEventLocator1 = recordHelper.currLoc;
						
						stall(PIPSuite.RECORD_STALL_TIME);
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] InvalidException : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
					}	
									
				}
				
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamStateChanged()] Exit from streamStateChanged()");
	}

	public boolean conflictNotification(int xtvConflictType, int conflictIdentifier, int conflictReason) {
		TestLog.debug(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Inside conflictNotification()");
		Locator[] locators = null;
		DVBServiceLocator locator = null;
		EventList eventList = null;
		XTVEventLocator xtvLocator = null;

		TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Xtv Conflict Type : " + xtvConflictType);
		TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Conflict Identifier : " + conflictIdentifier);
		TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Conflict Reason : " + conflictReason);

		try {
			TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Opening session");
			int sessionHandle = ResourceConflictManager.getInstance().openConflictSession(conflictIdentifier);

			TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Getting conflict Event List");
			eventList = ResourceConflictManager.getInstance().getConflictEventList(conflictIdentifier, sessionHandle,QueryType.MONITORING_AFFECTING_SET);
			
			TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Event List Size is : "+eventList.size());
			for(int index = 0; index < eventList.size(); index++){
				
				TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Get XTVLocator ");
				xtvLocator = (XTVEventLocator) eventList.getEventLocatorAt(index);
				
				TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] XTVLocator id  : "+xtvLocator.getXTVEventId());
				
				if(xtvLocator.getXTVEventId() == 10000000){
					
					liveTuners++;
					
				} else {
					TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator1));
					TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator2));
				}
				
				
			}
			
			if(liveTuners > 0){
				TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Get Locators ");
				locators = ResourceConflictManager.getInstance().getConflictLiveLocators();

				TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Live Locators Size : "+locators);
				
				for (int i = 0; i < locators.length; i++) {
					TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Get Locator ");
					locator = (DVBServiceLocator) locators[i];

					TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Locator  : "+ i + " : " + locator.getType());
					TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Locator  : "+ i + " : " +locator.getServiceId());
				}
			}
			
			if(recordingTuners > 0){
				
			}
			
			switch (xtvConflictType) {
			case ConflictType.TUNER_IMMEDIATE:

				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog
							.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] ConflictReason.LIVE_CHANNEL_CHANGE notification ConflictType.TUNER_IMMEDIATE Recieved, PASS");
					setResult(PASS);
				} else if (conflictReason == ConflictReason.RECORD_STARTING) {
					TestLog
							.info("[PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP] [conflictNotification()]"
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					//setResult(PASS);
				} else {

					TestLog
							.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictReason);
					setResult(FAIL);
				}

				break;

			default:
				break;
			}

			/* Release ConflictIdentifier */
			// ResourceConflictManager.getInstance().releaseConflictIdentifier(conflictIdentifier);
			
			TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Closing session");
			 ResourceConflictManager.getInstance().closeConflictSession(conflictIdentifier, sessionHandle);
			
		} catch (ConflictException e) {
			TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] ConflictException : "+ e.getMessageId() + " : " + e.getMessage());
			// setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] InvalidLocatorException : "+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info(" [PIP_058_TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][conflictNotification()] Exit from conflictNotification()");
		return false;
	}
	
}
