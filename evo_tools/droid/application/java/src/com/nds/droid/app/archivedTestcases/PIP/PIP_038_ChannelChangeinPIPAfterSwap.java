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
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;

public class PIP_038_ChannelChangeinPIPAfterSwap extends TestCase implements StreamStateListener, PlayerContextStatusListener, ContextSwapStatusListener, TimerListener{
	
	private StreamManager streamManager = null;
	private TimerManager timerManager = null;
		
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
		
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isSwapped = false;
	private boolean isPIPSecondtimeStreamStartedAfterSwap = false;
	/*private boolean isRBRewindStarted = false;*/
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][init()] Inside init()");
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		
		try {
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL);
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][init()] Wait for Tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][execute()] Inside execute()");
		
		try {
			
			if(timerManager != null){
				timerManager.deRegisterTimerListener(this);
			}
			
			/*TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);*/

						
			if(isMainTuned){
				
				TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][execute()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
			
			if(isPIPTuned){
				
				PlayerContext pipPlayerContext = PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID);
				
				if(pipPlayerContext != null){
					
					TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][execute()] Remove Listener from Player Context");
					pipPlayerContext.removeListener(this);
					
					TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][execute()] Stop PIP Player Context");
					pipPlayerContext.stop();
					
				}
							
			}
			
		} catch (StreamException e) {
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][execute()] IllegalArgumetException : "+e.getMessage());
		}
		
		if(isPIPSecondtimeStreamStartedAfterSwap){
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][unInit()] Inside unInit()");
		
		streamManager = null;
		timerManager = null;
		pipServiceLocator = null;
		mainServiceLocator = null;
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][unInit()] Exit from unInit()");
	}
	
	
	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Inside streamStateChanged()");
		
		PlayerContext pipPlayerContext = null;
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				
								
				if(!isSwapped && !isMainTuned){

				
					isMainTuned = true;
					
					try {
						
						pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
						
						if(pipPlayerContext != null){
							
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Add Listener with PIP PlayerContext");
							pipPlayerContext.addListener(this);
							
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Tune to Locator in PIP Window");
							pipServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
							
							pipPlayerContext.select(pipServiceLocator);
							
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Wait for 10 Secs");
							stall(PIPSuite.TUNE_STALL_TIME);
							
						}					
						
					} catch (PlayerContextException e) {
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] PlayerContextException : "+e.getMessageId());
					}
					
					/*TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(this);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] PIP ContextId : "+pipContextId);
							} else {
								mainContextId = playerContext.getContextID();
								TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Main ContextId : "+mainContextId);
							}
						}
						
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Tune to Locator in PIP Window");
						pipServiceLocator = PIPSuite.getService(PIPSuite.PIP_CHANNEL).getServiceLocator();
						playerContext.select(pipServiceLocator);
						
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
						
					}*/
					
				} 
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] Exit from streamStateChanged()");
	}
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
								
					if(!isSwapped && !isPIPTuned){
						isPIPTuned = true;
						
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Swapping PlayerContexts");
						PIPSuite.swapPlayerContext(this);
						
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Waiting for swapping");
						stall(PIPSuite.SWAP_STALL_TIME);
						
						/*try {
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Get MainPlayerContext");
							mainPlayerContext = playerContextManager.getContext(mainContextId);
							
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Get PipPlayerContext");
							pipPlayerContext = playerContextManager.getContext(pipContextId);
							
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Swap context");
							playerContextManager.swapContext(mainPlayerContext, pipPlayerContext, this);
							
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Remove listener");
							pipPlayerContext.removeListener(this);
							
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Wait for swap contexts");
							stall(PIPSuite.SWAP_STALL_TIME);
							
						} catch (PlayerContextException e) {
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()]PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
						} catch(IllegalArgumentException e){
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] IllegalArgumentException : "+e.getMessage());
						}*/
						
					} else if (isSwapped && !isPIPSecondtimeStreamStartedAfterSwap){
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Success");
						isPIPSecondtimeStreamStartedAfterSwap = true;
						isPIPTuned = true;
						stall(PIPSuite.STALL_CLEAR);
					}
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
					
					if(isSwapped){
						
						PlayerContext pipPlayerContext = null;
						
						try {
							
							pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
							
							if(pipPlayerContext != null){
																
								TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Tune to Locator in PIP Window");
								pipPlayerContext.select(PIPSuite.getServiceLocator(PIPSuite.OTHER_CHANNEL));
								
								TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Wait for 10 Secs");
								stall(PIPSuite.TUNE_STALL_TIME);
								
							}					
							
						} catch (PlayerContextException e) {
							TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][streamStateChanged()] PlayerContextException : "+e.getMessageId());
						}
						
					}
				}
				
			} else {
				TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Is PIP Status : "+isPIPTuned);
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	
	public void notifySwapStatus(int swapStatus) {
		TestLog
				.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Inside notifySwapStatus()");
		
		DVBServiceLocator dvbServiceLocator = null;
		
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Inside notifySwapStatus()");

		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Swapping Status : "+swapStatus);

		if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_SUCCESS){
			
			try {
				TestLog.info("[PIP_030_CheckingMainstatusAfterSwap][notifySwapStatus()] After Swap success Context Values :");
				PIPSuite.printPlayerContextArray();
				
				dvbServiceLocator = PIPSuite.getLocatorFromPlyerContextArray(PIPSuite.PIP_CONTEXT_ID);
				
				if(dvbServiceLocator != null){
					
					TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Comparing locators");
					boolean success = dvbServiceLocator.compareLocator(mainServiceLocator);
					TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] After Comparing locators : "+success);
					if(success){
						isSwapped = true;
						
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Deregister Stream state listener");
						streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER,this);
						
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Remove Listener with PlayerContext");
						PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID).removeListener(this);
						
						timerManager = TimerManager.getInstace();
						timerManager.registerTimerListener(this);
						
						stall(PIPSuite.WAIT_FOR_STREAMSTATE_CHECK_TIME);
						timerManager.setWaitTime(PIPSuite.STALL_FOR_STREAMSTATE_CHECK_TIME);
														
						
					} else {
						TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Comparing locators failed. Success : "+success);
					}
					
				} else {
					TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Invalid locator : "+dvbServiceLocator);
				}
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
			}	
			
			
		} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Swap contexts failed ");
			setResult(FAIL);
		}
				
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][notifySwapStatus()] Exit from notifySwapStatus()");
	}
	
	
	public void waitTimeComplete() {
		
		PlayerContext pipPlayerContext;
		
		try {
			
			pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
			
			if(pipPlayerContext != null){
				
				TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][waitTimeComplete()] Add Listener with PlayerContext");
				pipPlayerContext.addListener(this);
				
				TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][waitTimeComplete()] Request for System Status");
				if(isPIPStarted(pipPlayerContext.getCurrentStatus(PlayerContextEventType.EVENT_TYPE_STREAM_STATE))){
					pipPlayerContext.stop();
				}
				
			}
				
			stall(PIPSuite.STOP_STALL_TIME);
			
		} catch (PlayerContextException e) {
			TestLog
					.info("[PIP_038_ChannelChangeinPIPAfterSwap][waitTimeComplete()] PlayerContextException : "+e.getMessageId());
		}
		
	}
	
	public boolean isPIPStarted(PlayerContextEvent playerContextEvent){
		
		boolean result = false;
		StreamStateEvent event = null;
		TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][isPIPStarted()] Event Type : "+playerContextEvent.getType());
		if(playerContextEvent.getType() == PlayerContextEventType.EVENT_TYPE_STREAM_STATE){
			
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][isPIPStarted()] Got StreamStaeEvent");
			event = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_038_ChannelChangeinPIPAfterSwap][isPIPStarted()] Event State : "+event.getState()+" Type : "+event.getStreamType());
			if(event.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE && event.getState() == StreamStateEvent.STREAM_STATE_STARTED){
				
				result = true;
				
			}
			
		}
		return result;
		
	}
	
}
