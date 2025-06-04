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
import com.nds.epg.appbase.Locator;

public class PIP_071_FastChannelZapinMain extends TestCase implements StreamStateListener{
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	
	private boolean isMainFirstTimeTuned = false;
	private boolean isMainTuned = false;
	private boolean isPIPTuned = false;
	//private boolean isStoppedManually = false;
	
	private int pipContextId = -1;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_071_FastChannelZapinMain][init()] Inside init()");
		
		TestLog.info("[PIP_071_FastChannelZapinMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_071_FastChannelZapinMain][init()] Register Listener with Stream State Listener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_071_FastChannelZapinMain][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
			
			
			TestLog.info("[PIP_071_FastChannelZapinMain][init()] Waiting for tune");
			stall(PIPSuite.TUNE_STALL_TIME);
			
			
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_071_FastChannelZapinMain][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_071_FastChannelZapinMain][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_071_FastChannelZapinMain][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_071_FastChannelZapinMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Inside execute()");
		
		try {
			
			if(streamManager != null){
				if(isMainTuned){
					
					TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Stop stream");
					streamManager.getStream().stop(); 
																
				}
			}
						
			if(playerContext != null){
				
				if(isPIPTuned){
					TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
			}
			
			stall(PIPSuite.STOP_STALL_TIME);
			
		} catch (StreamException e) {
			TestLog.info("[PIP_071_FastChannelZapinMain][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_071_FastChannelZapinMain][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		}
		
		TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_071_FastChannelZapinMain][unInit()] Inside unInit()");
		
		try {
			
			TestLog.info("[PIP_071_FastChannelZapinMain][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			if(playerContext != null){
				
				TestLog.info("[PIP_071_FastChannelZapinMain][unInit()] Remove Listener from Player Context");
				playerContext.removeListener(listener);
				
			}
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_071_FastChannelZapinMain][unInit()] InvalidParameterException : " + e.getMessage());
		}
		
		TestLog.info("[PIP_071_FastChannelZapinMain][unInit()] Is Main Status : "+isMainTuned +" Is Pip Status : "+isPIPTuned);
		
		if(isMainTuned && isPIPTuned){
			//setResult(PASS);
		} else {
			//setResult(FAIL);
		}
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		listener = null;		
		
		TestLog.info("[PIP_071_FastChannelZapinMain][unInit()] Exit from unInit()");
	}
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			
			
			StreamStateEvent streamStateEvent = null;
			int tuneState = -1;	
			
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
		
						try {
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Tune in Main");
							for(int i = 3; i < 10; i++){
                                                    Locator locator1 = PIPSuite.getServiceLocator(i);
                                                    if (null != locator1)
                                                    {
								tuneState = streamManager.tune(locator1);
                                                    }
							}
							
							if(tuneState == StreamManager.TUNE_SKIPPED){
                                TestLog.info("testcase passed");
								setResult(PASS);
							} else {
								setResult(FAIL);
							}
							
							
						} catch (InvalidLocatorException e) {
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
						} catch (StreamException e) {
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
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

	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_071_FastChannelZapinMain][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_071_FastChannelZapinMain][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				
				if(!isMainFirstTimeTuned){
					isMainTuned = true;
					
					TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Add Listener with PIP PlayerContext");
								playerContext.addListener(listener);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_071_FastChannelZapinMain][execute()] PIP ContextId : "+pipContextId);
								break;
							} else {
								//mainContextId = playerContext.getContextID();
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Main ContextId : "+pipContextId);
							}
						}
						
						TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
						
						TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_071_FastChannelZapinMain][execute()] Get Player Context Failed");
						}
					}
									
					isMainFirstTimeTuned = true;
					
				} else {
								
					isMainTuned = true;
					
				}
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_071_FastChannelZapinMain][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
			}
			
		} else {
			TestLog.info("[PIP_071_FastChannelZapinMain][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_071_FastChannelZapinMain][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_071_FastChannelZapinMain][streamStateChanged()] Exit from streamStateChanged()");
	}

}