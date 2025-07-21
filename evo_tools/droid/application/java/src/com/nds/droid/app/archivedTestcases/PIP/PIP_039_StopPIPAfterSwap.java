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

public class PIP_039_StopPIPAfterSwap extends TestCase implements StreamStateListener, PlayerContextStatusListener, ContextSwapStatusListener, TimerListener{
	
	private StreamManager streamManager = null;
	private TimerManager timerManager = null;
		
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
		
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isSwapped = false;
	private boolean isStreamStoppedAfterSwap = false;
	/*private boolean isRBRewindStarted = false;*/
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		System.out.println("[PIP_039_StopPIPAfterSwap][init()] Inside init()");
		
		System.out.println("[PIP_039_StopPIPAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		
		try {
			System.out.println("[PIP_039_StopPIPAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL);
			System.out.println("[PIP_039_StopPIPAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			System.out.println("[PIP_039_StopPIPAfterSwap][init()] Wait for Tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			System.out.println("[PIP_039_StopPIPAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			System.out.println("[PIP_039_StopPIPAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			System.out.println("[PIP_039_StopPIPAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		System.out.println("[PIP_039_StopPIPAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		System.out.println("[PIP_039_StopPIPAfterSwap][execute()] Inside execute()");
		
		try {
			
			if(timerManager != null){
				timerManager.deRegisterTimerListener(this);
			}
			
			/*System.out.println("[PIP_039_StopPIPAfterSwap][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);*/

						
			if(isMainTuned){
				
				System.out.println("[PIP_039_StopPIPAfterSwap][execute()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
			
			if(isPIPTuned){
				
				PlayerContext pipPlayerContext = PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID);
				
				if(pipPlayerContext != null){
					
					System.out.println("[PIP_039_StopPIPAfterSwap][execute()] Remove Listener from Player Context");
					pipPlayerContext.removeListener(this);
					
					System.out.println("[PIP_039_StopPIPAfterSwap][execute()] Stop PIP Player Context");
					pipPlayerContext.stop();
					
				}
							
			}
			
		} catch (StreamException e) {
			System.out.println("[PIP_039_StopPIPAfterSwap][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		} catch (PlayerContextException e) {
			System.out.println("[PIP_039_StopPIPAfterSwap][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			System.out.println("[PIP_039_StopPIPAfterSwap][execute()] IllegalArgumetException : "+e.getMessage());
		}
		
		if(isStreamStoppedAfterSwap){
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		System.out.println("[PIP_039_StopPIPAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		System.out.println("[PIP_039_StopPIPAfterSwap][unInit()] Inside unInit()");
		
		streamManager = null;
		timerManager = null;
		pipServiceLocator = null;
		mainServiceLocator = null;
		
		System.out.println("[PIP_039_StopPIPAfterSwap][unInit()] Exit from unInit()");
	}
	
	
	public void streamStateChanged(int streamType, int newState) {
		
		System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Inside streamStateChanged()");
		
		PlayerContext pipPlayerContext = null;
		
		System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				
								
				if(!isSwapped && !isMainTuned){

				
					isMainTuned = true;
					
					try {
						
						pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
						
						if(pipPlayerContext != null){
							
							System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Add Listener with PIP PlayerContext");
							pipPlayerContext.addListener(this);
							
							System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Tune to Locator in PIP Window");
							pipServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
							
							pipPlayerContext.select(pipServiceLocator);
							
							System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Wait for 10 Secs");
							stall(PIPSuite.TUNE_STALL_TIME);
							
						}					
						
					} catch (PlayerContextException e) {
						System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] PlayerContextException : "+e.getMessageId());
					}
					
					/*System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(this);
								pipContextId = playerContext.getContextID();
								System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] PIP ContextId : "+pipContextId);
							} else {
								mainContextId = playerContext.getContextID();
								System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Main ContextId : "+mainContextId);
							}
						}
						
						System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Tune to Locator in PIP Window");
						pipServiceLocator = PIPSuite.getService(PIPSuite.PIP_CHANNEL).getServiceLocator();
						playerContext.select(pipServiceLocator);
						
						System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						
						System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
						
					}*/
					
				} 
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		System.out.println("[PIP_039_StopPIPAfterSwap][streamStateChanged()] Exit from streamStateChanged()");
	}
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		StreamStateEvent streamStateEvent = null;
		System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
								
					if(!isSwapped && !isPIPTuned){
						isPIPTuned = true;
						
						System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Swapping PlayerContexts");
						PIPSuite.swapPlayerContext(this);
						
						System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Waiting for swapping");
						stall(PIPSuite.SWAP_STALL_TIME);
						
						/*try {
							System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Get MainPlayerContext");
							mainPlayerContext = playerContextManager.getContext(mainContextId);
							
							System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Get PipPlayerContext");
							pipPlayerContext = playerContextManager.getContext(pipContextId);
							
							System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Swap context");
							playerContextManager.swapContext(mainPlayerContext, pipPlayerContext, this);
							
							System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Remove listener");
							pipPlayerContext.removeListener(this);
							
							System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Wait for swap contexts");
							stall(PIPSuite.SWAP_STALL_TIME);
							
						} catch (PlayerContextException e) {
							System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()]PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
						} catch(IllegalArgumentException e){
							System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] IllegalArgumentException : "+e.getMessage());
						}*/
						
					}
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
					
					if(isSwapped){
						
						isStreamStoppedAfterSwap = true;
						
					}
				}
				
			} else {
				System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}			
			break;
			
		default:
			break;
		} 
		
		System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Is PIP Status : "+isPIPTuned);
		System.out.println("[PIP_039_StopPIPAfterSwap][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	
	public void notifySwapStatus(int swapStatus) {
		TestLog
				.info("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Inside notifySwapStatus()");
		
		DVBServiceLocator dvbServiceLocator = null;
		
		System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Inside notifySwapStatus()");

		System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Swapping Status : "+swapStatus);

		if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_SUCCESS){
			
			try {
				System.out.println("[PIP_030_CheckingMainstatusAfterSwap][notifySwapStatus()] After Swap success Context Values :");
				PIPSuite.printPlayerContextArray();
				
				dvbServiceLocator = PIPSuite.getLocatorFromPlyerContextArray(PIPSuite.PIP_CONTEXT_ID);
				
				if(dvbServiceLocator != null){
					
					System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Comparing locators");
					boolean success = dvbServiceLocator.compareLocator(mainServiceLocator);
					System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] After Comparing locators : "+success);
					if(success){
						isSwapped = true;
						
						System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Deregister Stream state listener");
						streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER,this);
						
						System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Remove Listener with PlayerContext");
						PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID).removeListener(this);
						
						timerManager = TimerManager.getInstace();
						timerManager.registerTimerListener(this);
						
						stall(PIPSuite.WAIT_FOR_STREAMSTATE_CHECK_TIME);
						timerManager.setWaitTime(PIPSuite.STALL_FOR_STREAMSTATE_CHECK_TIME);
														
						
					} else {
						System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Comparing locators failed. Success : "+success);
					}
					
				} else {
					System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Invalid locator : "+dvbServiceLocator);
				}
				
			} catch (InvalidParameterException e) {
				System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
			} catch (InvalidLocatorException e) {
				System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
			}	
			
			
		} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
			System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Swap contexts failed ");
			setResult(FAIL);
		}
				
		System.out.println("[PIP_039_StopPIPAfterSwap][notifySwapStatus()] Exit from notifySwapStatus()");
	}
	
	
	public void waitTimeComplete() {
		
		PlayerContext pipPlayerContext;
		
		try {
			
			pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
			
			if(pipPlayerContext != null){
				
				System.out.println("[PIP_039_StopPIPAfterSwap][waitTimeComplete()] Add Listener with PlayerContext");
				pipPlayerContext.addListener(this);
				
				System.out.println("[PIP_039_StopPIPAfterSwap][waitTimeComplete()] Request for System Status");
				if(isPIPStarted(pipPlayerContext.getCurrentStatus(PlayerContextEventType.EVENT_TYPE_STREAM_STATE))){
					pipPlayerContext.stop();
				}
				
			}
				
			stall(PIPSuite.STOP_STALL_TIME);
			
		} catch (PlayerContextException e) {
			TestLog
					.info("[PIP_039_StopPIPAfterSwap][waitTimeComplete()] PlayerContextException : "+e.getMessageId());
		}
		
	}
	
	public boolean isPIPStarted(PlayerContextEvent playerContextEvent){
		
		boolean result = false;
		StreamStateEvent event = null;
		System.out.println("[PIP_039_StopPIPAfterSwap][isPIPStarted()] Event Type : "+playerContextEvent.getType());
		if(playerContextEvent.getType() == PlayerContextEventType.EVENT_TYPE_STREAM_STATE){
			
			System.out.println("[PIP_039_StopPIPAfterSwap][isPIPStarted()] Got StreamStaeEvent");
			event = (StreamStateEvent) playerContextEvent;
			System.out.println("[PIP_039_StopPIPAfterSwap][isPIPStarted()] Event State : "+event.getState()+" Type : "+event.getStreamType());
			if(event.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE && event.getState() == StreamStateEvent.STREAM_STATE_STARTED){
				
				result = true;
				
			}
			
		}
		return result;
		
	}
	
}
