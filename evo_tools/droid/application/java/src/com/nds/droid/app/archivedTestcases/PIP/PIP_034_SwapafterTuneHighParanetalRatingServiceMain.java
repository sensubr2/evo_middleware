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
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;

public class PIP_034_SwapafterTuneHighParanetalRatingServiceMain extends TestCase  implements StreamStateListener{
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
	
	private VideoGuardManager videoGuardManager = null;
	
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	private PlayerContext pipPlayerContext = null;
	private PlayerContext mainPlayerContext = null;
	private Locator pipServiceLocator = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	private CAStatusListenerImpl caListener = new CAStatusListenerImpl();
	private ContextSwapStatusListenerImpl swapListener = new ContextSwapStatusListenerImpl();
	
	private DVBService service = null;
	
	private byte[] password = new byte[4];
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isMainFirstTimeTuned = false;
	private boolean isCAPasswordEntered = false;
	private boolean passwordVerify = false;
	private boolean overrideRestriction = false;
	
	private int pipContextId = 1;
	private int mainContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] Inside init()");
            PIPSuite.changeSTBParentalRating(0);
            		TestLog.info("[PIP_035_SwapafterTuneHighParanetalRatingServicePIP][init()] set rating to zero");
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] Get VideoGuardManager");
		videoGuardManager = VideoGuardManager.getInstance();
		
		
		try {
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		
		
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Inside execute()");
		if(isPIPTuned){
						
			try {
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Set STB in Low Parental Rating");
				PIPSuite.setSTBInLowParentalRating();
				
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Register CA status listener");
				videoGuardManager.registerCAStatusListener(caListener);
				
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Get service");
				service = (DVBService) PIPSuite.getService(PIPSuite.HIGH_PARENTALRATING_CHANNEL2);
				
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Tune in Main");
				streamManager.tune(service.getServiceLocator(),true);
				
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Wait for tune in main");
				stall(PIPSuite.BLOCKED_CHANNEL_TUNE_STALL_TIME);
								
				/*if(!isMainTuned){
														
					TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Register CA status listener");
					videoGuardManager.registerCAStatusListener(caListener);
					
					TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Get service");
					service = (DVBService) PIPSuite.getService(1);
					
					TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Tune in Main");
					streamManager.tune(service.getServiceLocator());
					
					TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Wait for tune in main");
					stall(PIPSuite.BLOCKED_CHANNEL_TUNE_STALL_TIME);
					
				}*/
				
				
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
			}		
			
		}
		
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][unInit()] Inside unInit()");
		
		TestLog.info("[TuneMainPIPTuneHighParanetalRatingServicePIP][unInit()] Set STB in Normal Parental Rating");
		//PIPSuite.changeSTBParentalRating(14);
		
		try {
			
			TestLog.info("[PIP_009_ParentalLockTuneBlockedServiceInMain][unInit()] De Register CAStatusListener");
			videoGuardManager.deRegisterCAStatusListener(caListener);
			
			if(streamManager != null){
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			
			if(pipPlayerContext != null){
				
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][unInit()] Remove Listener from PlayerContext");
				pipPlayerContext.removeListener(listener);
				
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][unInit()] Stop PlayerContext");
				pipPlayerContext.stop();				
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][unInit()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][unInit()] Exit from unInit()");
	}
	
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			
			StreamStateEvent streamStateEvent = null;
			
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
							
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get MainPlayerContext");
							mainPlayerContext = playerContextManager.getContext(mainContextId);
							
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get PipPlayerContext");
							pipPlayerContext = playerContextManager.getContext(pipContextId); 
							
						} catch (PlayerContextException e) {
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] PlayerContextException : "+e.getMessageId()+ " : "+e.getMessage());
						}
						
						
						
						/*if(isMainTuned){
							
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stop stream");
							try {
								streamManager.getStream().stop();
							} catch (StreamException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
							}
							stall(5*1000);
							
						}*/
						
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
		
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				
				if(!isMainFirstTimeTuned){
					isMainFirstTimeTuned = true;
					
					TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(listener);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] PIP ContextId : "+pipContextId);
								//break;
							} else {
								mainContextId = playerContext.getContextID();
								TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Main ContextId : "+pipContextId);
							}
						}
						
						TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Tune to Locator in PIP Window");
						
						pipServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
						
						playerContext.select(pipServiceLocator);
						
						TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Wait for 2 Secs");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Get Player Context Failed");
						}
					}
					
				}
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
				/*if(overrideRestriction){
					TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Tune in Main");
					try {
						streamManager.tune(service.getServiceLocator());
					} catch (InvalidLocatorException e) {
						TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] InvalidLocatorException : "+e.getMessageId() +" : "+e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
					}
					
					TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Wait for tune in main");
					stall(PIPSuite.TUNE_STALL_TIME+5000);
				}*/
				
			}
			
		} else {
			TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_034_SwapafterTuneHighParanetalRatingServiceMain][streamStateChanged()] Exit from streamStateChanged()");
	}
	
	
	class CAStatusListenerImpl implements CAStatusListener{

		public void caStatusChange(CAStatus caStatus, int purchaseStatus,
				EventLocator eventLocator, int notificationType) {

			TestLog.info("[CAStatusListenerImpl][caStatusChange()] Inside caStatusChange()");
			
			TestLog.info("[CAStatusListenerImpl][caStatusChange()] Got caStatusChange Callback : " + notificationType);

			TestLog.info("[CAStatusListenerImpl][caStatusChange()] Current Channel Number : "+ service.getServiceChannelNumber());

			TestLog.info("[CAStatusListenerImpl][caStatusChange()] Get CAMessage");
			CAMessage caMsg = caStatus.getCAMessage();

			TestLog.info("[CAStatusListenerImpl][caStatusChange()] CA Message Number : " + caMsg.getNumber());

			switch (caMsg.getNumber()) {
			case CAMessage.PARENTAL_RATING_EXCEEDED:
				
				if(!isCAPasswordEntered){
					isCAPasswordEntered = true;
					TestLog.info("[CAStatusListenerImpl][caStatusChange()] Got CA Status as Channel parental rating exceeded");
					//setResult(PASS);
					try {
						//password = PIPSuite.PASSWORD;

						password[0] = 0;
						password[1] = 0;
						password[2] = 0;
						password[3] = 0;
						
						passwordVerify = videoGuardManager.verifyPassword(password);

						TestLog.info("[CAStatusListenerImpl][caStatusChange()] PasswordVerify = " + passwordVerify);

						if (passwordVerify) {

							overrideRestriction = videoGuardManager.overrideUserRestrictions(UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
							
							TestLog.info("[CAStatusListenerImpl][caStatusChange()] OverrideRestriction = "+ overrideRestriction);
							
							/*if(overrideRestriction){
								TestLog.info("[CAStatusListenerImpl][caStatusChange()] Stop stream");
								streamManager.getStream().stop();
								stall(5*1000);
							}*/
						} else {
							TestLog.info("[CAStatusListenerImpl][caStatusChange()] Invalid Password : Testcase failed");
							setResult(FAIL);
						}

					} catch (Exception e) {

						TestLog.info("[CAStatusListenerImpl][caStatusChange()] ERR: General Exception: "+ e.getMessage());
						setResult(FAIL);
					}
					
					stall(5*1000);
				}
				
				
				break;
				
			case CAMessage.CLEAR:
				TestLog.info("[CAStatusListenerImpl][caStatusChange()] Got CA Status as Clear , OverRideRestriction : "+overrideRestriction);
				
				if (overrideRestriction) {
					TestLog.info("[CAStatusListenerImpl][caStatusChange()] CAMessage as CLEAR");
					//setResult(PASS);
					
					try {
						TestLog.info("[PIP_022_SwapWindows][execute()] Swap context");
						playerContextManager.swapContext(mainPlayerContext, pipPlayerContext, swapListener);
					} catch (PlayerContextException e) {
						TestLog.info("[SwappingWindows][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
					} catch(IllegalArgumentException e){
						TestLog.info("[SwappingWindows][execute()] IllegalArgumentException : "+e.getMessage());
					}
					
					stall(30*1000);
					
				} else {
					setResult(FAIL);
				}
				break;
				
			default:
				break;
			}
			
			TestLog
					.info("[CAStatusListenerImpl][caStatusChange()] Exit from caStatusChange()");
		
			
		}
		
	}

	class ContextSwapStatusListenerImpl implements ContextSwapStatusListener{
		
		public void notifySwapStatus(int swapStatus) {
			Locator locator = null;
			DVBServiceLocator dvbServiceLocator = null;
			System.out.println("babu : inside notifySwapStatus");
			System.out.println("babu : inside notifySwapStatus : swapStatus : "  + swapStatus);
			TestLog
					.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Inside notifySwapStatus()");

			TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Swapping Status : "+swapStatus);

			if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_SUCCESS){
				
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get PlayerContexts. Size : "+playerContexts.length);
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get Player Context Failed");
					}
				}
				
				//create PIP context
				for(int index = 0; index < playerContexts.length; index++){
					
					playerContext = playerContexts[index];
					
					if(playerContext.isPrimary()){
						
						
						try {
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get Locator");
							locator = playerContext.getLocator();
							if(locator.getType() == 2){
								DVBEventLocator dvbEventLocator = (DVBEventLocator) locator;
								try {
									dvbServiceLocator = (DVBServiceLocator) dvbEventLocator.getServiceLocator();
								} catch (InvalidLocatorException e) {
									TestLog
										.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
								}
							}
							
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get Locator Type : "+dvbServiceLocator.getType());
							
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get PIP Locator Type : "+pipServiceLocator.getType());
							
						} catch (PlayerContextException e) {
							TestLog
									.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
						}
						
						if(dvbServiceLocator != null){
							try {
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Comparing locators");
								boolean success = dvbServiceLocator.compareLocator(pipServiceLocator);
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] After Comparing locators : "+success);
								if(success){
									setResult(PASS);
									//break;
								} else {
									setResult(FAIL);
								}
							} catch (InvalidLocatorException e) {
								TestLog
										.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
							}
							
						} else {
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Invalid locator : "+locator);
						}
						
					} else if(!playerContext.isPrimary()){
						
						pipPlayerContext = playerContext;
						TestLog
								.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] PlayerContextId : "+playerContext.getContextID());
						
					}
					
				}
				
			} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
				setResult(FAIL);
			}

			TestLog
				.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Exit from notifySwapStatus()");
		}
	}
	
}