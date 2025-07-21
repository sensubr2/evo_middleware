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
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemStatus;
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

public class PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP extends TestCase implements StreamStateListener,StreamRBListener,StreamSpeedListener {

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	Service service = null;
	Service thirdService = null;
	Event event = null;
	
	private RecordHelper recordHelper = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	private ConflictListenerImpl conflictListenerImpl = new ConflictListenerImpl();
	
	private XTVEventLocator xtvEventLocator = null;
	
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isRecordStarted = false;
	
	private int pipContextId = -1;
	private int liveTuners  = 0;
	private int recordingTuners = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] Inside init()");

		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] Get RecordHelper");
		recordHelper = new RecordHelper();

		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] Delete all recorded events");
		PIPSuite.deleteAllRecordedEvents();
		
		try {
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			try {
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Register Listener with StreamRBListener");
				streamManager.registerListener(StreamRBListener.RB_LISTENER,this);
				
				
			} catch (InvalidParameterException e1) {
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] InvalidLocatorException "+e1.getMessageId()+" : "+ e1.getMessage());
			}
			
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(0));
			
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] Wait for Sec");
			//stall(PIPSuite.TUNE_FOR_RB_STALL_TIME);
			
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Inside execute()");
		
		if(isMainTuned){
						
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Get PlaterContext Manager");
			playerContextManager = PlayerContextManager.getInstance();
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Create playerContextManager");
			
			//create MainWindow Context
			try {
				playerContexts = playerContextManager.getContext();
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Get PlayerContexts. Size : "+playerContexts.length);
			} catch (PlayerContextException e) {
				if(e.getMessageId() == PlayerContextException.GET_FAILED){
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Get Player Context Failed");
				}
			}
			
			//create PIP context
			for(int index = 0; index < playerContexts.length; index++){
				
				playerContext = playerContexts[index];
				
				if(!playerContext.isPrimary()){
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Add Listener with PIP PlayerContext");
					playerContext.addListener(listener);
					pipContextId = playerContext.getContextID();
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] PIP ContextId : "+pipContextId);
					break;
				} else {
					//mainContextId = playerContext.getContextID();
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] No PIP PlayerContext");
				}
			}

			try {
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Get Service");
				service = PIPSuite.getService(1);
				
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Tune to Locator in PIP Window");
				playerContext.select(service.getServiceLocator());
			} catch (PlayerContextException e) {
				if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Select ServiceLocator Operation failed");
				}
			}
			
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Wait for tune in pip");
			//stall(PIPSuite.TUNE_FOR_RB_STALL_TIME);
			
		}
		
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][unInit()] Inside unInit()");
		
		try {
			
			if(streamManager != null){
				TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
				
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][execute()] De Register Listener ");
				streamManager.deRegisterListener(StreamRBListener.RB_LISTENER,this);
				
			}
			
			if(isMainTuned){
				TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(recordHelper != null){
				
				TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
				
				TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] De Register RCMListener ");
				recordHelper.deRegisterRCMListener(conflictListenerImpl);
				
				if(isRecordStarted){
					
					TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator));
					
				}
			}
			
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] Remove Listener from PlayerContext");
				playerContext.removeListener(listener);
				
				TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] Stop PlayerContext");
				playerContext.stop();				
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[TuneRecordinginMainLiveinPIPTuneOtherServiceinMain][unInit()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		service = null;
		thirdService = null;
		event = null;
		recordHelper = null;
		listener = null;
		recordXtvEventListenerImpl = null;
		conflictListenerImpl = null;
		xtvEventLocator = null;
		
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][unInit()] Exit from unInit()");
	}
	
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			StreamStateEvent streamStateEvent  = null;
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
			if(playerContextEvent.getType() == PlayerContextEventType.EVENT_TYPE_STREAM_STATE ){
				
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
				streamStateEvent = (StreamStateEvent) playerContextEvent;
				
				if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
					
					if(streamStateEvent.getState() == StreamState.STREAM_STATE_STARTED){
						isPIPTuned = true;
						
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Requsting for RBStatus");
						SystemManager.getInstance().requestSystemStatus(SystemStatus.REVIEW_BUFFER);
					
					} else if(streamStateEvent.getState() == StreamState.STREAM_STATE_STOPPED ){
						isPIPTuned = false;
					}
					
				}
				
			}
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is PIP Tuned Status : "+isPIPTuned);
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}
		
		
	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog
				.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Inside streamSpeedChanged()");
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] streamType: " + streamType + "newSpeed: " + newSpeed);

		if(streamType == StreamType.RB_PLAYBACK){
			
			if (newSpeed == 0) {
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Paused on RB");
				
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Getting Event");
				event = PIPSuite.getEventfromService(service);
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Event name : "+event.getEventName());
				
				if(event != null){
					
					try {
						
						TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Registering Record Listeners ");
						recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
						
						TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Starting Record");
						recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
						xtvEventLocator = recordHelper.currLoc;
						
						TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Waiting for Record");
						stall(PIPSuite.RECORD_STALL_TIME);
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] InvalidException : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
					}	
									
				}
				
			} else {
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Paused on RB failed");
				setResult(FAIL);
			}
			
		} else {
			setResult(FAIL);
		}
		
		
		TestLog
				.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Exit from streamSpeedChanged()");
	}
	
	public void rbStateChanged(int newState) {
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] Inside rbStateChanged()");
		
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] NewState : "+ newState + " Pip Tuned Status : "+isPIPTuned);
		if(newState == StreamRBListener.RB_STARTED){
			if(isPIPTuned){
				//setResult(PASS);
				
				try {
					
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] Register Listener with StreamSpeedListener");
					streamManager.registerListener(StreamSpeedListener.STREAM_SPEED_LISTENER, this);
					
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] Setting speed to ZERO");
					streamManager.getStream().setSpeed(0);
					
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] Wait for live pause");
					stall(PIPSuite.LIVE_PAUSE_STALL_TIME);
					
					
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
				} catch (StreamException e) {
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
				} /*catch (PlayerContextException e) {
					TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] PlayerContextException "+e.getMessageId()+" : "+ e.getMessage());
				}*/
				
				
			} else {
				TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] Checking condition NewState is : "+newState);
				//setResult(FAIL);
			}
		} else {
			TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] NewState is : "+newState);
			//setResult(FAIL);
		}
				
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] Exit from rbStateChanged()");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamStateChanged()] Inside streamStateChanged()");
	    
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
	    
		if (streamType == StreamStateEvent.STREAM_TYPE_LIVE) {
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
			} else if(newState == StreamState.STREAM_STATE_STOPPED ){
				isMainTuned = false;
			}
			
		} 
		
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamStateChanged()] Is Main Tuned status : "+isMainTuned);
		
		TestLog.info("[PIP_063_LivePauseinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamStateChanged()] Exit from streamStateChanged()");
		
	}
	
	class RecordXtvEventListenerImpl implements RecordListener,XTVEventListener{

		
		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "+type);
			if (type == RecordNotificationType.RECORD_STARTED){
				
				if(!isRecordStarted){
					isRecordStarted = true;
					
					
					try {
						
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Registering RCMListener ");
						recordHelper.registerRCMListener(conflictListenerImpl);
						
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(2));
						
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Wait for tune in pip");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] PlayerContextException : " + e.getMessageId());
					        stall(PIPSuite.TUNE_STALL_TIME);
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Get Player Context Failed");
						}
					} catch (InvalidParameterException e) {
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
					}
					
				}
				
				//setResult(PASS);
				
		    } else {
				//setResult(FAIL);
			}
		}

		
		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {
			TestLog.info("[RecordXtvEventListenerImpl][xtvEventNotification()] xtvEventNotification Type : "+type);
			
		}
		
	}

	class ConflictListenerImpl implements ConflictListener{
		
		public boolean conflictNotification(int xtvConflictType,int conflictIdentifier, int conflictReason) {
			TestLog
					.info(" [ConflictListenerImpl][conflictNotification()] Inside conflictNotification()");
			Locator[] locators = null;
			DVBServiceLocator locator = null;
			EventList eventList = null;
			XTVEventLocator xtvLocator = null;

			TestLog.info(" [ConflictListenerImpl][conflictNotification()] Xtv Conflict Type : " + xtvConflictType);
			TestLog.info(" [ConflictListenerImpl][conflictNotification()] Conflict Identifier : " + conflictIdentifier);
			TestLog.info(" [ConflictListenerImpl][conflictNotification()] Conflict Reason : " + conflictReason);

			try {
				TestLog.info(" [ConflictListenerImpl][conflictNotification()] Opening session");
				int sessionHandle = ResourceConflictManager.getInstance().openConflictSession(conflictIdentifier);

				TestLog.info(" [ConflictListenerImpl][conflictNotification()] Getting conflict Event List");
				eventList = ResourceConflictManager.getInstance().getConflictEventList(conflictIdentifier, sessionHandle,QueryType.MONITORING_AFFECTING_SET);
				
				TestLog.info(" [ConflictListenerImpl][conflictNotification()] Event List Size is : "+eventList.size());
				for(int index = 0; index < eventList.size(); index++){
					
					TestLog.info(" [ConflictListenerImpl][conflictNotification()] Get XTVLocator ");
					xtvLocator = (XTVEventLocator) eventList.getEventLocatorAt(index);
					
					TestLog.info(" [ConflictListenerImpl][conflictNotification()] XTVLocator id  : "+xtvLocator.getXTVEventId());
					
					if(xtvLocator.getXTVEventId() == 10000000){
						
						liveTuners++;
						
					} else {
						TestLog.info(" [ConflictListenerImpl][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator));
					}
					
					
				}
				
				if(liveTuners > 0){
					TestLog.info(" [ConflictListenerImpl][conflictNotification()] Get Locators ");
					locators = ResourceConflictManager.getInstance().getConflictLiveLocators();

					for (int i = 0; i < locators.length; i++) {
						TestLog.info(" [ConflictListenerImpl][conflictNotification()] Get Locator ");
						locator = (DVBServiceLocator) locators[i];
						TestLog.info(" [ConflictListenerImpl][conflictNotification()] Locator  : "+ i + " : " + locator.getType());
						TestLog.info(" [ConflictListenerImpl][conflictNotification()] Locator  : "+ i + " : " +locator.getServiceId());
					}
				}
				
				if(recordingTuners > 0){
					
				}
				
				switch (xtvConflictType) {
				case ConflictType.TUNER_IMMEDIATE:

					if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
						TestLog
								.info(" [ConflictListenerImpl][conflictNotification()] ConflictReason.LIVE_CHANNEL_CHANGE notification ConflictType.TUNER_IMMEDIATE Recieved, PASS");
						
						setResult(PASS);
						
					} else if (conflictReason == ConflictReason.RECORD_STARTING) {
						TestLog
								.info("[ConflictListenerImpl] [conflictNotification()]"
										+ " Test case is executed in boundry condition Hence change in conflict reason");
						//setResult(PASS);
					} else {

						TestLog
								.info(" [ConflictListenerImpl][conflictNotification()] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
										+ conflictReason);
						setResult(FAIL);
					}

					break;

				default:
					break;
				}

								
				TestLog.info(" [ConflictListenerImpl][conflictNotification()] Closing session");
				ResourceConflictManager.getInstance().closeConflictSession(conflictIdentifier, sessionHandle);
				
			} catch (ConflictException e) {
				TestLog.info(" [ConflictListenerImpl][conflictNotification()] ConflictException : "+ e.getMessageId() + " : " + e.getMessage());
				// setResult(FAIL);
			} catch (InvalidLocatorException e) {
				TestLog.info(" [ConflictListenerImpl][conflictNotification()] InvalidLocatorException : "+ e.getMessageId() + " : " + e.getMessage());
			}

			TestLog
					.info(" [ConflictListenerImpl][conflictNotification()] Exit from conflictNotification()");
			return false;
		}
		
	}
	
}