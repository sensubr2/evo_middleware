/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  VideoGuardManagerImpl.java      						*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.11  $$Author:   pramodk  $$Date:   Jun 13 2007 21:10:54  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.videoguard;

import java.util.Date;
import java.util.Vector;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.ServiceEnquiry;

//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
import com.nds.core.epg.appbase.ContentUtilImpl;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.BmailException;
import com.nds.epg.videoguard.BmailFilter;
import com.nds.epg.videoguard.BmailList;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.CASubscriberAccount;
import com.nds.epg.videoguard.CASystemListener;
import com.nds.epg.videoguard.WatermarkListener;
//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_START]//
import com.nds.epg.videoguard.DRMAStatus;
//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_END]//
import com.nds.epg.videoguard.ProximityEnforcementListener;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseActionType;
import com.nds.epg.videoguard.PurchaseAuxiliaryData;
//[FEATURE_HEP_BILL_ON_VIEW_START]//
import com.nds.epg.videoguard.ViewReportStatusListener;
//[FEATURE_HEP_BILL_ON_VIEW_END]//
//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
import com.nds.epg.videoguard.PurchaseCredentialsUpdateEvent;
import com.nds.epg.videoguard.PurchaseCredentialsUpdateListener;
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//
import com.nds.epg.videoguard.PurchaseEvent;
import com.nds.epg.videoguard.PurchaseListener;
import com.nds.epg.videoguard.PurchaseMode;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.PurchaseOptionFilter;
import com.nds.epg.videoguard.PurchaseOptionList;
import com.nds.epg.videoguard.PurchaseStatus;
import com.nds.epg.videoguard.SubscriptionExpirationInfo;
import com.nds.epg.videoguard.SubscriptionExpirationListener;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.videoguard.VideoGuardStatusListener;
//[FEATURE_ENABLE_HEP_SUPPORT_START]//
import com.nds.epg.videoguard.AuthorizationAuxiliaryData;
import com.nds.epg.videoguard.PurchaseAuthorizationStatusEvent;
import com.nds.epg.videoguard.PurchaseAuthorizationStatusUpdateListener;

//[FEATURE_ENABLE_HEP_SUPPORT_END]//
 
import com.nds.epg.videoguard.CaServiceMapperStatusListener;
import com.nds.epg.videoguard.FPSanctionOSDListener;
 
/**
 * <p>
 * CAManagerImpl class
 * </p>
 *
 * <p>
 * The Conditional Access(CA) Manager Implementation.
 * </p>
 */

public class VideoGuardManagerImpl extends VideoGuardManager {

	/**
	 * Start Card chaining option
	 */
	private static final int CARD_CHAINING_START = 0;

	/**
	 * continue Card chaining option
	 */
	private static final int CARD_CHAINING_CONTINUE = 1;

	/**
	 * Finish Card chaining option
	 */
	private static final int CARD_CHAINING_FINISH = 2;

	/**
	 * CA Callback module is busy
	 */
	private static final int CACALLBACK_MODULE_BUSY = 0xCA0E;

	/**
	 * CA Callback is not enabled
	 */
	private static final int CACALLBACK_NOT_ENABLED = 0xCA0D;

	/**
	 * Initiate CA Callback is failed
	 */
	private static final int CAGENERAL_FAILURE = 0xCA13;

	/**
	 * Handler for event ca listener.
	 */
	private CAStatusHandler caStatusHandler = null;

	private CASystemHandler caSystemHandler = null;

	//[FEATURE_ENABLE_HEP_SUPPORT_START]//
	private AuthorizationEventHandler authorizationEventHandler = null;
	//[FEATURE_ENABLE_HEP_SUPPORT_END]//

	private PurchaseEventHandler purchaseEventHandler = null;

	private ProximityEnforcementHandler proximityEnforcementHandler = null;

	private SubscriptionExpirationHandler subscriptionExpireHandler = null;

	//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
	private PurchaseCredentialsUpdateHandler purchaseCredentialsUpdateHandler = null;
	//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//

	//[FEATURE_HEP_BILL_ON_VIEW_START]//
	/**
	 * Handler for view report status.
	 */
	private ViewReportEventHandler viewReportEventHandler = null;
	//[FEATURE_HEP_BILL_ON_VIEW_END]//

	//[FEATURE_CHANNEL_SUBSCRIPTION_START]//
       private CaServiceMapperStatusHandler caServiceMapperStatusHandler = null;
       //[FEATURE_CHANNEL_SUBSCRIPTION_END]//

//[FEATURE_FP_MONITORING_START]//
   private FPSanctionOSDHandler fpSanctionOSDHandler = null;
//[FEATURE_FP_MONITORING_END]//

	private WatermarkHandler watermarkHandler;
    
	public static final boolean featureEnabled = true;

	private static final long REQUEST_TAG_INVALID = 0xFFFFFFFF;


	//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
	public void addPurchaseCredentialsUpdateListener(
			final PurchaseCredentialsUpdateListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		purchaseCredentialsUpdateHandler
				.registerPurchaseCredentialsUpdateListener(listener);
	}

	public void removePurchaseCredentialsUpdateListener(
			final PurchaseCredentialsUpdateListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		purchaseCredentialsUpdateHandler
				.deRegisterPurchaseCredentialsUpdateListener(listener);
	}
	//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//

	/**
	 * @see <code>VideoGuardManager</code> for more information.
	 */
	public void addSubscriptionExpirationListener(
			final SubscriptionExpirationListener listener) {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		subscriptionExpireHandler
				.registerSubscriptionExpirationListener(listener);
	}

	/**
	 * @see <code>VideoGuardManager</code> for more information.
	 */
	public void removeSubscriptionExpirationListener(
			final SubscriptionExpirationListener listener) {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		subscriptionExpireHandler
				.deRegisterSubscriptionExpirationListener(listener);
	}

	public long getSubscriptionExpirationDate()
			throws DataNotAvailableException {
		long jRet = JNI.ERROR;

		jRet = natGetSubscriptionEndDate();

		if (jRet == 0) {
			throw new DataNotAvailableException(0);
		}

		return jRet;
	}

	public void addPurchaseListener(final PurchaseListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		purchaseEventHandler.addPurchaseListener(listener);
	}

