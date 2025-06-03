package com.nds.droid.app.testcases.PIP;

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

/**
 * @author chandrababuk
 *
 */
public class PIP_029_SwapWindows extends TestCase implements StreamStateListener,PlayerContextStatusListener,ContextSwapStatusListener {
	
	private StreamManager streamManager = null;
			
	//private PlayerContext[] playerContexts = null;
	//private PlayerContext playerContext = null;
	//private PlayerContext pipPlayerContext = null;
	//private PlayerContext mainPlayerContext = null;
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	
	
	//private int mainContextId = -1;
	//private int pipContextId = -1;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_029_SwapWindows][init()] Inside init()");

		TestLog.info("[PIP_029_SwapWindows][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		try {
			TestLog.info("[PIP_029_SwapWindows][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL);
			TestLog.info("[PIP_029_SwapWindows][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_029_SwapWindows][init()] Wait for 2 Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_029_SwapWindows][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_029_SwapWindows][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_029_SwapWindows][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_029_SwapWindows][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_029_SwapWindows][execute()] Inside execute()");
		
		try {
			
			TestLog.info("[PIP_029_SwapWindows][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);

			if(isMainTuned){
				
				TestLog.info("[PIP_029_SwapWindows][execute()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
						
			if(isPIPTuned){
			
				PlayerContext pipPlayerContext = PIPSuite.getPlayerContextWithPlayerContextID(PIPSuite.PIP_CONTEXT_ID);
				
				if(pipPlayerContext != null){
					
					TestLog.info("[PIP_029_SwapWindows][execute()] Remove Listener from Player Context");
					pipPlayerContext.removeListener(this);
					
					TestLog.info("[PIP_029_SwapWindows][execute()] Stop PIP Player Context");
					pipPlayerContext.stop();
					
				}
							
			}
									
		} catch (StreamException e1) {
			TestLog.info("[PIP_029_SwapWindows][execute()] StreamException : "+e1.getMessageId()+" : "+ e1.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_029_SwapWindows][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_029_SwapWindows][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_029_SwapWindows][execute()] IllegalArgumetException : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);

		TestLog.info("[PIP_029_SwapWindows][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_029_SwapWindows][unInit()] Inside unInit()");
		
		streamManager = null;
		//playerContexts = null;
		//playerContext = null;
		//pipPlayerContext = null;
		//mainPlayerContext = null;
		pipServiceLocator = null;
		mainServiceLocator = null;
			
		TestLog.info("[PIP_029_SwapWindows][unInit()] Exit from unInit()");
	}
	
	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Inside streamStateChanged()");
		
		PlayerContext pipPlayerContext = null;
		
		TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				try {
										
					pipPlayerContext = PIPSuite.getPlayerContextFromPlayerContextArray(PIPSuite.PIP_CONTEXT_ID);
					
					if(pipPlayerContext != null){
						
						TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Add Listener with PIP PlayerContext");
						pipPlayerContext.addListener(this);
						
						TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Tune to Locator in PIP Window");
						pipServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
						
						pipPlayerContext.select(pipServiceLocator);
						
						TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Wait for 10 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					}					
					
				} catch (PlayerContextException e) {
					TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] PlayerContextException : "+e.getMessageId());
				}
				
				
				
				/*TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
				
				TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Create playerContextManager");
				//create MainWindow Context
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(this);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] PIP ContextId : "+pipContextId);
							//break;
						} else {
							mainContextId = playerContext.getContextID();
							TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Main ContextId : "+mainContextId);
						}
					}
					
					TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Tune to Locator in PIP Window");
					pipServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
					playerContext.select(pipServiceLocator);
					
					TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Wait for 2 Secs");
					stall(PIPSuite.TUNE_STALL_TIME);
					
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Get Player Context Failed");
					}
				}*/
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_029_SwapWindows][streamStateChanged()] Exit from streamStateChanged()");
	}

	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_029_SwapWindows][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_029_SwapWindows][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog.info("[PIP_029_SwapWindows][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_029_SwapWindows][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					isPIPTuned = true;
					
					TestLog.info("[PIP_029_SwapWindows][receivePlayerContextUpdate()] Swapping PlayerContexts");
					PIPSuite.swapPlayerContext(this);
					
					TestLog.info("[PIP_029_SwapWindows][receivePlayerContextUpdate()] Waiting for swapping");
					stall(PIPSuite.SWAP_STALL_TIME);
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_029_SwapWindows][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
				}
				
			} else {
				TestLog.info("[PIP_029_SwapWindows][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}			
			break;
			
		default:
			break;
		} 
		TestLog.info("[PIP_029_SwapWindows][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	public void notifySwapStatus(int swapStatus) {
		Locator locator = null;
		DVBServiceLocator dvbServiceLocator = null;
		TestLog.info("[PIP_029_SwapWindows][notifySwapStatus()] Inside notifySwapStatus()");

		TestLog.info("[PIP_029_SwapWindows][notifySwapStatus()] Swapping Status : "+swapStatus);

		if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_SUCCESS){
			
			TestLog.info("[PIP_029_SwapWindows][notifySwapStatus()] After Swap success Context Values :");
			PIPSuite.printPlayerContextArray();
			
			dvbServiceLocator = PIPSuite.getLocatorFromPlyerContextArray(PIPSuite.PIP_CONTEXT_ID);
			
			if(dvbServiceLocator != null){
				
				TestLog.info("[PIP_029_SwapWindows][notifySwapStatus()] Comparing locators");
				TestLog
						.info("[PIP_029_SwapWindows][notifySwapStatus()] dvbServiceLocator : "+dvbServiceLocator+ " pipServiceLocator:  "+pipServiceLocator);
				boolean success = false;
				try {
					success = dvbServiceLocator.compareLocator( mainServiceLocator);
				} catch (InvalidLocatorException e) {
					TestLog
							.info("[PIP_029_SwapWindows][notifySwapStatus()]");
				}
				
				TestLog.info("[PIP_029_SwapWindows][notifySwapStatus()] After Comparing locators : "+success);
				if(success){
					setResult(PASS);
					stall(PIPSuite.STALL_CLEAR);
					//break;
				} else {
					setResult(FAIL);
				}
				
			} else {
				TestLog.info("[PIP_029_SwapWindows][notifySwapStatus()] Invalid locator : "+locator);
			}
			
			
		} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
			setResult(FAIL);
		}

		TestLog
			.info("[PIP_029_SwapWindows][notifySwapStatus()] Exit from notifySwapStatus()");
	}
	
}
