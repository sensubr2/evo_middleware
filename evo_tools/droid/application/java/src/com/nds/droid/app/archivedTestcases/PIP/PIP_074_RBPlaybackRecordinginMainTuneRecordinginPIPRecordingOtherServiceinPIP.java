package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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

public class PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP extends TestCase implements StreamStateListener,StreamRBListener,StreamSpeedListener,TimerListener {

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
	private TimerManager timerManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private Service otherService = null;
	private Service mainService = null;
	private Service pipService = null;
	private Event otherEvent = null;
	private Event mainEvent = null;
	private Event pipEvent = null;
	
	private RecordHelper recordHelper = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	private ConflictListenerImpl conflictListenerImpl = new ConflictListenerImpl();
	private XTVEventLocator xtvEventLocator1 = null;
	private XTVEventLocator xtvEventLocator2 = null;
	private XTVEventLocator xtvEventLocator3 = null;
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isMainRecordStarted = false;
	private boolean isPipRecordStarted = false;
	private boolean isRBRewindStarted = false;
	
	private int pipContextId = -1;
	private int liveTuners  = 0;
	private int recordingTuners = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] Inside init()");

		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] Get RecordHelper");
		recordHelper = new RecordHelper();

		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] Delete all recorded events");
		PIPSuite.deleteAllRecordedEvents();
		
		try {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Register Listener with StreamRBListener");
			streamManager.registerListener(StreamRBListener.RB_LISTENER,this);
			
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] Get Service ");
			mainService = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] Tune in Main");
			streamManager.tune(mainService.getServiceLocator());
			
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] Wait for Sec");
			//stall(PIPSuite.TUNE_FOR_RB_STALL_TIME);
			
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Inside execute()");
		
		if(isMainTuned){
						
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Get PlaterContext Manager");
			playerContextManager = PlayerContextManager.getInstance();
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Create playerContextManager");
			
			//create MainWindow Context
			try {
				playerContexts = playerContextManager.getContext();
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Get PlayerContexts. Size : "+playerContexts.length);
			} catch (PlayerContextException e) {
				if(e.getMessageId() == PlayerContextException.GET_FAILED){
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Get Player Context Failed");
				}
			}
			
			//create PIP context
			for(int index = 0; index < playerContexts.length; index++){
				
				playerContext = playerContexts[index];
				
				if(!playerContext.isPrimary()){
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Add Listener with PIP PlayerContext");
					playerContext.addListener(listener);
					pipContextId = playerContext.getContextID();
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] PIP ContextId : "+pipContextId);
					break;
				} else {
					//mainContextId = playerContext.getContextID();
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] No PIP PlayerContext");
				}
			}

			try {
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Get Service");
				pipService = PIPSuite.getService(1);
				
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Tune to Locator in PIP Window");
				playerContext.select(pipService.getServiceLocator());
			} catch (PlayerContextException e) {
				if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Select ServiceLocator Operation failed");
				}
			}
			
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Wait for tune in pip");
			//stall(PIPSuite.TUNE_FOR_RB_STALL_TIME);
			
		}
		
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] Inside unInit()");
		
		XTVEvent xtvEvent = null;
		
		try {
			
			if(streamManager != null){
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(recordHelper != null){
				
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
				
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] De Register RCMListener ");
				recordHelper.deRegisterRCMListener(conflictListenerImpl);
				
				if(isMainRecordStarted){
					
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] Get current recording xtvEvent");
					xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(mainEvent.getEventLocator());
					
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator(),	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] Delete current Recorded event ");
					recordHelper.deleteRecord(xtvEvent);
					
				}
				
				if(isPipRecordStarted){
					
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] Get current recording xtvEvent");
					xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(pipEvent.getEventLocator());
					
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator(),	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] Delete current Recorded event ");
					recordHelper.deleteRecord(xtvEvent);
					
				}
			}
			
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] Remove Listener from PlayerContext");
				playerContext.removeListener(listener);
				
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] Stop PlayerContext");
				playerContext.stop();				
				
			}
			
			timerManager.deRegisterTimerListener(this);
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		otherService = null;
		mainService = null;
		pipService = null;
		otherEvent = null;
		mainEvent = null;
		pipEvent = null;
		recordHelper = null;
		listener = null;
		recordXtvEventListenerImpl = null;
		conflictListenerImpl = null;
		xtvEventLocator1 = null;
		xtvEventLocator2 = null;
		xtvEventLocator3 = null;
		timerManager = null;
		
		
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][unInit()] Exit from unInit()");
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
				.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] Inside streamSpeedChanged()");
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] streamType: " + streamType + "newSpeed: " + newSpeed);

		if(streamType == StreamType.RB_PLAYBACK){
			
			if (newSpeed == -1000) {
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Paused on RB");
				
				stall(1*60*1000);
				timerManager.setWaitTime(30*1000);
				
				isRBRewindStarted = true;
				
			} else if( newSpeed == 1000){
				
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] PlayBack on RB");
				
				TestLog.info("[TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamSpeedChanged()] Getting Event");
				mainEvent = PIPSuite.getEventfromService(mainService);
				TestLog.info("[TuneRecordinginMainTuneRecordingPIPTuneOtherServiceinPIP][streamSpeedChanged()] Event name : "+mainEvent.getEventName());
				
				if(mainEvent != null){
					
					try {
						
						TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] Registering Record Listeners ");
						recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
						
						TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] Starting Record");
						recordHelper.addXTVBooking(mainEvent, BookingType.SCHEDULER_RECORD);
						xtvEventLocator1 = recordHelper.currLoc;
						
						TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] waiting Record");
						stall(PIPSuite.RECORD_STALL_TIME);
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] InvalidException : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
					}	
									
				}
				
			} else {
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][streamSpeedChanged()] Paused on RB failed");
				setResult(FAIL);
			}
			
		} else {
			setResult(FAIL);
		}
		
		
		TestLog
				.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamSpeedChanged()] Exit from streamSpeedChanged()");
	}
	
	public void rbStateChanged(int newState) {
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][rbStateChanged()] Inside rbStateChanged()");
		
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][rbStateChanged()] NewState : "+ newState + " Pip Tuned Status : "+isPIPTuned);
		if(newState == StreamRBListener.RB_STARTED){
			if(isPIPTuned){
				//setResult(PASS);
				
				try {
					timerManager.registerTimerListener(this);
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][rbStateChanged()] InvalidException : "+e.getMessage());
				}
				stall(3*60*1000);
				timerManager.setWaitTime(2*60*1000);				
				
			} else {
				TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][rbStateChanged()] Checking condition NewState is : "+newState);
				//setResult(FAIL);
			}
		} else {
			TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][rbStateChanged()] NewState is : "+newState);
			//setResult(FAIL);
		}
				
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][rbStateChanged()] Exit from rbStateChanged()");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamStateChanged()] Inside streamStateChanged()");
	    
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
	    
		if (streamType == StreamStateEvent.STREAM_TYPE_LIVE) {
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
			} else if(newState == StreamState.STREAM_STATE_STOPPED ){
				isMainTuned = false;
			}
			
		} 
		
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamStateChanged()] Is Main Tuned status : "+isMainTuned);
		
		TestLog.info("[PIP_074_RBPlaybackRecordinginMainTuneRecordinginPIPRecordingOtherServiceinPIP][streamStateChanged()] Exit from streamStateChanged()");
		
	}
	
	class RecordXtvEventListenerImpl implements RecordListener,XTVEventListener{

		
		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "+type);
			if (type == RecordNotificationType.RECORD_STARTED){
				
				if(!isMainRecordStarted && (isMainTuned && isPIPTuned)){
					isMainRecordStarted = true;
					
					
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Getting Event");
					pipEvent = PIPSuite.getEventfromService(pipService);
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Event name : "+pipEvent.getEventName());
					
					if(pipEvent != null){
						
						try {
							
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Starting Record");
							recordHelper.addXTVBooking(pipEvent, BookingType.SCHEDULER_RECORD);
							xtvEventLocator2 = recordHelper.currLoc;
							
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Wait for Record");
							stall(PIPSuite.RECORD_STALL_TIME);
							
						} catch (InvalidParameterException e) {
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] InvalidException : "+e.getMessage());
						} catch (BookingException e) {
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (ConflictException e) {
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
						}	
										
					}
					
					
				} else if(isMainRecordStarted && !isPipRecordStarted){
					isPipRecordStarted = true;
					
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Getting Service");
					otherService = PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Getting Event");
					otherEvent = PIPSuite.getEventfromService(otherService);
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Event name : "+otherEvent.getEventName());
					
					if(otherEvent != null){
						
						try {
							
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Registering RCMListener ");
							recordHelper.registerRCMListener(conflictListenerImpl);
								
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Starting Record");
							xtvEventLocator3 = PIPSuite.addXTVBooking(otherEvent, BookingType.SCHEDULER_RECORD,true);
							
						} catch (InvalidParameterException e) {
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] InvalidException : "+e.getMessage());
						} catch (BookingException e) {
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (ConflictException e) {
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
						}	
										
					}
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Wait for  Record");
					stall(PIPSuite.RECORD_STALL_TIME);
						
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
						TestLog.info(" [ConflictListenerImpl][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator1));
						TestLog.info(" [ConflictListenerImpl][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator2));
						TestLog.info(" [ConflictListenerImpl][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator3));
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

					if (conflictReason == ConflictReason.RECORD_STARTING) {
						TestLog
								.info("[ConflictListenerImpl] [conflictNotification()]"
										+ " Test case is executed in boundry condition Hence change in conflict reason");
						setResult(PASS);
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

				/* Release ConflictIdentifier */
				// ResourceConflictManager.getInstance().releaseConflictIdentifier(conflictIdentifier);
				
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

	public void waitTimeComplete() {
		
		if(!isRBRewindStarted){
			
			try {
				
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][waitTimeComplete()] Register Listener with StreamSpeedListener");
				streamManager.registerListener(StreamSpeedListener.STREAM_SPEED_LISTENER, this);
				
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][waitTimeComplete()] Setting speed to ZERO");
				streamManager.getStream().setSpeed(-1000);
				
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][waitTimeComplete()] Wait for live pause");
				stall(PIPSuite.LIVE_PAUSE_STALL_TIME);
				
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][waitTimeComplete()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][waitTimeComplete()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
			}
			
		} else {
			
			try {
				
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][waitTimeComplete()] Setting speed to ZERO");
				streamManager.getStream().setSpeed(1000);
				
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][waitTimeComplete()] Wait for live pause");
				stall(10000);
				
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][waitTimeComplete()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("[PIP_071_RBPlaybackinMainTuneRecordinginPIPTuneOtherServiceinPIP][waitTimeComplete()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
			}
			
		}
		
	}
	
}