	public void removePurchaseListener(final PurchaseListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		purchaseEventHandler.removePurchaseListener(listener);
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public void registerCAStatusListener(final CAStatusListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}

		caStatusHandler.addCAStatusListener(listener);
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public void deRegisterCAStatusListener(final CAStatusListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}
		caStatusHandler.removeCAStatusListener(listener);
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public CAStatus getCAStatus() {
		return new CAStatusImpl();
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public boolean verifyPassword(final byte[] password) {
		return natVerifyPassword(password);
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public CAMessage getCAMessage(final int problem) throws VideoGuardException {
		int messageNumber = 0;

		messageNumber = natGetCAMessageFromProblem(problem);

		if (messageNumber == JNI.ERROR) {
			throw new VideoGuardException();
		}

		return new CAMessageImpl(messageNumber);
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public CAMessage getCAMessage(final int[] problem) throws VideoGuardException {
		int messageNumber = 0;

		messageNumber = natGetCAMessageFromProblemArray(problem);

		if (messageNumber == JNI.ERROR) {
			throw new VideoGuardException();
		}

		return new CAMessageImpl(messageNumber);
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public boolean overrideUserRestrictions(final int restrictions) {
		boolean ret = false;
		ret = natOverrideUserRestrictions(restrictions);
		return ret;
	}

	/**
	 * Method to get the scrambled status of current service components
	 */
	public boolean isCurrentServiceComponentScrambled(final int componentType)
			throws VideoGuardException, InvalidParameterException {

		if ((componentType < ServiceEnquiry.CT_VIDEO)
				|| (componentType > ServiceEnquiry.CT_TELETEXT)) {
			throw new InvalidParameterException(0, "Invalid componentType");
		}

		final Boolean isScrambled = new Boolean(false);

		final int jRet = natIsCurrentServiceComponentScrambled(componentType,
				isScrambled);
		if (jRet == JNI.ERROR) {
			throw new VideoGuardException(VideoGuardException.INVALID_CA_STATUS);
		}
		return isScrambled.booleanValue();
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public void beginCardChaining() {
		natSmartCardChaining(CARD_CHAINING_START);
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public void continueCardChaining() {
		natSmartCardChaining(CARD_CHAINING_CONTINUE);
	}

	/**
	 * @see VideoGuardManager <code>CAManager</code> for more information.
	 */
	public void finishCardChaining() {
		natSmartCardChaining(CARD_CHAINING_FINISH);
	}

	public int getDRMActiveServices() {
//[FEATURE_DRM_SUPPORT_START]//
		if (featureEnabled) {
			return natGetDRMActiveServices();
		} else
//[FEATURE_DRM_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_DRM_SUPPORT);
		}
	}

	public  boolean  isCardActivated(){
		int ret = JNI.ERROR;
		ret = natIsCardActivated();
		return (ret == JNI.OK) ? true : false;
	}

//[FEATURE_HEP_BILL_ON_VIEW_START]//
	/**
	 * Add a listener for receiving view report updates of a PDL asset.
	 */
	public void addViewReportListener(
			final ViewReportStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		viewReportEventHandler.addViewReportStatusListener(listener);
	}

	/**
	 * Remove a listener used to receive view report updates of a PDL asset.
	 */
	public void removeViewReportListener(
			final ViewReportStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		viewReportEventHandler.removeViewReportStatusListener(listener);
	}
//[FEATURE_HEP_BILL_ON_VIEW_END]//	

//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_START]//
	public DRMAStatus getDRMAStatus() throws VideoGuardException {
		DRMAStatus drmStatus = new DRMAStatusImpl();

		final int status = natGetDRMAStatus(drmStatus);
		if (status == JNI.ERROR) {
			throw new VideoGuardException(VideoGuardException.DRMA_STATUS_QUERY_FAILED);
		}
		return drmStatus;
	}

	public String getDRMDomainId() throws VideoGuardException {
		final String domainId = natGetDRMDomainId();

		if (domainId == null) {
			throw new VideoGuardException(VideoGuardException.GET_DOMAIN_ID_FAILED);
		}
		return domainId;
	}
//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_END]//

	/**
	 * private internal class for event caStatusChange.
	 */
	private class CAStatusHandler {

		/**
		 * Vector for caStatusChange listener.
		 */
		private Vector notifyCAStatusListenerList = null;

		/* call back method for the native layer */
		public void event(final String contentIdentifier, final int notificationEvent, final int locatorType, final int progID,
				final int eventID, final int networkID, final int serviceID,
				final int transportStreamID, final int purchaseStatus) {
			CAStatusImpl caStatusImpl = null;
			Locator locator = null;

			if (notificationEvent == CANotificationType.CURRENT_EVENT) {
				caStatusImpl = new CAStatusImpl();
			}
			switch (locatorType){
			case Locator.LOCATOR_TYPE_DVB_EVENT:
				if (null == contentIdentifier) {
					try {
						locator = new DVBEventLocatorImpl(
								Locator.LOCATOR_TYPE_DVB_EVENT, eventID, serviceID,
								transportStreamID, networkID);
					} catch (InvalidLocatorException e) {
						locator = null;
					}
				}
				//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
				else {
					locator = ContentUtilImpl.getLocator(contentIdentifier);
				} 
				//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
				break;
				
			case Locator.LOCATOR_TYPE_XTV_EVENT:
				locator = new XTVEventLocatorImpl(progID);
				break;

			case Locator.LOCATOR_TYPE_IP_EVENT:
			case Locator.LOCATOR_TYPE_GROUP_CONTENT:
				if (null == contentIdentifier) {
					if (Locator.LOCATOR_TYPE_IP_EVENT == locatorType) {
						locator = new IPEventLocatorImpl(transportStreamID,
								progID);
					}
				}
				//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
				else {
					locator = ContentUtilImpl.getLocator(contentIdentifier);
				}
				//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
				break;

			default:
				break;
			}

			for (int i = 0; i < notifyCAStatusListenerList.size(); i++) {
				((CAStatusListener) notifyCAStatusListenerList.elementAt(i))
						.caStatusChange(caStatusImpl, purchaseStatus, locator,
								notificationEvent);
			}
		}

		/**
		 * Default constructor.
		 *
		 */
		public CAStatusHandler() {
			final int increment = 5;
			notifyCAStatusListenerList = new Vector(0, increment);
		}

		private boolean isAlreadyRegistered(final CAStatusListener appListener) {
			boolean alreadyRegisterd = false;
			CAStatusListener listener = null;
			for (int i = 0; i < notifyCAStatusListenerList.size(); i++) {
				listener = (CAStatusListener) (notifyCAStatusListenerList
						.elementAt(i));
				if (appListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		/*
		 * Method to register the listener for handling ca status events.
		 */
		public void addCAStatusListener(final CAStatusListener listener) {
			if (isAlreadyRegistered(listener) == false) {
				if (notifyCAStatusListenerList.size() == 0) {
					natSetCAStatusCallback(caStatusHandler);
				}
				notifyCAStatusListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener for handling ca status events.
		 */
		public void removeCAStatusListener(final CAStatusListener listener) {
			if (notifyCAStatusListenerList.size() > 0) {
				notifyCAStatusListenerList.removeElement(listener);
				if (notifyCAStatusListenerList.size() == 0) {
					natSetCAStatusCallback(null);
				}
			}
		}
	}

	/* private internal class for card personal bit change. */
	private class CASystemHandler {

		/**
		 * Vector for caSystemChange listener.
		 */
		private Vector notifyCASystemListenerList = null;

		/* call back method for the native layer */
		public void event(final int notificationType) {

			for (int i = 0; i < notifyCASystemListenerList.size(); i++) {
				((CASystemListener) notifyCASystemListenerList.elementAt(i))
						.caSystemChanged(notificationType);
			}
		}

		/**
		 * Default constructor.
		 *
		 */
		public CASystemHandler() {
			final int increment = 5;
			notifyCASystemListenerList = new Vector(0, increment);
		}

		private boolean isAlreadyRegistered(final CASystemListener appListener) {
			boolean alreadyRegisterd = false;
			CASystemListener listener = null;
			for (int i = 0; i < notifyCASystemListenerList.size(); i++) {
				listener = (CASystemListener) (notifyCASystemListenerList
						.elementAt(i));
				if (appListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		/*
		 * Method to register the listener for handling ca status events.
		 */
		public void addCASystemListener(final CASystemListener listener) {
			if (isAlreadyRegistered(listener) == false) {
				if (notifyCASystemListenerList.size() == 0) {
					natSetCASystemCallback(caSystemHandler);
				}
				notifyCASystemListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener for handling ca status events.
		 */
		public void removeCASystemListener(final CASystemListener listener) {
			if (notifyCASystemListenerList.size() > 0) {
				notifyCASystemListenerList.removeElement(listener);
				if (notifyCASystemListenerList.size() == 0) {
					natSetCASystemCallback(null);
				}
			}
		}
	}

	/* private internal class for proximity change. */
	private class ProximityEnforcementHandler {

		/*
		 * Vector for ProximityEnforcementChange listener.
		 */
		private Vector notifyProximityEnforcementListenerList = null;

		/* call back method for the native layer */
		public void event(final int eventID) {
			ProximityEnforcementEventImpl event = null;

			event = new ProximityEnforcementEventImpl(eventID);

			for (int i = 0; i < notifyProximityEnforcementListenerList.size(); i++) {
				((ProximityEnforcementListener) notifyProximityEnforcementListenerList
						.elementAt(i)).eventReceived(event);
			}
		}

		/*
		 * Default constructor.
		 */
		public ProximityEnforcementHandler() {
			final int increment = 5;
			notifyProximityEnforcementListenerList = new Vector(0, increment);
		}

		/*
		 * Method to register the listener ProximityEnforcement events.
		 */
		public void registerProximityEnforcementListener(
				final ProximityEnforcementListener listener) {

			if (notifyProximityEnforcementListenerList.size() == 0) {
				natSetProximityEnforcementCallback(proximityEnforcementHandler);
			}
			if (!(notifyProximityEnforcementListenerList.contains(listener))) {
				notifyProximityEnforcementListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener ProximityEnforcement events.
		 */
		public void deRegisterProximityEnforcementListener(
				final ProximityEnforcementListener listener) {

			if (notifyProximityEnforcementListenerList.size() > 0) {
				notifyProximityEnforcementListenerList.removeElement(listener);
				if (notifyProximityEnforcementListenerList.size() == 0) {
					natSetProximityEnforcementCallback(null);
				}
			}
		}
	}

	/* private internal class for Watermarking Error Handling */
	private class WatermarkHandler {
		/*
		 * Vector for Watermark listener.
		 */
		private Vector notifyWatermarkListenerList = null;

		/* call back method for the native layer */
		public void event(final int functionID, final int eventID) {
			WatermarkEventImpl event = null;

			event = new WatermarkEventImpl(functionID, eventID);

			for (int i = 0; i < notifyWatermarkListenerList.size(); i++) {
				((WatermarkListener) notifyWatermarkListenerList.elementAt(i))
						.eventReceived(event);
			}
		}

		/*
		 * Default constructor.
		 */
		public WatermarkHandler() {
			final int increment = 5;
			notifyWatermarkListenerList = new Vector(0, increment);
		}

		/*
		 * Method to register the listener Watermark events.
		 */
		public void registerWatermarkListener(WatermarkListener listener) {
			if (notifyWatermarkListenerList.size() == 0) {
				natSetWatermarkEventCallback(watermarkHandler);
			}
			if (!(notifyWatermarkListenerList.contains(listener))) {
				notifyWatermarkListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener Watermark events.
		 */
		public void deRegisterWatermarkListener(WatermarkListener listener) {
			if (notifyWatermarkListenerList.size() > 0) {
				notifyWatermarkListenerList.removeElement(listener);
				if (notifyWatermarkListenerList.size() == 0) {
					natSetWatermarkEventCallback(null);
				}
			}
		}

	}
	/* private internal class to notify subscription expiration date. */
    private class SubscriptionExpirationHandler {

        /**
         * Vector for subscription expiration listener.
         */
        private Vector subscriptionExpirationListenerList = null;

        /**
         * Variable that maintains the state of the handler.
         */
        private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

        /**
         * call back method for the native layer
         */
        public void notifyExpirationDate() {

            handlerState = AbstractListenerUtil.STATE_ACTIVE;

            final SubscriptionExpirationInfo expirationInfo = new SubscriptionExpirationInfoImpl();
            for (int i = 0; i < subscriptionExpirationListenerList.size(); i++) {

                // Notify the EPG only if the listener state is STATE_ALIVE
                if (((AbstractListener) (subscriptionExpirationListenerList
                        .elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
                    // Notification to state that the stream state has been
                    // changed
                    ((SubscriptionExpirationListener) ((AbstractListener)(subscriptionExpirationListenerList.elementAt(i)))
                        .getListener()).subscriptionExpirationStatus(expirationInfo);
                }
            }

            if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
                AbstractListenerUtil.synchronize(subscriptionExpirationListenerList);

                if (subscriptionExpirationListenerList.size() == 0) {
                    natSetSubscriptionExpirationCallback(null);
                }
            }

            handlerState = AbstractListenerUtil.STATE_INACTIVE;
        }

        /**
         * Default constructor.
         *
         */
        public SubscriptionExpirationHandler() {
        	final int increment = 5;
            subscriptionExpirationListenerList = new Vector(0, increment);
        }

        /*
         * Method to register the listener for Subscription Expiration notification.
         */
        public void registerSubscriptionExpirationListener(final SubscriptionExpirationListener listener) {
            AbstractListener abstractListenerObj = null;

            if (subscriptionExpirationListenerList.contains(listener) == false) {
                if (subscriptionExpirationListenerList.size() == 0) {
                    natSetSubscriptionExpirationCallback(subscriptionExpireHandler);
                }
                if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                    || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                    // If a listener is added in same notification callback contest
                    // mark the sate as STATE_TO_ADD
                    abstractListenerObj = new AbstractListener(listener,
                            AbstractListener.STATE_TO_ADD);
                    this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                } else {
                    abstractListenerObj = new AbstractListener(listener,
                        AbstractListener.STATE_ALIVE);
                }

                if (null == (AbstractListenerUtil.getAbstractListener(
                        subscriptionExpirationListenerList, listener))) {
                    subscriptionExpirationListenerList.addElement(abstractListenerObj);
                }
            }
        }

        /*
         * Method to de-register the listener for Subscription Expiration notification.
         */
        public void deRegisterSubscriptionExpirationListener(final SubscriptionExpirationListener listener) {
            if (subscriptionExpirationListenerList.size() > 0) {
            	final AbstractListener obj = AbstractListenerUtil
                        .getAbstractListener(subscriptionExpirationListenerList,
                                listener);
                if (obj != null) {
                    if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                            || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                        // If a should not be removed in same notification
                        // callback contest. It will be removed only after the
                        // notification is over
                        obj.setState(AbstractListener.STATE_TO_REMOVE);
                        this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                    } else {
                        // remove listener object from the list of listeners
                        // registered
                        subscriptionExpirationListenerList.removeElement(obj);
                    }
                }
                if (subscriptionExpirationListenerList.size() == 0) {
                    natSetSubscriptionExpirationCallback(null);
                }
            }
        }
    }

	/* private internal class for purchase status notification */
	private class PurchaseEventHandler {
		/*
		 * Vector that maintains the notifications for Purchase status listener
		 */
		private Vector purchaseListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/* call back method for the native layer */
		public void event(final int offerID, final int programID, final int purchaseType,
				final int purchaseStatus, final int reasonCode) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			final PurchaseStatus purStatus = new PurchaseStatusImpl(purchaseStatus,
					reasonCode);
			Purchase purchase = null;

			if ((purchaseType == PurchaseActionType.HEAD_END_PURCHASE)
				|| (purchaseType == PurchaseActionType.HEP)
					|| (purchaseType == PurchaseActionType.PPV)) {
				try {
					purchase = new PurchaseImpl();
				} catch (Exception e) {
					e.printStackTrace();
				}
				natGetPurchaseInfoEx(purchase);

			} else { /* silent purchase */
				final EventLocator locator = new XTVEventLocatorImpl(programID);
				try {
					purchase = new PurchaseImpl(locator);
				} catch (Exception e) {
					e.printStackTrace();
				}
			}

			final PurchaseEvent purchaseEvent = new PurchaseEventImpl(purchaseType,
					offerID, purchase);

			for (int i = 0; i < purchaseListenerList.size(); i++) {
				/* Notify the EPG only if the listener state is STATE_ALIVE */
				if (((AbstractListener) (purchaseListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					/*
					 * Notification to state that the stream state has been
					 * changed
					 */
					((PurchaseListener) ((AbstractListener) purchaseListenerList
							.elementAt(i)).getListener()).notifyPurchaseEvent(
							purStatus, purchaseEvent);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(purchaseListenerList);
				if (purchaseListenerList.size() == 0) {
					natSetPurchaseEventCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor.
		 */
		protected PurchaseEventHandler() {
			final int increment = 5;
			purchaseListenerList = new Vector(0, increment);
		}

		/*
		 * Method to register the listener for handling purchase status notify.
		 */
		public void addPurchaseListener(final PurchaseListener listener) {
			AbstractListener abstractListenerObj = null;

			if (purchaseListenerList.contains(listener) == false) {
				if (purchaseListenerList.size() == 0) {
					natSetPurchaseEventCallback(purchaseEventHandler);
				}
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					/*
					 * If a listener is added in same notification callback
					 * contest mark the sate as STATE_TO_ADD
					 */
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE);
				}

				if (null == (AbstractListenerUtil.getAbstractListener(
						purchaseListenerList, listener))) {
					purchaseListenerList.addElement(abstractListenerObj);
				}
			}
		}

		/*
		 * Method to de-register the listener for handling purchase status
		 * notify.
		 */
		public void removePurchaseListener(final PurchaseListener listener) {
			if (purchaseListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(purchaseListenerList, listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						/*
						 * If a should not be removed in same notification
						 * callback contest. It will be removed only after the
						 * notification is over
						 */
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						/*
						 * remove listener object from the list of listeners
						 * registered
						 */
						purchaseListenerList.removeElement(obj);
					}
				}

				if (purchaseListenerList.size() == 0) {
					natSetPurchaseEventCallback(null);
				}
			}
		}
	}

//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
/* private internal class for purchase credential status update notification */
	private class PurchaseCredentialsUpdateHandler {
		/*
		 * Vector for Purchase credential status listener
		 */
		private Vector listenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/* call back method for the native layer */
		public void event(final byte updateStatus, final int ppvType) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			final PurchaseCredentialsUpdateEvent credentialEvent = new PurchaseCredentialsUpdateEventImpl(updateStatus, ppvType);

			for (int i = 0; i < listenerList.size(); i++) {
				/* Notify the EPG only if the listener state is STATE_ALIVE */
				if (((AbstractListener) (listenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					((PurchaseCredentialsUpdateListener) ((AbstractListener) listenerList
							.elementAt(i)).getListener()).notifyUpdate(credentialEvent);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(listenerList);
				if (listenerList.size() == 0) {
					natSetPurchaseCredentialsUpdateCb(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor.
		 */
		protected PurchaseCredentialsUpdateHandler() {
			final int increment = 5;
			listenerList = new Vector(0, increment);
		}

		/*
		 * Method to register the listener for credential update notification.
		 */
		public void registerPurchaseCredentialsUpdateListener(final PurchaseCredentialsUpdateListener listener) {
			AbstractListener abstractListenerObj = null;

			if (listenerList.contains(listener) == false) {
				if (listenerList.size() == 0) {
					natSetPurchaseCredentialsUpdateCb(purchaseCredentialsUpdateHandler);
				}
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					/*
					 * If a listener is added in same notification callback
					 * contest mark the sate as STATE_TO_ADD
					 */
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE);
				}

				if (null == (AbstractListenerUtil.getAbstractListener(
						listenerList, listener))) {
					listenerList.addElement(abstractListenerObj);
				}
			}
		}

		/*
		 * Method to de-register the listener credential update notification
		 */
		public void deRegisterPurchaseCredentialsUpdateListener(final PurchaseCredentialsUpdateListener listener) {
			if (listenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(listenerList, listener);

				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						/*
						 * If a should not be removed in same notification
						 * callback contest. It will be removed only after the
						 * notification is over
						 */
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						/*
						 * remove listener object from the list of listeners
						 * registered
						 */
						listenerList.removeElement(obj);
					}
				}

				if (listenerList.size() == 0) {
					natSetPurchaseCredentialsUpdateCb(null);
				}
			}
		}
	}

//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//

	public VideoGuardManagerImpl() {
		caStatusHandler = new CAStatusHandler();
		caSystemHandler = new CASystemHandler();
		subscriptionExpireHandler = new SubscriptionExpirationHandler();
		purchaseEventHandler = new PurchaseEventHandler();
		//[FEATURE_ENABLE_HEP_SUPPORT_START]//
		authorizationEventHandler = new AuthorizationEventHandler();
		//[FEATURE_ENABLE_HEP_SUPPORT_END]//
		//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
		purchaseCredentialsUpdateHandler = new PurchaseCredentialsUpdateHandler();
		//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//
		//[FEATURE_HEP_BILL_ON_VIEW_START]//
		viewReportEventHandler = new ViewReportEventHandler();
		//[FEATURE_HEP_BILL_ON_VIEW_END]//
	}

	public BmailList getBmailList(final BmailFilter bmfobj) throws BmailException {
		//[FEATURE_BMAIL_START]//
		if (featureEnabled) {
			return new BmailListImpl(bmfobj);
		} else
		//[FEATURE_BMAIL_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BMAIL);
		}
	}

	public PurchaseOptionList getPurchaseOptionList(final Locator locator,
			final PurchaseOptionFilter filter) throws VideoGuardException,
			InvalidParameterException {

		if (locator == null || filter == null) {
			throw new InvalidParameterException(0);
		}
		return new PurchaseOptionListImpl(locator, filter);
	}

	//[FEATURE_ENABLE_HEP_SUPPORT_START]//
	 public void requestPullEmm(final long offerID) throws VideoGuardException{
	        if(offerID!=0){
	            final int status = natRequestPullEmm(offerID);
	            if (status == JNI.ERROR) {
	                throw new VideoGuardException(
	                        VideoGuardException.PURCHASING_FAILED);
	            }
	        } else {
	            throw new IllegalArgumentException();
	        }
	    }
	//[FEATURE_ENABLE_HEP_SUPPORT_END]//
	public Purchase purchase(final int purchaseMode, final PurchaseOption option)
			throws VideoGuardException, InvalidParameterException {
		Purchase purchase = null;

		if ((option != null)
				&& (purchaseMode == PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT
						|| purchaseMode == PurchaseMode.PURCHASE_FROM_CREDIT_CARD || purchaseMode == PurchaseMode.PURCHASE_FROM_BONUS_ACCOUNT)) {
			purchase = new PurchaseImpl(purchaseMode, option);
		} else {
			throw new InvalidParameterException(0);
		}

		return purchase;
	}

    public void initiateSilentPurchaseProcess(final EventLocator eventLocator,
    		final byte[] fecm) throws VideoGuardException {

        if (eventLocator == null) {
            throw new IllegalArgumentException("null locator");
        }
        if ((eventLocator.getType() == Locator.LOCATOR_TYPE_IP_EVENT)
                && ((fecm == null) || (fecm.length == 0))) {
            throw new IllegalArgumentException("null fecm");
        }
        if ((eventLocator.getType() != Locator.LOCATOR_TYPE_IP_EVENT)
                && (eventLocator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)) {
            throw new IllegalArgumentException("invalid locator type");
        }

        final int status = natInitiateSilentPurchaseProcess(eventLocator, fecm);

        if (status == JNI.ERROR) {
            throw new VideoGuardException(
                VideoGuardException.EVENT_ENQUIRY_FAILED);
        }
    }

	public void purchase(final int purchaseMode, final PurchaseOption option,
			final PurchaseAuxiliaryData auxData) throws VideoGuardException {
		purchase(purchaseMode, option, auxData, false);
	}

	public void purchase(final int purchaseMode, final PurchaseOption option,
			final PurchaseAuxiliaryData auxData,
			final boolean pinOverriddenRequired) throws VideoGuardException {

		   PurchaseAuxiliaryData natAuxData = null;

		if (auxData == null) { /* auxData can be NULL for regular IPPV purchase */
			try {
				natAuxData = new PurchaseAuxiliaryDataImpl(
						PurchaseActionType.PPV);
			} catch (Exception e) {
				e.printStackTrace();
			}
		} else {
			natAuxData = auxData;
		}

		if ((natAuxData != null)
				&& (natAuxData.getPurchaseActionType() != PurchaseActionType.HEP)
				&& (option == null)) {
			throw new NullPointerException();
		}
		
		if (purchaseMode == PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT
				|| purchaseMode == PurchaseMode.PURCHASE_FROM_CREDIT_CARD
				|| purchaseMode == PurchaseMode.PURCHASE_FROM_BONUS_ACCOUNT) {

			final int status = natPurchaseEx(purchaseMode, option, natAuxData,
					pinOverriddenRequired);
			
			if (status == JNI.ERROR) {
				throw new VideoGuardException(
						VideoGuardException.PURCHASING_FAILED);
			}
		} else {
			throw new IllegalArgumentException();
		}
	}

	public PurchaseAuxiliaryData getPurchaseAuxiliaryData() {
		return new PurchaseAuxiliaryDataImpl();
	}

	public void requestPurchaseOption(final Locator locator)
			throws VideoGuardException, InvalidParameterException {
		if (locator == null) {
			throw new InvalidParameterException(0);
		}

		final int status = natFutureEventEnquiry(locator);
		if (status == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.EVENT_ENQUIRY_FAILED);
		}
	}

	public void cancelPurchase(final Purchase purchase) throws VideoGuardException,
			InvalidParameterException {
		if (purchase == null) {
			throw new InvalidParameterException(0);
		}

		if (natCancelPurchase(purchase) == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.CANCEL_PURCHASE_FAILED);
		}
	}

	public CASubscriberAccount getCASubscriberAccount(final int accountID)
			throws VideoGuardException {
		return new CASubscriberAccountImpl(accountID);
	}

	public Date[] readExpiryDates(final int[] caServiceIds)
			throws VideoGuardException {
		if (caServiceIds == null) {
			throw new IllegalArgumentException("Illegal param");
		}

		final int size = caServiceIds.length;
		Date expirationDates[] = new Date[size];

		for (int i = 0; i < size; i++) {
			expirationDates[i] = new Date();
		}
		final int status = natGetExpirationDateFromCAServiceId(caServiceIds, size,
				expirationDates);

		if (status == JNI.ERROR) {
			throw new VideoGuardException(VideoGuardException.CARD_NOT_INSERTED);
		}
		for (int i = 0; i < size; i++) {
			if (expirationDates[i].getTime() == 0) {
				expirationDates[i] = null;
			}
		}

		return expirationDates;
	}

	public String getOPPVEventIdentifier(final EventLocator eventLocator)
			throws VideoGuardException, InvalidParameterException {
		if (eventLocator == null) {
			throw new InvalidParameterException(0);
		}

		final String OPPVEventID = natGetOPPVEventIdentifier(eventLocator);
		if (OPPVEventID == null) {
			throw new VideoGuardException(
					VideoGuardException.OPPV_IDENTIFIER_QUERY_FAILED);
		}
		return OPPVEventID;
	}

	public int getSmartCardStatus() throws VideoGuardException {
		final int status = natGetSmartCardStatus();
		if (status == JNI.ERROR) {
			throw new VideoGuardException(VideoGuardException.INVALID_CA_STATUS);
		}
		return status;
	}

	public byte[] getImageVersionInSmartCard() throws VideoGuardException {

		final byte[] jversion = natImageVersionInSmartCard();

		if (jversion == null || jversion.length == 0) {
			throw new VideoGuardException(
					VideoGuardException.CA_IMAGE_VERSION_INFO_UNAVAILABLE);
		}
		return jversion;
	}

	public boolean isXtvSupported() {

		return natIsXtvSupported();

	}

	public boolean isSmartCardPaired() {
		return natIsSmartCardPaired();
	}

	public void setCountryAndRegion(final String country, final byte region)
			throws VideoGuardException, IllegalArgumentException {
		if ((country == null) || (region < 0)) {
			throw new IllegalArgumentException(
					"Illegal country and region information");
		}
		final int status = natSetCountryAndRegion(country, region);
		if (status == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.UNABLE_TO_SET_COUNTRY_AND_REGION);
		}
	}

	public String getCountryCode() throws VideoGuardException {
		final String Country = natGetCountryCode();
		if (Country == null) {
		throw new VideoGuardException(
				VideoGuardException.UNABLE_TO_RETRIVE_COUNTRY_CODE);
		}

		return Country;
	}

	public byte getRegionID() throws VideoGuardException{
		final byte RegionID = natGetRegionID();
		if (RegionID == JNI.ERROR) {
		throw new VideoGuardException(
				VideoGuardException.UNABLE_TO_RETRIVE_REGION_ID);
		}

		return RegionID;
	}

	public void setBouquetID(final int BouquetID) throws VideoGuardException {
		final int status = natSetBouquetID(BouquetID);
		if (status == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.SET_BOUQUET_OPERATION_FAILED);
		}

	}

	public int getBouquetID() throws VideoGuardException {
		final int BouquetID = natGetBouquetID();
		if (BouquetID == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.BOUQUET_ID_NOT_PRESENT);
		}

		return BouquetID;
	}

	public void requestPurchaseOption(final byte[] fecm) throws VideoGuardException,
			InvalidParameterException {

		if ((fecm == null)) {
			throw new InvalidParameterException(0);
		}
		final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();// create dummy
		// locator inoredr
		// to use same
		// Native call
		final int status = natFutureEventEnquiryFECM(loc, fecm);

		if (status == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.EVENT_ENQUIRY_FAILED);
		}
	}

	public void requestPurchaseOption(final Locator locator, final byte[] fecm)
			throws VideoGuardException, InvalidParameterException {

		if ((locator == null) || (fecm == null) || (fecm.length == 0)) {
			throw new InvalidParameterException(0);
		}

		final int status = natFutureEventEnquiryFECM(locator, fecm);

		if (status == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.EVENT_ENQUIRY_FAILED);
		}
	}

	public void cancelPurchaseOptionRequest(final Locator locator)
			throws VideoGuardException {

  		if (locator == null) {
			throw new IllegalArgumentException();
		}

  		final int status = natCancelFutureEventEnquiryFECM(locator);

		if (status == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.CANCEL_EVENT_ENQUIRY_FAILED);
		}
	}

	public byte[] readCAPersonalBytes(final byte regionBlockIndex,
			final byte startPosition, final byte numberOfBytes)
			throws InvalidParameterException, VideoGuardException {

		/* Array of 2 integers, holding number of regions and region size */
		final int regionProperties[] = new int[2];
		byte[] regionData = null;

		final int status = natGetRegionProperties(regionProperties);

		if (status == JNI.OK) {

			final int numberOfRegionBlocks = regionProperties[0];
			final int blockSize = regionProperties[1];

			if ((regionBlockIndex >= numberOfRegionBlocks)
					|| (regionBlockIndex < 0) || (numberOfBytes <= 0)
					|| (startPosition < 0)
					|| ((startPosition + numberOfBytes) > blockSize)) {

				throw new InvalidParameterException(0,
						" one of the given parameter is invalid");
			}

			regionData = natReadCAPersonalBytes(regionBlockIndex,
					startPosition, numberOfBytes, blockSize);
			if (null == regionData) {
				throw new VideoGuardException(
						VideoGuardException.UNABLE_TO_RETRIVE_REGION_DATA);
			}
		} else {
			throw new VideoGuardException(
					VideoGuardException.UNABLE_TO_RETRIVE_REGION_DATA);
		}
		return regionData;
	}
	public byte[]  getServiceBitmapData(final short slot)
			throws VideoGuardException {

			byte[] bitmapData = null;

			bitmapData = natReadServiceBitmapBlock(slot);
			
			if (null == bitmapData) {
				throw new VideoGuardException(
						VideoGuardException.UNABLE_TO_RETRIVE_SERVICE_BITMAP_DATA);  
			}

			return bitmapData;
		}

		public byte[]  getPpvSeriesData(final short slot)
			throws VideoGuardException {

			byte[] ppvData = null;

			ppvData = natReadPpvSeries(slot);
			
			if (null == ppvData) {
				throw new VideoGuardException(
						VideoGuardException.UNABLE_TO_RETRIVE_PPV_SERIES_DATA);  
			}

			return ppvData;
		}

		public byte[]  getOppvTableData(final short slot)
			throws VideoGuardException {

			byte[] oppvData = null;

			oppvData = natReadOppvTable(slot);
			
			if (null == oppvData) {
				throw new VideoGuardException(
						VideoGuardException.UNABLE_TO_RETRIVE_OPPV_TABLE_DATA);  
			}

			return oppvData;
		}

		public String getExtDiagData(final short parameterType)
			throws InvalidParameterException, VideoGuardException {

			String extDiagData = null;

			if ((parameterType >= 1) || (parameterType <= 4)){
				extDiagData = natReadExtDiagData(parameterType);
				
				if (null == extDiagData) {
					throw new VideoGuardException(
							VideoGuardException.UNABLE_TO_RETRIVE_EXT_DIAG_DATA);  
				}
			} 
			else{
				throw new InvalidParameterException(0," Parameter type is invalid");
			}
			
			return extDiagData;
		}

	public int getCurrencyID() throws VideoGuardException {

		final int CurrencyID = natGetCurrencyID();

		if (CurrencyID == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.UNABLE_TO_RETRIVE_CURRENCY_ID);
		}

		return CurrencyID;
	}

	public String getPriceStringFromToken(final int tokenPrice)
			throws VideoGuardException {

		final String priceString = natGetPriceStringFromToken(tokenPrice);

		if (priceString == null) {

			throw new VideoGuardException(
					VideoGuardException.UNABLE_TO_RETRIVE_PRICE_STRING,
					"Unable to retrive price string from smart card");
		}

		return priceString;
	}

	/**
	 * Method to get the zipcode, read from the smart card
	 */
	public String getZipCode() throws VideoGuardException {

		final String zipCode = natGetZipCode();

		if (zipCode == null) {

			throw new VideoGuardException(
					VideoGuardException.UNABLE_TO_RETRIVE_REGION_DATA);
		}

		return zipCode;
	}

	public String getOPPVEventPrice(final EventLocator eventLocator)
			throws VideoGuardException, FeatureNotSupportedException,
			IllegalArgumentException {
		//[FEATURE_MHSI_SUPPORT_START]//
		if (featureEnabled) {
			if (eventLocator == null) {
				throw new IllegalArgumentException("null locator");
			}

			final String OPPVEventPrice = natGetOPPVEventPrice(eventLocator);

			if (OPPVEventPrice == null) {
				throw new VideoGuardException(
						VideoGuardException.UNABLE_TO_RETRIVE_PRICE_STRING);
			}

			return OPPVEventPrice;
		} else
		//[FEATURE_MHSI_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_MHSI_SUPPORT);
		}
	}

	/**
	 * @see <code>VideoGuardManager</code> for more information.
	 */
	public void registerCASystemListener(final CASystemListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}

		caSystemHandler.addCASystemListener(listener);
	}

	/**
	 * @see <code>VideoGuardManager</code> for more information.
	 */
	public void deRegisterCASystemListener(final CASystemListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}
		caSystemHandler.removeCASystemListener(listener);
	}

	public void addProximityEnforcementListener(
			final ProximityEnforcementListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		if (proximityEnforcementHandler == null) {
			proximityEnforcementHandler = new ProximityEnforcementHandler();
		}
		proximityEnforcementHandler
				.registerProximityEnforcementListener(listener);
	}
	 
	public void removeProximityEnforcementListener(
			final ProximityEnforcementListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		proximityEnforcementHandler
				.deRegisterProximityEnforcementListener(listener);
	}

	public void addWatermarkListener(final WatermarkListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		if (watermarkHandler == null) {
			watermarkHandler = new WatermarkHandler();
		}
		watermarkHandler.registerWatermarkListener(listener);
	}

	public void removeWatermarkListener(final WatermarkListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		watermarkHandler.deRegisterWatermarkListener(listener);
	}

	public void initiateCACallback() throws VideoGuardException {
		int jRet = JNI.ERROR;
		jRet = natInitiateCACallback();

		if (jRet != JNI.OK) {
			switch (jRet) {
			case CACALLBACK_MODULE_BUSY:
				throw new VideoGuardException(
						VideoGuardException.CA_CALLBACK_MODULE_BUSY);

			case CACALLBACK_NOT_ENABLED:
				throw new VideoGuardException(
						VideoGuardException.CA_CALLBACK_NOT_ENABLED);

			case CAGENERAL_FAILURE:
				throw new VideoGuardException(
						VideoGuardException.CA_CALLBACK_FAILED);

			default:
				throw new VideoGuardException(
						VideoGuardException.CA_CALLBACK_FAILED);
			}
		}
	}

	public int getCASubscriptionStatus(final int caServiceId)
	            throws VideoGuardException, IllegalArgumentException {
		if (caServiceId <= 0) {
			throw new IllegalArgumentException();
		}

		final int subcriptionStatus = natGetCASubscriptionStatus(caServiceId);
		if (subcriptionStatus == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.UNABLE_TO_RETRIEVE_CA_SUBSCRIPTION_DATA);
		}

		return subcriptionStatus;
	}

	public int getCASubscriptionMonitoringStatus()
			throws VideoGuardException{
		final int subcriptionMonitoringStatus = natGetCASubscriptionMonitoringStatus();
		if (subcriptionMonitoringStatus == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.UNABLE_TO_RETRIEVE_CA_SUBSCRIPTION_DATA);
		}
		return subcriptionMonitoringStatus;
	}

	public void setWhiteListedFTAServices(Vector ftaServiceLocators)
			throws IllegalArgumentException ,VideoGuardException {
		if (!ftaServiceLocators.isEmpty()) {
			Locator[] whiteListedServicelocators = new Locator[ftaServiceLocators.size()];
			ftaServiceLocators.copyInto(whiteListedServicelocators);
			final int setWhitelistedServiceStatus = natSetWhitelistedFTAServices(whiteListedServicelocators.length,
					whiteListedServicelocators);
			if (setWhitelistedServiceStatus == JNI.ERROR) {
				throw new VideoGuardException(
						VideoGuardException.UNABLE_TO_SET_WHITELISTFTASERVICE);
			}
		}
	}

	public void addVideoGuardStatusListener(final VideoGuardStatusListener listener){
		if(listener == null){
			throw new IllegalArgumentException();
		}
		VideoGuardStatusEventHandler.getInstance().addListener(listener);
	}

	public void removeVideoGuardStatusListener(final VideoGuardStatusListener listener){
		if(listener == null){
			throw new IllegalArgumentException();
		}
		VideoGuardStatusEventHandler.getInstance().removeListener(listener);
	}
	/* (non-Javadoc)
	 * @see com.nds.epg.videoguard.VideoGuardManager#setExpirationDetailsViewed()
	 */
	public void setExpirationDetailsViewed(final int snoozeType,
			final int snoozeDuration)
	{
		if (snoozeType != VideoGuardManager.SNOOZE_DURATION_DEFAULT) {
			throw new IllegalArgumentException();
		}
		natSetExpirationDetailsViewed();
	}

	public boolean isThirdPartyFTASubscriptionEnabled() {
		return natIsThirdPartyFTASubscriptionEnabled();
	}
	
	/* To access PurchaseStatus object outside the videoguard package */
	public PurchaseStatus getPurchaseStatus(){
		return new PurchaseStatusImpl();	
	}

//[FEATURE_HEP_BILL_ON_VIEW_START]//
	/* private internal class for view report status notification */
	private class ViewReportEventHandler {
		/*
		 * Vector that maintains the notifications for View Report status
		 * listener.
		 */
		private Vector viewReportListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/* call back method for the native layer */
		public void event(int viewReportStatus, int reasonCode) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < viewReportListenerList.size(); i++) {
				/* Notify the EPG only if the listener state is STATE_ALIVE */
				if (((AbstractListener) (viewReportListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					/*
					 * Notification to state that there is an update in the view
					 * report for the PDL asset.
					 */
					((ViewReportStatusListener) ((AbstractListener) viewReportListenerList
							.elementAt(i)).getListener())
							.notifyViewReportEvent(viewReportStatus, reasonCode);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(viewReportListenerList);
				if (viewReportListenerList.size() == 0) {
					natSetViewReportEventCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor.
		 */
		protected ViewReportEventHandler() {
			final int increment = 5;
			viewReportListenerList = new Vector(0, increment);
		}

		/*
		 * Method to register the listener for handling view report status
		 * notification.
		 */
		public void addViewReportStatusListener(
				ViewReportStatusListener listener) {
			AbstractListener abstractListenerObj = null;

			if (viewReportListenerList.contains(listener) == false) {
				if (viewReportListenerList.size() == 0) {
					natSetViewReportEventCallback(viewReportEventHandler);
				}
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					/*
					 * If a listener is added in same notification callback
					 * contest mark the sate as STATE_TO_ADD
					 */
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE);
				}

				if (null == (AbstractListenerUtil.getAbstractListener(
						viewReportListenerList, listener))) {
					viewReportListenerList.addElement(abstractListenerObj);
				}
			}
		}

		/*
		 * Method to de-register the listener for handling purchase status
		 * notify.
		 */
		public void removeViewReportStatusListener(
				ViewReportStatusListener listener) {
			if (viewReportListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(viewReportListenerList, listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						/*
						 * If a should not be removed in same notification
						 * callback contest. It will be removed only after the
						 * notification is over
						 */
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						/*
						 * remove listener object from the list of listeners
						 * registered
						 */
						viewReportListenerList.removeElement(obj);
					}
				}

				if (viewReportListenerList.size() == 0) {
					natSetViewReportEventCallback(null);
				}
			}
		}
	}
//[FEATURE_HEP_BILL_ON_VIEW_END]//
	
//[FEATURE_ENABLE_HEP_SUPPORT_START]//

	/* private internal class for authorization status notification */
	private class AuthorizationEventHandler {
		/*
		 * Vector that maintains the notifications for authorization status
		 * listener
		 */
		private Vector authorizationListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/* call back method for the native layer */
		public void authorizeStatusEvent(final int numOfResult, final int responseStatus,
				final long requestTag) {

			PurchaseAuthorizationStatusEvent[] statusList = null;
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			if ((requestTag != REQUEST_TAG_INVALID)
					&& (numOfResult > 0)
					&& ((byte) responseStatus == PurchaseAuthorizationStatusUpdateListener.SUCCESS)) {

				statusList = new PurchaseAuthorizationStatusEventImpl[numOfResult];
				for (int count = 0; count < numOfResult; count++) {
					statusList[count] = new PurchaseAuthorizationStatusEventImpl();
				}

				natGetAuthorizationStatusInfo(requestTag, numOfResult,
						statusList);
			}

			for (int i = 0; i < authorizationListenerList.size(); i++) {

				AbstractListener abstractListenerObj = null;

				abstractListenerObj = (AbstractListener) authorizationListenerList
						.elementAt(i);
				/* Notify the EPG only if the listener state is STATE_ALIVE */
				if ((abstractListenerObj.getListenerData() == requestTag)
						&& (abstractListenerObj.getState() == AbstractListener.STATE_ALIVE)) {

					((PurchaseAuthorizationStatusUpdateListener) (abstractListenerObj
							.getListener())).notifyUpdate(requestTag,
							responseStatus, statusList);
					this.removeAuthorizationStatusListener((int) requestTag);
					break;
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(authorizationListenerList);
			}

			if (authorizationListenerList.size() == 0) {
				natSetAuthorizationEventCallback(null);
			}

			this.handlerState = AbstractListenerUtil.STATE_INACTIVE;

		}

		/*
		 * Default constructor.
		 */
		protected AuthorizationEventHandler() {
			final int increment = 5;
			authorizationListenerList = new Vector(0, increment);
		}

		/*
		 * Method to register the listener for handling authorization status
		 * notify.
		 */
		public void addAuthorizationStatusListener(final int requestTag,
				final PurchaseAuthorizationStatusUpdateListener listener) {
			AbstractListener abstractListenerObj = null;

			if (authorizationListenerList.size() == 0) {
				natSetAuthorizationEventCallback(authorizationEventHandler);
			}

			abstractListenerObj = AbstractListenerUtil.getAbstractListener(
					authorizationListenerList, listener, requestTag);

			if (abstractListenerObj == null) {

				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					/*
					 * If a listener is added in same notification callback
					 * contest mark the sate as STATE_TO_ADD
					 */
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD, requestTag);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE, requestTag);
				}
				authorizationListenerList.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to de-register the listener for handling authorization status
		 * notify.
		 */
		public void removeAuthorizationStatusListener(final int requestTag) {

			AbstractListener abstractListenerObj = null;

			for (int i = 0; i < authorizationListenerList.size(); i++) {

				abstractListenerObj = (AbstractListener) authorizationListenerList
						.elementAt(i);
				if (abstractListenerObj.getListenerData() == requestTag) {

					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

						abstractListenerObj
								.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						authorizationListenerList
								.removeElement(abstractListenerObj);
					}
					break;
				}

			}

			if (authorizationListenerList.size() == 0) {
				natSetAuthorizationEventCallback(null);
			}

		}
	}

	public long requestAuthorization(final int purchaseActionType,
			final AuthorizationAuxiliaryData auxData,
			final PurchaseAuthorizationStatusUpdateListener listener)
			throws VideoGuardException {
		long requestTag = REQUEST_TAG_INVALID;

		if ((purchaseActionType == PurchaseActionType.HEP) && (auxData != null)
				&& (listener != null)) {
			requestTag = natRequestAuthorization(purchaseActionType, auxData);

			if (requestTag == REQUEST_TAG_INVALID) {
				throw new VideoGuardException(
						VideoGuardException.AUTHORIZATION_CHECK_FAILED);
			} else {
				authorizationEventHandler.addAuthorizationStatusListener(
						(int) requestTag, listener);
			}
		} else {
			throw new IllegalArgumentException();
		}

		return requestTag;

	}

	public void cancelAuthorizationRequest(final long requestTag)
			throws VideoGuardException {

		if (requestTag == REQUEST_TAG_INVALID) {

			throw new IllegalArgumentException();
		}

		authorizationEventHandler
				.removeAuthorizationStatusListener((int) requestTag);

		final int status = natCancelAuthorizationRequest(requestTag);

		if (status == JNI.ERROR) {
			throw new VideoGuardException(
					VideoGuardException.REQUEST_TAG_NOT_EXIST);
		}

	}

//[FEATURE_ENABLE_HEP_SUPPORT_END]//

//[FEATURE_CHANNEL_SUBSCRIPTION_START]//

    /**
     * private internal class for event Ca Service Mapper Status.
     */
    private class CaServiceMapperStatusHandler {

        private CaServiceMapperStatusListener caServiceMapperStatusListener = null;

        /* call back method for the native layer */
        public void CaServiceMapperStatusUpdate(final int status) {
            caServiceMapperStatusListener.caServiceMapperStatus(status);
        }

        /**
         * Default constructor.
         *
         */
        public CaServiceMapperStatusHandler(final CaServiceMapperStatusListener listener) {
            this.caServiceMapperStatusListener = listener;
        }
    
        
        /*
         * Method to register the listener for handling ca status events.
         */
        public void registerCaServiceMapperStatusListener() {

            natSetCaServiceMapperStatusListener(caServiceMapperStatusHandler);
        }
    
        /*
         * Method to de-register the listener for handling ca status events.
         */
        public void deRegisterCaServiceMapperStatusListener() {
            natSetCaServiceMapperStatusListener(null);
        }
    }
//[FEATURE_CHANNEL_SUBSCRIPTION_END]//

//[FEATURE_FP_MONITORING_START]//

    /**
     * Private internal class for FP Sanction OSD event handling.
     */
    private class FPSanctionOSDHandler {

        private FPSanctionOSDListener fpSanctionOSDListener = null;

        /* Callback method for the native layer.
         * Method name must match NAT_GET_METHOD call: "onFPSanctionOSD", "(I)V" */
        public void onFPSanctionOSD(final int autoTuneTime) {
            fpSanctionOSDListener.onFPSanctionOSD(autoTuneTime);
        }

        /**
         * Default constructor.
         */
        public FPSanctionOSDHandler(final FPSanctionOSDListener listener) {
            this.fpSanctionOSDListener = listener;
        }

        /*
         * Method to register the listener for handling FP Sanction OSD events.
         */
        public void registerFPSanctionOSDListener() {
            natSetFPSanctionOSDListener(fpSanctionOSDHandler);
        }

        /*
         * Method to de-register the listener for handling FP Sanction OSD events.
         */
        public void deRegisterFPSanctionOSDListener() {
            natSetFPSanctionOSDListener(null);
        }
    }
//[FEATURE_FP_MONITORING_END]//

   /**
     * @see VideoGuardManager <code>CAManager</code> for more information.
     */
     public int getCaServiceMapperStatus() {
//[FEATURE_CHANNEL_SUBSCRIPTION_START]//
        if (featureEnabled) {
            return natGetCaServiceMapperStatus();
         } else
//[FEATURE_CHANNEL_SUBSCRIPTION_END]//        
         {
             throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_CHANNEL_SUBSCRIPTION);
         }
     }
  
  /**
     * @see VideoGuardManager <code>CAManager</code> for more information.
     */
	public void registerCaServiceMapperStatusListener(CaServiceMapperStatusListener listener)
            throws IllegalArgumentException {
//[FEATURE_CHANNEL_SUBSCRIPTION_START]//
        if (featureEnabled) {
            if ((listener == null) || (caServiceMapperStatusHandler != null)) {
                throw new IllegalArgumentException();
            }
      	     caServiceMapperStatusHandler = new CaServiceMapperStatusHandler(listener);
             caServiceMapperStatusHandler.registerCaServiceMapperStatusListener();
         } else
//[FEATURE_CHANNEL_SUBSCRIPTION_END]//        
         {
             throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_CHANNEL_SUBSCRIPTION);
         }
    }

    /**
     * @see VideoGuardManager <code>CAManager</code> for more information.
     */
    public void deRegisterCaServiceMapperStatusListener(final CaServiceMapperStatusListener listener)
            throws IllegalArgumentException {
//[FEATURE_CHANNEL_SUBSCRIPTION_START]//
        if (featureEnabled) {
            if ((listener == null) || (caServiceMapperStatusHandler == null)) {
                throw new IllegalArgumentException();
            }
            
            if (caServiceMapperStatusHandler.caServiceMapperStatusListener == listener) {
        
                caServiceMapperStatusHandler.deRegisterCaServiceMapperStatusListener();
                caServiceMapperStatusHandler = null;
            }            
        }else
//[FEATURE_CHANNEL_SUBSCRIPTION_END]//        
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_CHANNEL_SUBSCRIPTION);
        }        
    }

    /**
     * @see VideoGuardManager for more information.
     */
    public void registerFPSanctionOSDListener(FPSanctionOSDListener listener)
            throws IllegalArgumentException {
//[FEATURE_FP_MONITORING_START]//
        if (featureEnabled) {
            if ((listener == null) || (fpSanctionOSDHandler != null)) {
                throw new IllegalArgumentException();
            }
            fpSanctionOSDHandler = new FPSanctionOSDHandler(listener);
            fpSanctionOSDHandler.registerFPSanctionOSDListener();
        } else
//[FEATURE_FP_MONITORING_END]//        
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_FP_MONITORING);
        }
    }

    /**
     * @see VideoGuardManager for more information.
     */
    public void deRegisterFPSanctionOSDListener(final FPSanctionOSDListener listener)
            throws IllegalArgumentException {
//[FEATURE_FP_MONITORING_START]//
        if (featureEnabled) {
            if ((listener == null) || (fpSanctionOSDHandler == null)) {
                throw new IllegalArgumentException();
            }

            if (fpSanctionOSDHandler.fpSanctionOSDListener == listener) {
                fpSanctionOSDHandler.deRegisterFPSanctionOSDListener();
                fpSanctionOSDHandler = null;
            }
        } else
//[FEATURE_FP_MONITORING_END]//        
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_FP_MONITORING);
        }
    }

