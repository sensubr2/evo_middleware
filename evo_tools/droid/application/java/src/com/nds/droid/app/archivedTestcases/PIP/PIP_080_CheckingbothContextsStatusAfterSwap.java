package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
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
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemStatus;

public class PIP_080_CheckingbothContextsStatusAfterSwap extends TestCase implements StreamStateListener, PlayerContextStatusListener, ContextSwapStatusListener, TimerListener {
	
	private StreamManager streamManager = null;
	
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
	private SystemManager systemManager = null;
	private TimerManager timerManager;
	
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isMainFirstTuned = false;
    private boolean isMainSecondtimeTuned = false;
	private boolean isSwapped = false;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][init()] Inside init()");
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		systemManager = SystemManager.getInstance();
		
		try {
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL);
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][init()] Wait for Tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] Inside execute()");
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] Ending time for Listener : "+EPGTime.getUTCCurrentTime());
		if(isSwapped){
			
			try {
				
				if(timerManager != null){
					timerManager.deRegisterTimerListener(this);
				}
				
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] De Register StreamStateListener from SteramManager");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);

							
				if(isMainTuned){
					
					TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] Stop stream");
					streamManager.getStream().stop(); 
																
				}
				
				if(isPIPTuned){
					
					TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] Stop PIP Player Context");
					PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID).stop();
								
				}
				
			} catch (StreamException e) {
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] InvalidParameterException : " + e.getMessage());
			} catch (PlayerContextException e) {
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (IllegalArgumentException e) {
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] IllegalArgumetException : "+e.getMessage());
			}
			

			stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
			
			
			
			
		} else {
			TestLog.debug("Swap contexts failed");
		}

		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][unInit()] Inside unInit()");
		
		
		
		streamManager = null;
		systemManager = null;
				
	
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][unInit()] Exit from unInit()");
	}
	
	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] Inside streamStateChanged()");
		
		PlayerContext pipPlayerContext = null;
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				
				isMainTuned = true;
				
				if(!isSwapped && !isMainFirstTuned){

					isMainFirstTuned = true;
					
					try {
						
						pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
						
						if(pipPlayerContext != null){
							
							TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] Add Listener with PIP PlayerContext");
							pipPlayerContext.addListener(this);
							
							TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] Tune to Locator in PIP Window");
							pipServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
							
							pipPlayerContext.select(pipServiceLocator);
							
							TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] Wait for 10 Secs");
							stall(PIPSuite.TUNE_STALL_TIME);
							
						}					
						
					} catch (PlayerContextException e) {
						TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] PlayerContextException : "+e.getMessageId());
					}
					
				} else if (isSwapped && !isMainSecondtimeTuned){
					TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] Success");
                    isMainSecondtimeTuned = true;
					
                    if(isPIPStarted()){
                    	setResult(PASS);
                    } else {
                    	setResult(FAIL);
                    }
                    
					
					
				} /*else if (isSwapped && isMainSecondtimeTuned){
                    setResult(PASS);
                                 
                } else {
                	setResult(FAIL);
                }*/
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][streamStateChanged()] Exit from streamStateChanged()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					//isPIPTuned = true;
								
					if(!isSwapped && !isPIPTuned){
						isPIPTuned = true;
						
						TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Swapping PlayerContexts");
						PIPSuite.swapPlayerContext(this);
						
						TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Waiting for swapping");
						stall(PIPSuite.SWAP_STALL_TIME);
						
					} else if (isSwapped){
						TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Success");
						//setResult(PASS);
					} else {
						isPIPTuned = true;
					}
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
				}
				
			} else {
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Is PIP Status : "+isPIPTuned);
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	public void notifySwapStatus(int swapStatus) {
		
		DVBServiceLocator dvbServiceLocator = null;
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Inside notifySwapStatus()");

		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Swapping Status : "+swapStatus);

		if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_SUCCESS){
			
			try {
				
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] After Swap success Context Values :");
				PIPSuite.printPlayerContextArray();
				
				dvbServiceLocator = PIPSuite.getLocatorFromPlyerContextArray(PIPSuite.PIP_CONTEXT_ID);
				
				if(dvbServiceLocator != null){
					
					TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Comparing locators");
					boolean success = dvbServiceLocator.compareLocator(mainServiceLocator);
					TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] After Comparing locators : "+success);
					if(success){
						isSwapped = true;
						isPIPTuned = true;
						
						TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Register Stream state listener");
						streamManager.deRegisterListener(StreamRBListener.STREAM_STATE_LISTENER,this);
						
						TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Remove Listener from Player Context");
						PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID).removeListener(this);
						
						TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Before stall : "+EPGTime.getUTCCurrentTime());
						
						timerManager = TimerManager.getInstace();
						timerManager.registerTimerListener(this);
						
						stall(PIPSuite.WAIT_FOR_RB_CHECK_TIME);
						timerManager.setWaitTime(PIPSuite.STALL_FOR_RB_CHECK_TIME);
						
						
					} else {
						TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Comparing locators failed. Success : "+success);
					}
					
				} else {
					TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Invalid locator : "+dvbServiceLocator);
				}
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
			}	
			
			
		} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Swap contexts failed ");
			setResult(FAIL);
		}
		
		TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][notifySwapStatus()] Exit from notifySwapStatus()");
	}

	public void waitTimeComplete() {
		
		try {
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][waitTimeComplete()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
						
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][waitTimeComplete()] Request for System Status");
			systemManager.requestSystemStatus(SystemStatus.STREAM_STATE);
			
			
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][waitTimeComplete()] Wait for Current status of main ");
			stall(PIPSuite.TUNE_STALL_TIME);
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][waitTimeComplete()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
		}
		
	}

	public boolean isPIPStarted(){
		
		boolean result = false;
		
		PlayerContext pipPlayerContext;
		PlayerContextEvent playerContextEvent = null;
		StreamStateEvent event = null;
		
		pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
		
		try {
			playerContextEvent = pipPlayerContext.getCurrentStatus(PlayerContextEventType.EVENT_TYPE_STREAM_STATE);
			
			if(playerContextEvent != null){
				
				TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][isPIPStarted()] Event Type : "+playerContextEvent.getType());
				if(playerContextEvent.getType() == PlayerContextEventType.EVENT_TYPE_STREAM_STATE){
					
					TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][isPIPStarted()] Got StreamStaeEvent");
					event = (StreamStateEvent) playerContextEvent;
					TestLog.info("[PIP_080_CheckingbothContextsStatusAfterSwap][isPIPStarted()] Event State : "+event.getState()+" Type : "+event.getStreamType());
					if(event.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
						
						if(event.getState() == StreamStateEvent.STREAM_STATE_STARTED){
							result = true;
						} else if(event.getState() == StreamStateEvent.STREAM_STATE_STOPPED){
							result = false;
						}
						
					}
					
				} 
				
			}
			
		} catch (PlayerContextException e) {
			TestLog
					.info("[PIP_080_CheckingbothContextsStatusAfterSwap][isPIPStarted()] PlayerContextException : "+e.getMessageId());
		}
		
		return result;
		
	}
	
}