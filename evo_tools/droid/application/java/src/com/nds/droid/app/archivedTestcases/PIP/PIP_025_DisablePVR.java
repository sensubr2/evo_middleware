package com.nds.droid.app.testcases.PIP;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.RecordReasonCode;

/**
 * @author chandrababuk
 *
 */
public class PIP_025_DisablePVR extends TestCase implements StreamStateListener,PlayerContextStatusListener{

	
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private boolean isMainTuned = false;
	private boolean isPIPTuned = false;
	private boolean isPVRDisable = false;
	
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_025_DisablePVR][init()] Inside init()");

		TestLog.info("[PIP_025_DisablePVR][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		try {
			TestLog.info("[PIP_025_DisablePVR][init()] Register Listener with Stream Tune State Listener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_025_DisablePVR][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
			
			TestLog.info("[PIP_025_DisablePVR][init()] Wait for Tune in Main");
			stall(PIPSuite.TUNE_STALL_TIME);
			
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_025_DisablePVR][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_025_DisablePVR][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_025_DisablePVR][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_025_DisablePVR][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_025_DisablePVR][execute()] Inside execute()");
		
		try {
			
			TestLog.info("[PIP_025_DisablePVR][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this); 
			
			if(isPVRDisable){
				TestLog.info("[PIP_025_DisablePVR][execute()] Enable PVR fuctionality");
				streamManager.enableStreams(true, RecordReasonCode.USER_REQUESTED, StreamManager.ENABLED_TYPE_ALL);
			}
		
			if(isMainTuned){
				TestLog.info("[PIP_025_DisablePVR][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			
			
			TestLog.info("[PIP_025_DisablePVR][execute()] Get PIP PlayerContext");
			playerContext = playerContextManager.getContext(pipContextId);
			
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[PIP_025_DisablePVR][execute()] Remove Listener from Player Context");
				playerContext.removeListener(this);
				
				if(isPIPTuned){
					TestLog.info("[PIP_025_DisablePVR][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
				
			}
			  
				
		} catch (InvalidParameterException e) {
				TestLog.info("[PIP_025_DisablePVR][execute()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_025_DisablePVR][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_025_DisablePVR][execute()] StreamException : "+e.getMessageId()+" : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_025_DisablePVR][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_025_DisablePVR][unInit()] Inside unInit()");
		
		
		if( !isPIPTuned && !isMainTuned){
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;

		
		TestLog.info("[PIP_025_DisablePVR][unInit()] Exit from unInit()");
	}
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_025_DisablePVR][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_025_DisablePVR][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()) {
			
			case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
				TestLog
					.info("[PIP_025_DisablePVR][receivePlayerContextUpdate()] Got StreamStateEvent");
				streamStateEvent = (StreamStateEvent) playerContextEvent;
				
				if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
					
					if(streamStateEvent.getState() == StreamState.STREAM_STATE_STARTED){
						isPIPTuned = true;
						
						try {
							TestLog.info("[PIP_025_DisablePVR][receivePlayerContextUpdate()] Disable PVR fuctionality");
							streamManager.enableStreams(false, RecordReasonCode.USER_REQUESTED, StreamManager.ENABLED_TYPE_ALL);
							isPVRDisable = true;
							TestLog.info("[PIP_025_DisablePVR][receivePlayerContextUpdate()] Wait for Disable PVR");
							stall(PIPSuite.PVR_DISABLE_STALL_TIME);
						} catch (InvalidParameterException e1) {
							TestLog.info("[PIP_025_DisablePVR][receivePlayerContextUpdate()] Enable Streams failed. InvalidParameterException : "+e1.getMessageId()+" : "+e1.getMessage());
						}
						
						
					} else if(streamStateEvent.getState() == StreamState.STREAM_STATE_STOPPED){
						isPIPTuned = false;
					}
					
				}
				
				break;	
		
			default:
				break;
		} 

		TestLog.info("[PIP_025_DisablePVR][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}


	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Inside streamStateChanged()");
	    
		TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		 
		if(streamType == StreamType.LIVE){
			
			if(newState == StreamStateListener.STREAM_STARTED){
				
				isMainTuned = true;
				//isTuned = true;
				TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
				
				
				//create MainWindow Context
				try {
					TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Get playerContexts");
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Get Player Context Failed");
					}
				}
				
				//create PIP context
				for(int index = 0; index < playerContexts.length; index++){
					
					playerContext = playerContexts[index];
					
					if(!playerContext.isPrimary()){
						TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Add Listener with PIP PlayerContext");
						playerContext.addListener(this);
						pipContextId = playerContext.getContextID();
						TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] PIP ContextId : "+pipContextId);
						break;
					} else {
						//mainContextId = playerContext.getContextID();
						TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] No PIP PlayerContext");
					}
				}

				try {
					TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
					
					TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Waiting for tune in PIP");
					stall(PIPSuite.TUNE_STALL_TIME);
					
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
						TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Select ServiceLocator Operation failed");
					}
				}
				
			} else if(newState == StreamStateListener.STREAM_STOPPED){
				isMainTuned = false;
			}
			
		}
		 
		TestLog.info("[PIP_025_DisablePVR][streamStateChanged()] Exit from streamStateChanged()");
			
	}

}