    /**
     * @see VideoGuardManager for more information.
     */
    public void fpMonitorClearSanctionState() {
//[FEATURE_FP_MONITORING_START]//
        if (featureEnabled) {
            natFPMonitorClearSanctionState();
        } else
//[FEATURE_FP_MONITORING_END]//        
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_FP_MONITORING);
        }
    }
	
	/* Native Function */

	private static native boolean natVerifyPassword(byte[] password);

	private static native void natSetCAStatusCallback(
			CAStatusHandler handlerObject);

	private static native void natSmartCardChaining(int cardChaningOption);
	
	private static native int natIsCardActivated();

	private static native int natGetCAMessageFromProblem(int caProblem);

	private static native int natGetCAMessageFromProblemArray(int[] caProblem);

	private static native int natGetExpirationDateFromCAServiceId(
			int[] caServiceId, int size, Date[] expirationDate);

	private static native boolean natOverrideUserRestrictions(int restrictions);

	private static native int natFutureEventEnquiry(Locator eventLocator);

	private static native int natFutureEventEnquiryFECM(Locator eventLocator,
			byte[] fecm);

	private static native int natCancelFutureEventEnquiryFECM(Locator eventLocator);


	private static native int natInitiateSilentPurchaseProcess(
	        EventLocator eventLocator, byte[] fecm);

	private static native int natCancelPurchase(Purchase purchase);

	private static native String natGetOPPVEventIdentifier(
			EventLocator eventLocator);

	private static native int natGetSmartCardStatus();

	private static native byte[] natImageVersionInSmartCard();

	private static native boolean natIsXtvSupported();

	private static native boolean natIsSmartCardPaired();

	private static native int natSetCountryAndRegion(String country, byte region);

	private static native String natGetCountryCode();

	private static native byte natGetRegionID();

	private static native int natSetBouquetID(int BouquetID);

	private static native int natGetBouquetID();

	private static native byte[] natReadCAPersonalBytes(byte Regionblock,
			byte startPos, byte numBytes, int blockSize);

	//[EXTENDED_DIAGNOSTICS_START]//
	private static native byte[] natReadServiceBitmapBlock(short Slot);
	private static native byte[] natReadPpvSeries(short Slot);
	private static native byte[] natReadOppvTable(short Slot);
	private static native String natReadExtDiagData(short ParameterType);
    //[EXTENDED_DIAGNOSTICS_END]//
	
	private static native int natGetRegionProperties(int[] regionProperties);

	private static native void natSetCASystemCallback(
			CASystemHandler handlerObject);

	private static native void natSetSubscriptionExpirationCallback(
			SubscriptionExpirationHandler handlerObject);

	private static native int natIsCurrentServiceComponentScrambled(
			int componentType, Boolean isScrambled);

	private static native void natSetProximityEnforcementCallback(
			ProximityEnforcementHandler handlerObject);
	
	private static native void natSetWatermarkEventCallback(
			WatermarkHandler handlerObject);

	private static native int natGetCurrencyID();

	private static native String natGetPriceStringFromToken(int tokenPrice);

	private static native String natGetZipCode();

	private static native String natGetOPPVEventPrice(
			EventLocator eventLocator);

	private static native int natInitiateCACallback();

	private static native int natGetCASubscriptionMonitoringStatus();

	private static native int natSetWhitelistedFTAServices(int size, Locator[] locator);

	private static native int natGetCASubscriptionStatus(int caServiceId);

	private static native long natGetSubscriptionEndDate();

	private static native int natPurchaseEx(int purchaseMode,
			PurchaseOption option, PurchaseAuxiliaryData auxData,
			boolean pinOverriddenRequired);

	private static native void natSetPurchaseEventCallback(
			PurchaseEventHandler handlerObject);

	private static native int natGetPurchaseInfoEx(Purchase purchase);

	private static native void natSetExpirationDetailsViewed();

	//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
	private static native void natSetPurchaseCredentialsUpdateCb(
			PurchaseCredentialsUpdateHandler handlerObject);
	//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//

	private static native boolean natIsThirdPartyFTASubscriptionEnabled();
	
       //[FEATURE_HEP_BILL_ON_VIEW_START]//
	private static native void natSetViewReportEventCallback(
			ViewReportEventHandler handlerObject);
       //[FEATURE_HEP_BILL_ON_VIEW_END]//

	//[FEATURE_ENABLE_HEP_SUPPORT_START]//
	private static native long natRequestAuthorization(int purchaseActionType,
			AuthorizationAuxiliaryData auxData);

	private static native void natGetAuthorizationStatusInfo(long requestTag,
			int numOfResult, PurchaseAuthorizationStatusEvent[] statusList);

	private static native void natSetAuthorizationEventCallback(
			AuthorizationEventHandler handlerObject);

	private static native int natCancelAuthorizationRequest(long requestTag);
	
    private static native int natRequestPullEmm(long offerID);
	//[FEATURE_ENABLE_HEP_SUPPORT_END]//

//[FEATURE_DRM_SUPPORT_START]//
	private static native int natGetDRMActiveServices();
//[FEATURE_DRM_SUPPORT_END]//

//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_START]//
	private static native int natGetDRMAStatus(DRMAStatus drmaStatus);

	private static native String natGetDRMDomainId();
//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_END]//

//[FEATURE_CHANNEL_SUBSCRIPTION_START]//
    private static native int natGetCaServiceMapperStatus();

    private static native void natSetCaServiceMapperStatusListener(CaServiceMapperStatusHandler handlerObject);
 //[FEATURE_CHANNEL_SUBSCRIPTION_END]//

//[FEATURE_FP_MONITORING_START]//
    private static native void natSetFPSanctionOSDListener(FPSanctionOSDHandler handlerObject);

    private static native void natFPMonitorClearSanctionState();
//[FEATURE_FP_MONITORING_END]//

}

