package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemStatus;

public class PIP_036_RBinMainAfterSwap extends TestCase implements StreamRBListener, ContextSwapStatusListener, PlayerContextStatusListener, StreamStateListener, TimerListener {
	
	private StreamManager streamManager = null;
	
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
	private SystemManager systemManager = null;
	private TimerManager timerManager = null;
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isSwapped = false;
	/*private boolean isRBPlayBackStarted = false;
	private boolean isRBRewindStarted = false;*/
	
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_036_RBinMainAfterSwap][init()] Inside init()");
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][init()] Get SystemManager");
		systemManager = SystemManager.getInstance();
		
		try {
			TestLog.info("[PIP_036_RBinMainAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL);
			TestLog.info("[PIP_036_RBinMainAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_036_RBinMainAfterSwap][init()] Wait for Tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_036_RBinMainAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_036_RBinMainAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_036_RBinMainAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_036_RBinMainAfterSwap][execute()] Inside execute()");
		
		try {
						
			TestLog.info("[PIP_036_RBinMainAfterSwap][execute()] De Register RB Listener from SteramManager");
			streamManager.deRegisterListener(StreamListener.RB_LISTENER, this);
			
			if(isMainTuned){
				
				TestLog.info("[PIP_036_RBinMainAfterSwap][execute()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
			
			if(isPIPTuned){
				
				PlayerContext pipPlayerContext = PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID);
				
				if(pipPlayerContext != null){
					
					TestLog.info("[PIP_036_RBinMainAfterSwap][execute()] Stop PIP Player Context");
					pipPlayerContext.stop();
					
				}
							
			}
			
			
		} catch (StreamException e1) {
			TestLog.info("[PIP_036_RBinMainAfterSwap][execute()] StreamException : "+e1.getMessageId()+" : "+ e1.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_036_RBinMainAfterSwap][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_036_RBinMainAfterSwap][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_036_RBinMainAfterSwap][execute()] IllegalArgumetException : "+e.getMessage());
		}

		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][unInit()] Inside unInit()");
		
				
		streamManager = null;
		systemManager = null;
		pipServiceLocator = null;
		mainServiceLocator = null;
		timerManager = null;
		
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][unInit()] Exit from unInit()");
	}
	
	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] Inside streamStateChanged()");
		
		PlayerContext pipPlayerContext = null;
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				
				isMainTuned = true;
				
				if(!isSwapped){

					try {
						
						pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
						
						if(pipPlayerContext != null){
							
							TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] Add Listener with PIP PlayerContext");
							pipPlayerContext.addListener(this);
							
							TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] Tune to Locator in PIP Window");
							pipServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
							
							pipPlayerContext.select(pipServiceLocator);
							
							TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] Wait for 10 Secs");
							stall(PIPSuite.TUNE_STALL_TIME);
							
						}					
						
					} catch (PlayerContextException e) {
						TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] PlayerContextException : "+e.getMessageId());
					}
					
				}
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][streamStateChanged()] Exit from streamStateChanged()");
	}
	
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					isPIPTuned = true;
					
					TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Swapping PlayerContexts");
					PIPSuite.swapPlayerContext(this);
					
					TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Remove listener");
					PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID).removeListener(this);
					
					TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Waiting for swapping");
					stall(PIPSuite.SWAP_STALL_TIME);
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
				}
				
			} else {
				TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Is PIP Status : "+isPIPTuned);
		TestLog.info("[PIP_036_RBinMainAfterSwap][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	public void notifySwapStatus(int swapStatus) {
		DVBServiceLocator dvbServiceLocator = null;
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] Inside notifySwapStatus()");

		TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] Swapping Status : "+swapStatus);

		if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_SUCCESS){
					
			try {
				
				dvbServiceLocator = PIPSuite.getLocatorFromPlyerContextArray(PIPSuite.PIP_CONTEXT_ID);
				
				if(dvbServiceLocator != null){
					
					TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] Comparing locators");
					boolean success = dvbServiceLocator.compareLocator(mainServiceLocator);
					TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] After Comparing locators : "+success);
					if(success){
						isSwapped = true;
												
						TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()]De Register StreamStateListener from SteramManager");
						streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
														
						TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] Register RB listener");
						streamManager.registerListener(StreamRBListener.RB_LISTENER,this);
						
						timerManager = TimerManager.getInstace();
						timerManager.registerTimerListener(this);
						
						stall(PIPSuite.WAIT_FOR_RB_CHECK_TIME);
						timerManager.setWaitTime(PIPSuite.STALL_FOR_RB_CHECK_TIME);
						
						
					} else {
						TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] Comparing locators failed. Success : "+success);
					}
					
				} else {
					TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] Invalid locator : "+dvbServiceLocator);
				}
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
			}	
			
			
		} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
			TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] Swap contexts failed ");
			setResult(FAIL);
		}
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][notifySwapStatus()] Exit from notifySwapStatus()");
	}
	
		
	public void rbStateChanged(int newState) {
		TestLog.info("[PIP_036_RBinMainAfterSwap][rbStateChanged()] Inside rbStateChanged()");
		
		if(newState == StreamRBListener.RB_STARTED){
			TestLog.info("[PIP_036_RBinMainAfterSwap][rbStateChanged()] RB started Successfully ");
			if(isSwapped){
				setResult(PASS);
			} else {
				setResult(FAIL);
			}			
		} else if(newState == StreamRBListener.RB_STOPPED) {
			TestLog.info("[PIP_036_RBinMainAfterSwap][rbStateChanged()] RB stopped ");
		}
		
		stall(PIPSuite.STALL_CLEAR);
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][rbStateChanged()] Exit from rbStateChanged()");
	}

	public void waitTimeComplete() {
		TestLog.info("[PIP_036_RBinMainAfterSwap][waitTimeComplete()] Inside waitTimeComplete()");
				
		if(isSwapped){
			
			isMainTuned = true;
			isPIPTuned = true;
			
			TestLog.info("[PIP_036_RBinMainAfterSwap][waitTimeComplete()] Request for System Status");
			systemManager.requestSystemStatus(SystemStatus.REVIEW_BUFFER);
			
			TestLog.info("[PIP_036_RBinMainAfterSwap][waitTimeComplete()] Wait for RB status ");
			stall(PIPSuite.STALL_FOR_RB_CHECK_TIME);
			
		} else {
			TestLog.debug("Swap contexts failed");
		}
		
		TestLog.info("[PIP_036_RBinMainAfterSwap][waitTimeComplete()] Exit from waitTimeComplete()");
		
	}
	
}

