package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PIPOLD.PIPSuite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.ContextSwapStatusListener;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemStatus;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

public class PIP_040_RecordInMainAfterSwap extends TestCase implements StreamStateListener, PlayerContextStatusListener, ContextSwapStatusListener, TimerListener, RecordListener{
	
	private SystemManager systemManager = null;
	private StreamManager streamManager = null;
	private TimerManager timerManager = null;
	
	//private PlayerContext[] playerContexts = null;
	//private PlayerContext playerContext = null;
	//private PlayerContext pipPlayerContext = null;
	//private PlayerContext mainPlayerContext = null;
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
	
	private RecordHelper recordHelper = null;
	private XTVEventLocator xtvEventLocator = null;
		
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isSwapped = false;
	private boolean isRecorded = false;
	
	//private int mainContextId = -1;
	//private int pipContextId = -1;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_040_RecordInMainAfterSwap][init()] Inside init()");
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		systemManager = SystemManager.getInstance();
		
		try {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL);
			TestLog.info("[PIP_040_RecordInMainAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_040_RecordInMainAfterSwap][init()] Wait for Tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] Inside execute()");
		
		try {
			
			if(timerManager != null){
				timerManager.deRegisterTimerListener(this);
			}
			
			TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);

						
			if(isMainTuned){
				
				TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
			
			if(isPIPTuned){
				
				PlayerContext pipPlayerContext = PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID);
				
				if(pipPlayerContext != null){
					
					TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] Remove Listener from Player Context");
					pipPlayerContext.removeListener(this);
					
					TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] Stop PIP Player Context");
					pipPlayerContext.stop();
					
				}
							
			}
			
			if(recordHelper != null){
				
				TestLog.info("[PIP_040_RecordInMainAfterSwap][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(this, null);
				
				if(isRecorded){
					
					TestLog.info("[PIP_040_RecordInMainAfterSwap][unInit()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator,CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_040_RecordInMainAfterSwap][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator));
					
				}
				
			}
			
		} catch (StreamException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] IllegalArgumetException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] BookingException : "+e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] InvalidLocatorException : "+e.getMessageId());
		}

		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][unInit()] Inside unInit()");
		
		systemManager = null;
		streamManager = null;
		timerManager = null;
		recordHelper = null;
		xtvEventLocator = null;
		pipServiceLocator = null;
		mainServiceLocator = null;
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][unInit()] Exit from unInit()");
	}
	
	
	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Inside streamStateChanged()");
		
		PlayerContext pipPlayerContext = null;
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				
								
				if(!isSwapped && !isMainTuned){

				
					isMainTuned = true;
					
					try {
						
						pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
						
						if(pipPlayerContext != null){
							
							TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Add Listener with PIP PlayerContext");
							pipPlayerContext.addListener(this);
							
							TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Tune to Locator in PIP Window");
							pipServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
							
							pipPlayerContext.select(pipServiceLocator);
							
							TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Wait for 10 Secs");
							stall(PIPSuite.TUNE_STALL_TIME);
							
						}					
						
					} catch (PlayerContextException e) {
						TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] PlayerContextException : "+e.getMessageId());
					}
					
					/*TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(this);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] PIP ContextId : "+pipContextId);
							} else {
								mainContextId = playerContext.getContextID();
								TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Main ContextId : "+mainContextId);
							}
						}
						
						TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Tune to Locator in PIP Window");
						pipServiceLocator = PIPSuite.getService(PIPSuite.PIP_CHANNEL).getServiceLocator();
						playerContext.select(pipServiceLocator);
						
						TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						
						TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
						
					}*/
					
				} else if (isSwapped){
					TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Success");
					
					try {
						
						Event event = streamManager.getStream().getCurrentDecoderEvent();
						
						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Event name : "+event.getEventName());
						
						if(event != null){
							
							recordHelper = new RecordHelper();
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Registering Record Listeners ");
							
							recordHelper.registerRecordListener(this, null);
							
							/*TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Delete all recorded events");
							PIPSuite.deleteAllRecordedEvents();*/
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Starting Record");
							recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
							
							xtvEventLocator = recordHelper.currLoc;
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Waiting  for Record");
							stall(PIPSuite.RECORD_STALL_TIME);
							
						}
						
						
					} catch (InvalidParameterException e) {
						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] InvalidException : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] StreamException : "+e.getMessageId());
					}									
					
					
				}
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][streamStateChanged()] Exit from streamStateChanged()");
	}
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
								
					if(!isSwapped && !isPIPTuned){
						isPIPTuned = true;
						
						TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Swapping PlayerContexts");
						PIPSuite.swapPlayerContext(this);
						
						TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Waiting for swapping");
						stall(PIPSuite.SWAP_STALL_TIME);
						
						/*try {
							TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Get MainPlayerContext");
							mainPlayerContext = playerContextManager.getContext(mainContextId);
							
							TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Get PipPlayerContext");
							pipPlayerContext = playerContextManager.getContext(pipContextId);
							
							TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Swap context");
							playerContextManager.swapContext(mainPlayerContext, pipPlayerContext, this);
							
							TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Remove listener");
							pipPlayerContext.removeListener(this);
							
							TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Wait for swap contexts");
							stall(PIPSuite.SWAP_STALL_TIME);
							
						} catch (PlayerContextException e) {
							TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()]PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
						} catch(IllegalArgumentException e){
							TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] IllegalArgumentException : "+e.getMessage());
						}*/
						
					} else if (isSwapped){
						//TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Success");
						//setResult(PASS);
					}
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
				}
				
			} else {
				TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Is PIP Status : "+isPIPTuned);
		TestLog.info("[PIP_040_RecordInMainAfterSwap][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	
	public void notifySwapStatus(int swapStatus) {
		
		DVBServiceLocator dvbServiceLocator = null;
		
		TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] Inside notifySwapStatus()");

		TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] Swapping Status : "+swapStatus);

		if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_SUCCESS){
			
			try {
				
				TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] Before Swap Context Values :");
				PIPSuite.printPlayerContextArray();
								
				dvbServiceLocator = PIPSuite.getLocatorFromPlyerContextArray(PIPSuite.PIP_CONTEXT_ID);
				
				if(dvbServiceLocator != null){
					
					TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] Comparing locators");
					boolean success = dvbServiceLocator.compareLocator(mainServiceLocator);
					TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] After Comparing locators : "+success);
					if(success){
						isSwapped = true;
						
						TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] Deregister Stream state listener");
						streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER,this);
						
						timerManager = TimerManager.getInstace();
						timerManager.registerTimerListener(this);
						
						stall(PIPSuite.WAIT_FOR_STREAMSTATE_CHECK_TIME);
						timerManager.setWaitTime(PIPSuite.STALL_FOR_STREAMSTATE_CHECK_TIME);
														
						
					} else {
						TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] Comparing locators failed. Success : "+success);
					}
					
				}				
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
			}	
			
			
		} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
			TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] Swap contexts failed ");
			setResult(FAIL);
		}
				
		TestLog.info("[PIP_040_RecordInMainAfterSwap][notifySwapStatus()] Exit from notifySwapStatus()");
	}
	
	
	public void waitTimeComplete() {
		
		try {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][waitTimeComplete()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
						
			TestLog.info("[PIP_040_RecordInMainAfterSwap][waitTimeComplete()] Request for System Status");
			systemManager.requestSystemStatus(SystemStatus.STREAM_STATE);
			
			stall(PIPSuite.STALL_CLEAR);
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_040_RecordInMainAfterSwap][waitTimeComplete()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
		}
		
	}
	
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.info("[PIP_040_RecordInMainAfterSwap][recordNotification()] RecordNotificationType : "+type);
		if (type == RecordNotificationType.RECORD_STARTED){
			
			isRecorded = true;
			
			TestLog.info("[PIP_040_RecordInMainAfterSwap][recordNotification()] TestCase is Passing");
			setResult(PASS);
			
	    } else {
			setResult(FAIL);
		}
	}
}
