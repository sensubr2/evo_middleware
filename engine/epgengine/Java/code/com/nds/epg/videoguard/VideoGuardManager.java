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
 *  File Name           :  VideoGuardManager.java      							*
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
 *  $Revision:   1.10  $$Author:   pramodk  $$Date:   Jun 13 2007 21:09:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

import java.util.Date;
import java.util.Vector;

import com.nds.core.epg.videoguard.VideoGuardManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.event.EventLocator;

/**
 * The <code>VideoGuardManager</code> is responsible for managing the
 * Conditional Access related features.
 * <p>
 * The conditional access system in a set top box allows access to content from
 * security perspective. Some programs require to be purchased in order for the
 * content to be available for the viewer. The CA system deals with the
 * encryption decryption of services and authorization to view them. The
 * <code>VideoGuardManager</code> acts as an application interface to the CA
 * system.
 * </p>
 * The methods provided by the <code>VideoGuardManager</code> can be grouped in
 * the following functional categories:
 * <p>
 * 1. CA system and Smart card configuration and status
 * </p>
 * <p>
 * 2. Configuration and control of User limits like Parental Rating
 * </p>
 * <p>
 * 3. On Screen Display messages
 * </p>
 * <p>
 * 4. Viewing and purchasing programs
 * </p>
 * <p>
 * 5. Call back (Related to reporting back the customer purchases for billing)
 * </p>
 * <p>
 * 6. Card Chaining (Transition to a new smart card)
 * </p>
 */

public abstract class VideoGuardManager {

	/*
	 * Default region ID set in NVRAM_REGION_Info area. If indicates that user
	 * has not at choosen time offset
	 */
	public static final int REGION_ID_UNDEFINED = 0xFF;

	/*
	 * The snooze duration will be taken default defined by broadcaster through
	 * EMM.
	 */
	public static final int SNOOZE_DURATION_DEFAULT = 0x01;

	/*
	 * The snooze duration will be taken defined by user given input.
	 */
	public static final int SNOOZE_DURATION_USER = 0x02;

	/*
	 * The private class instance based on singleton class design pattern.
	 */
	private static VideoGuardManager instance = null;

	/**
	 * Method to get the VideoGuardManager instance.
	 *
	 * @return VideoGuardManager Returns the VideoGuardManager instance
	 */
	public static VideoGuardManager getInstance() {
		if (instance == null) {
			instance = new VideoGuardManagerImpl();
		}
		return instance;
	}

	/**
	 * Method to register for listening to CA Status notifications
	 *
	 * @param listener
	 *            Object of type CAStatusListener{@link CAStatusListener}
	 *
	 * @throws InvalidParameterException
	 *             if the CAStatusListener object is null or invalid
	 */
	public abstract void registerCAStatusListener(CAStatusListener listener)
			throws InvalidParameterException;

	/**
	 * Method to de-register for CA Status notifications.
	 *
	 * @param listener
	 *            Object of type CAStatusListener {@link CAStatusListener}
	 *
	 * @throws InvalidParameterException
	 *             if the CAStatusListener is null
	 */
	public abstract void deRegisterCAStatusListener(CAStatusListener listener)
			throws InvalidParameterException;

	/**
	 * Method will return the current CA status from the middleware. This will
	 * give information about the current viewing or purchase problem and if any
	 * OSD message is to be displayed.
	 *
	 * @return CAStatus {@link CAStatus}instance.
	 */
	public abstract CAStatus getCAStatus();

	/**
	 * Method to verify the user entered password with the middleware.
	 *
	 * @param password
	 *            byte array entered by user
	 *
	 * @return TRUE, if password is correct, otherwise FALSE
	 *
	 */
	public abstract boolean verifyPassword(byte[] password);

	/**
	 * Get the CA Message for the given CA Problem.
	 *
	 * @deprecated please use new method {@link #getCAMessage(int[] problem)}
	 * @param problem
	 *            Could be referred to <code>CAProblem</code> interface
	 *
	 * @return {@link CAMessage}CAMsg object representing the CA message
	 *         corresponding the specified problem.
	 *
	 * @throws VideoGuardException
	 *
	 * @see CAProblem
	 */
	public abstract CAMessage getCAMessage(int problem)
			throws VideoGuardException;

	/**
	 * Get the CA Message for the given CA Problem Array. The CA Message
	 * returned will correspond to the highest priority problem.<br>
	 *
	 * NOTE : Application should use this API to get the message id of the
	 * purchase problems, which is retrieved from purchaseOption object.This
	 * should not be used for the Viewing problem
	 *
	 * @param problem
	 *            refers to {@link com.nds.epg.videoguard.CAProblem}
	 *
	 * @return CAMessage object representing the CA message corresponding to the
	 *         specified problem.
	 *
	 * @throws VideoGuardException
	 *             if unable to retrieve the CA Message
	 *
	 *
	 */
	public abstract CAMessage getCAMessage(int[] problem)
			throws VideoGuardException;

	/**
	 * This method is used to temporarily override the CA restrictions for the
	 * current event, like blocked service or parental and spending limit.
	 *
	 * @param userRestrictionMask
	 *            indicates which functionality needs to be over ridden
	 *
	 * @return TRUE if successfully able to override the restrictions, otherwise
	 *         FALSE
	 *
	 * @see com.nds.epg.videoguard.UserRestrictions
	 */
	public abstract boolean overrideUserRestrictions(int userRestrictionMask);

	/**
	 * Method will return TRUE, if the given component in the current service is
	 * scrambled, FALSE otherwise
	 *
	 * @param componentType
	 * @see com.nds.epg.stream.StreamComponentType
	 *
	 * @return TRUE/FALSE based on the component scrambled status
	 *
	 * @throws VideoGuardException
	 *             will be thrown if this API unable to retrieve the Data
	 * @throws InvalidParameterException
	 *             if the componentType is not valid.
	 *
	 */
	public abstract boolean isCurrentServiceComponentScrambled(int componentType)
			throws VideoGuardException, InvalidParameterException;

	/**
	 * This method is used to initiate a card chaining process for the
	 * subscriber, when the subscriber Smart Cards are to be replaced. Each time
	 * such a replacement occurs, the old card must transfer its CA data to the
	 * new card. This process is called chaining. Chaining can be done in the
	 * background: data from the old smart card is stored in non-volatile memory
	 * by the CA Module, and when the expected new smart card is inserted, the
	 * data is transferred from the non-volatile memory to the new smart card.
	 * This method is obviously desirable, as it requires no user interaction.
	 * The system also supports a backup process for background chaining, called
	 * the chaining user process. Chaining is only possible if the old card has
	 * received certain information about the specific expected new card over
	 * the air. Chaining will be blocked if the wrong new card is presented. It
	 * can be initiated by the application by calling this method -(Currently
	 * not recommended). Alternatively card chaining is triggered automatically
	 * by the CA Module when the expected new card is inserted.
	 */
	public abstract void beginCardChaining();

	/**
	 * This method is be called to Continue the Card chaining process at each
	 * step, if the card chaining has been initiated by user.
	 * <p>
	 * This method can be called when
	 * {@link com.nds.epg.videoguard.CAMessage#getNumber()} corresponds to any
	 * one of the following: <b>{@link CAMessage#CARD_CHAIN_INITIATING}</b> <b>
	 * {@link CAMessage#CARD_CHAIN_ONE_MOMENT}</b> <b>
	 * {@link CAMessage#CARD_CHAIN_NEED_NEW_CARD}</b> <b>
	 * {@link CAMessage#CARD_CHAIN_NEED_OLD_CARD}</b> <b>
	 * {@link CAMessage#CARD_CHAIN_WRONG_CARD_NEED_NEW}</b> <b>
	 * {@link CAMessage#CARD_CHAIN_WRONG_CARD_NEED_OLD}</b>
	 *
	 * </p>
	 */
	public abstract void continueCardChaining();

	/**
	 * It is mandatory for application to call this method to complete the
	 * Chaining process, if the card chaining has been initiated by user. If it
	 * fails to call this method, CA will not behave properly. Application has
	 * to call this method when it receives the following CAMessage: <b>
	 * {@link CAMessage#CARD_CHAIN_COMPLETED}</b> or <b>
	 * {@link CAMessage#CARD_CHAIN_FAILED}</b>
	 *
	 */
	public abstract void finishCardChaining();
	
	
	
	
	/** 
	 * 
	 * This method is used to get the card activated status, using this EPG can  
	 *   differentiate the new users versus deactivated subscribers.
	 *  
	 *  @return a boolean value denoting the Smart Card Activated Status. 
	 * */ 

	public abstract boolean  isCardActivated();
	/**
	 * @deprecated Please use the method
	 *             {@link com.nds.epg.videoguard.BMailManager#getBMailList(BmailFilter)}
	 *             for getting the list of bmails.
	 */
	public abstract BmailList getBmailList(BmailFilter bmfobj)
			throws BmailException;


	//[FEATURE_ENABLE_HEP_SUPPORT_START]//

	/**
	 * Method to check authorization for <br>
	 * <ol>
	 * <li>one or more offer id of a particular asset or</li>
	 * <li>one or more asset id or</li>
	 * <li>for a single fecm or array of fecm for one or more asset</li>
	 * </ol>
	 * 
	 * @param purchaseActionType
	 *            should be one of the values from {@link PurchaseActionType}
	 *            interface
	 * 
	 * @param auxData
	 *            {@link AuthorizationAuxiliaryData} Object.
	 * 
	 * @param listener
	 *            Object of {@link PurchaseAuthorizationStatusUpdateListener}
	 * 
	 * @return requestTag if the authorization request was successful.
	 * 
	 * @throws VideoGuardException
	 *             if authorization request failed
	 * @throws IllegalArgumentException
	 *             if purchaseActionType or auxData or listener is invalid.
	 */
	public abstract long requestAuthorization(int purchaseActionType,
			AuthorizationAuxiliaryData auxData,
			PurchaseAuthorizationStatusUpdateListener listener)
			throws VideoGuardException;
	
	/**
	 * Method to cancel the authorization request made for <br>
	 * <ol>
	 * <li>one or more offer id of a particular asset or</li>
	 * <li>one or more asset id or</li>
	 * <li>for a single fecm or array of fecm for one or more asset</li>
	 * </ol>
	 * When Application calls this method all the resource/reference corresponds
	 * to requestTag will be freed up.
	 * 
	 * @param requestTag
	 *            The value returned while making request authorization call
	 *            previously.
	 * 
	 * @throws VideoGuardException
	 *             if the input request tag not found and/or if the listener
	 *             corresponding to request tag value already would have been
	 *             removed from the list.
	 * 
	 * @throws IllegalArgumentException
	 *             if requestTag value is invalid.
	 */
	public abstract void cancelAuthorizationRequest(long requestTag)
			throws VideoGuardException;

	//[FEATURE_ENABLE_HEP_SUPPORT_END]//
	
	/**
	 * This method should be used by application when purchase of current or
	 * future event is desired.
	 * <p>
	 * The scenario for current event is described here below.
	 * </p>
	 * <p>
	 * For a current event there is no need for the EPG to initiate a purchase
	 * inquiry, as the information is available from the the
	 * <code>CAStatus</code> object which is notified by the
	 * <code>CAStatusListener</code>. If the <code>CAMessage</code> obtained
	 * from {@link com.nds.epg.videoguard.CAStatus#getCAMessage()} is
	 * {@link com.nds.epg.videoguard.CAMessage#OFFER_PPV} then the EPG should
	 * get the list of <code>PurchaseOption</code> by calling this method -
	 * <code>getPurchaseOptionList()</code>.
	 * </p>
	 * <p>
	 * If the CAMessage obtained from
	 * {@link com.nds.epg.videoguard.CAStatus#getCAMessage()} is
	 * {@link com.nds.epg.videoguard.CAMessage#OFFER_FREE_PREVIEW} then the EPG
	 * should display the free preview banner. If price needs to be displayed on
	 * the free preview banner then this can be obtained from the
	 * <code>PurchaseOption</code> object got from
	 * <code>PurchaseOptionList</code>.
	 * </p>
	 * <p>
	 * When the user indicates a wish to purchase the event from the free
	 * preview banner then a purchase screen should be displayed.
	 * </p>
	 * <p>
	 * The scenario for future event purchase is described below.
	 * </p>
	 * <p>
	 * For a future event purchase the EPG has to explicitly initiate a purchase
	 * inquiry as the information is acquired from FECMs, which are not readily
	 * available. If the selected event is a PPV event (determined by calling
	 * {@link com.nds.epg.si.event.DVBEvent#isPPVEvent()} then the EPG should
	 * request for future event inquiry by calling the method -
	 * {@link VideoGuardManager#requestPurchaseOption(EventLocator)} In
	 * response, The <code>CAStatusListener</code> would be invoked with an
	 * event locator and purchase status indicating whether the event is
	 * purchasable and if the purchase info is available. If the event is
	 * purchasable then this method should be called to get the purchase options
	 * list.
	 * </p>
	 * <p>
	 * <code>PurchaseOptionList</code> consists of PurchaseOption Objects
	 * corresponding to different purchase options available for the particular
	 * event. Any one purchase option can be selected for purchase. Once the
	 * user confirms the purchase application can call
	 * {@link com.nds.epg.videoguard.VideoGuardManager#purchase(int, PurchaseOption)}
	 * to commit the purchase and get back a <code>Purchase</code> object.
	 * </p>
	 *
	 * @param locator
	 *            locator for which purchase options are being requested.
	 * @param filter
	 *            specifying the criteria based on which the purchase options
	 *            will be fetched.
	 * @return PurchaseOptionList object for the loator, filtered on
	 *         specified criteria.
	 *
	 * @throws VideoGuardException
	 *             if unable to get PurchaseOptionList
	 * @throws InvalidParameterException
	 *             if the purchase option filter or event locator is not valid.
	 *
	 */
	public abstract PurchaseOptionList getPurchaseOptionList(
			Locator locator, PurchaseOptionFilter filter)
			throws VideoGuardException, InvalidParameterException;

	/**
	 * Method to purchase an event with the specified purchase option.
	 *
	 * @param purchaseMode
	 *            should be one of the values from <code>PurchaseMode</code>
	 *            interface.
	 * @param option
	 *            Object of <code>PurchaseOption</code>.
	 * @return Purchase object, if the purchase was successful. Purchase object
	 *         contains information on card slot number, expiration date and
	 *         related information.
	 *
	 * @throws VideoGuardException
	 *             if purchase failed
	 * @throws InvalidParameterException
	 *             if purchaseMode or purchase option is invalid.
	 *
	 * @see PurchaseMode
	 * @see PurchaseOption
	 */
	public abstract Purchase purchase(int purchaseMode, PurchaseOption option)
			throws VideoGuardException, InvalidParameterException;

    /**
     * Request to make regular purchase or Head End Purchase. This is an
     * asynchronous API. Action type
     * {@link PurchaseAuxiliaryData#PURCHASE_ACTION_TYPE_HEP_PURCHASE} is used
     * for HEP. Action type
     * {@link PurchaseAuxiliaryData#PURCHASE_ACTION_TYPE_VIEW_ONLY} and
     * {@link PurchaseAuxiliaryData#PURCHASE_ACTION_TYPE_VIEW_AND_TAPE} are used
     * for regular purchase. Application has to add a purchase listener using
     * {@link com.nds.epg.videoguard.VideoGuardManager#addPurchaseListener(PurchaseListener)}
     * before making purchase and purchase listener should be removed using
     * {@link com.nds.epg.videoguard.VideoGuardManager#removePurchaseListener(PurchaseListener)}
     * when it is not required. Application has to block the user actions once
     * the purchase is initiated including standby keys. Purchase status, reason
     * code, purchase type and purchase object will be provided through
     * {@link PurchaseListener#notifyPurchaseEvent(PurchaseEvent)}. Application
     * shall allow the user action once it receives this event. Application can
     * access the purchase object only on successful notification. Head end
     * purchase cannot be canceled. User can cancel only through customer care.
     *
     * @param purchaseMode
     *            the purchase mode should be one of the values from
     *            {@link PurchaseMode}interface.
     * @param option
     *            Object of {@link PurchaseOption}
     * @param auxData
     *            the Purchase Auxiliary data Object of
     *            {@link PurchaseAuxiliaryData}. Application has to set offerID,
     *            purchaseEntity PurchaseType and ActionType using this
     *            interface.
     *
     * @return None.
     *
     * @throws VideoGuardException
     *             the video guard exception
     *
     * @throws IllegalArgumentException
     *             the illegal argument exception if purchaseMode is invalid
     *
     * @throws NullPointerException
     *             throw null pointer exception if any of input object is null
     */
    public abstract void purchase(int purchaseMode, PurchaseOption option,
            PurchaseAuxiliaryData auxData) throws VideoGuardException;

	/**
	 * Request to make regular purchase or Head End Purchase. This is an
	 * asynchronous API. Action type
	 * {@link PurchaseAuxiliaryData#PURCHASE_ACTION_TYPE_HEP_PURCHASE} is used
	 * for HEP. Action type
	 * {@link PurchaseAuxiliaryData#PURCHASE_ACTION_TYPE_VIEW_ONLY} and
	 * {@link PurchaseAuxiliaryData#PURCHASE_ACTION_TYPE_VIEW_AND_TAPE} are used
	 * for regular purchase. Application has to add a purchase listener using
	 * {@link com.nds.epg.videoguard.VideoGuardManager#addPurchaseListener(PurchaseListener)}
	 * before making purchase and purchase listener should be removed using
	 * {@link com.nds.epg.videoguard.VideoGuardManager#removePurchaseListener(PurchaseListener)}
	 * when it is not required. Application has to block the user actions once
	 * the purchase is initiated including standby keys. Purchase status, reason
	 * code, purchase type and purchase object will be provided through
	 * {@link PurchaseListener#notifyPurchaseEvent(PurchaseEvent)}. Application
	 * shall allow the user action once it receives this event. Application can
	 * access the purchase object only on successful notification. Head end
	 * purchase cannot be canceled. User can cancel only through customer care.
	 * 
	 * @param purchaseMode
	 *            the purchase mode should be one of the values from
	 *            {@link PurchaseMode}interface.
	 * @param option
	 *            Object of {@link PurchaseOption}
	 * @param auxData
	 *            the Purchase Auxiliary data Object of
	 *            {@link PurchaseAuxiliaryData}. Application has to set offerID,
	 *            purchaseEntity PurchaseType and ActionType using this
	 *            interface.
	 * @param pinOverriddenRequired
	 *            param to decide whether magic pin need to be applied to
	 *            purchase the event or not. <br>
	 *            <strong>NOTE:</strong>If magic pin needs to be applied i.e. if
	 *            this param is set to TRUE then client macro should be define
	 *            in project configuration CLIENT_MAGIC_PIN_CODE.
	 * 
	 * @return None.
	 * 
	 * @throws VideoGuardException
	 *             the video guard exception
	 * 
	 * @throws IllegalArgumentException
	 *             the illegal argument exception if purchaseMode is invalid
	 * 
	 * @throws NullPointerException
	 *             throw null pointer exception if any of input object is null
	 */
	public abstract void purchase(int purchaseMode, PurchaseOption option,
			PurchaseAuxiliaryData auxData, boolean pinOverriddenRequired)
			throws VideoGuardException;
	//[FEATURE_ENABLE_HEP_SUPPORT_START]//
	/**
     * Gets the OfferID for current purchase and requests PULL EMM from app to fetch EMM
     * 
     * @param offerId 
     *                              Offer Id of for the current purchase
     * 
     * @return None.
     *
     * @throws VideoGuardException
     *             the video guard exception
     * 
     */
    public abstract void requestPullEmm(long offerId) throws VideoGuardException;
  //[FEATURE_ENABLE_HEP_SUPPORT_END]//
    
    /**
     * Gets the purchase auxiliary data. Application has to fill the required
     * data to purchase.
     *
     * @return the purchase auxiliary data
     */
    public abstract PurchaseAuxiliaryData getPurchaseAuxiliaryData();

	/**
	 * This method should be called when purchase of future event is desired or
	 * when the purchase of current MPPV event is desired. If the CAServiceID
	 * from the purchase option is desired for a current event (which is the
	 * case for MPPV) then this method should be used. In response to this
	 * method the
	 * {@link CAStatusListener#caStatusChange(CAStatus, int, Locator, int)} is
	 * invoked with the purchase status of the event.
	 * 
	 * <br>
	 * <b>NOTE:</b> This API supports only the Locators with below locator
	 * types.<br> {@link Locator#LOCATOR_TYPE_DVB_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_DVB_REF_EVENT}<br>
	 * </br>
	 * 
	 * @param locator
	 *            Locator of the event to be purchased.
	 * 
	 * @throws InvalidParameterException
	 *             if the locator is null or the Locator is a service locator or
	 *             the locator is not a Event Locator .
	 * @throws VideoGuardException
	 *             if the query failed for the given locator
	 * 
	 */
	public abstract void requestPurchaseOption(Locator locator)
			throws VideoGuardException, InvalidParameterException;

	/**
	 * This method cancels a purchase. Note: This call does no cleaning up of
	 * the bookings.
	 *
	 * @param purchase
	 *            The purchase which is to be canceled.
	 *
	 * @throws VideoGuardException
	 *             if purchase cancellation failed, for example is event
	 *             purchase is not refundable or already been viewed.
	 *
	 * @throws InvalidParameterException
	 *             if the purchase object is invalid.
	 *
	 */
	public abstract void cancelPurchase(Purchase purchase)
			throws VideoGuardException, InvalidParameterException;

	/**
	 * Get the CA Account information corresponding to the different account
	 * slots available. Subscriber account contains information on credit
	 * limits, purchase made and bonuses. The account is identified by
	 * accountID.
	 *
	 * @param accountID
	 *            one of the values from <code>CASubscriberAccountId</code>
	 *
	 * @return CASubscriberAccount information of the account identified by
	 *         accountID.
	 *
	 * @throws VideoGuardException
	 *             if unable to get subscriber account information.
	 *
	 * @see CASubscriberAccountId
	 * @see CASubscriberAccount
	 */
	public abstract CASubscriberAccount getCASubscriberAccount(int accountID)
			throws VideoGuardException;

	/**
	 * Get the OPPV ID for the event specified. This Identifier is used by the
	 * subscriber while making the OPPV purchase.
	 *
	 * @param eventLocator
	 *            event locator for which OPPV ID is desired.
	 * @return the OPPV id string
	 * @throws VideoGuardException
	 *             if unable to get the OPPV ID
	 * @throws InvalidParameterException
	 *             if the event locator is not valid.
	 */
	public abstract String getOPPVEventIdentifier(EventLocator eventLocator)
			throws VideoGuardException, InvalidParameterException;

	/**
	 * Get the current status of smart card.
	 *
	 * @return integer determining the status of smart card.
	 * @see com.nds.epg.videoguard.CACardStatus
	 * @throws VideoGuardException
	 *             if unable to retrieve the status
	 */
	public abstract int getSmartCardStatus() throws VideoGuardException;

	/**
	 * Gets the software version in smart card for diagnostic purpose. The 0th
	 * digit of the version number is stored in the 0th index of array and so on
	 *
	 * @return the image version byte array
	 * @throws VideoGuardException
	 *             if the image version info is not available
	 */

	public abstract byte[] getImageVersionInSmartCard()
			throws VideoGuardException;

	/**
	 * This method gets if PVR (related to recording and play back of programs)
	 * Features are enabled for the subscriber
	 *
	 * @return TRUE if XTV features are Supported, FALSE otherwise
	 */
	public abstract boolean isXtvSupported();

	/**
	 * This method is used to know whether smart card is paired to STB or not.
	 * If the smart card is not uniquely associated with a set top box, certain
	 * functionality cannot be executed.
	 * <p>
	 * Application is expected to use this method few seconds later after
	 * getting {@link com.nds.epg.videoguard.CACardStatus#READY}.
	 * </p>
	 *
	 * @return TRUE if card is paired, FALSE otherwise.
	 *
	 */
	public abstract boolean isSmartCardPaired();


	/**
	 * This method to set user selected Country and Region codes with core instead from
	 * the smart card.
	 * These value will be set with core and persisted in NVRAM structure NVRAM_REGION_INFO,
	 * if CLIENT_OVERRIDE_REGIONID_FROM_CARD is defined.
	 * On next boot up / card removal and insertion persisted values will be
	 * set to core. Core uses these country and region ID to acquire the proper
	 * TOT table. Note that NVRAM_REGION_INFO.region_id is different
	 * from one in NVRAM_GENERAL_SETTINGS.region_id. NVRAM_GENERAL_SETTINGS.region_id
	 * will be used to know which NIT actual to be picked.
	 *
	 * @param country
	 *            String specifying country code
	 * @param region
	 *            Index for reference in the DVB Time Offset table. Range is 0 - 15.
	 *
	 * @throws VideoGuardException
	 *             Exception will be thrown if method is unable to set Country
	 *             and Region information The message id for the exception will
	 *             be UNABLE_TO_SET_COUNTRY_AND_REGION
	 *
	 * @throws IllegalArgumentException
	 *             if the parameters are not valid.
	 */
	public abstract void setCountryAndRegion(String country, byte region)
			throws VideoGuardException, IllegalArgumentException;

	/**
	 * Returns the country code persisted in NVRAM. country code will be persisted
	 * on {@link com.nds.epg.videoguard.VideoGuardManager#setCountryAndRegion(String, byte)}
	 * call
	 *
	 * @return String the country code
	 *
	 * @throws VideoGuardException exception on NVRAM read fail. The message id for the
	 * exception will be {@link com.nds.epg.videoguard.VideoGuardException#UNABLE_TO_RETRIVE_COUNTRY_CODE}
	 */
	public abstract String getCountryCode()
			throws VideoGuardException;

	/**
	 * Retruns the region id persisted in NVRAM. Region ID will be persisted
	 * on {@link com.nds.epg.videoguard.VideoGuardManager#setCountryAndRegion(String, byte)}
	 * call. Valid values for region ID are 0 to 15. Default value for region ID is {@value #REGION_ID_UNDEFINED}.
	 * On NVRAM clear if allication has not called {@link com.nds.epg.videoguard.VideoGuardManager#setCountryAndRegion(String, byte)}
	 * then default region ID value will be return by this method.
	 *
	 * @return byte the region id
	 *
	 * @throws VideoGuardException exception on NVRAM read fail. The message id for the
	 * exception will be {@link com.nds.epg.videoguard.VideoGuardException#UNABLE_TO_RETRIVE_REGION_ID}
	 */

	public abstract byte getRegionID()
			throws VideoGuardException;
	/**
	 * This method sets the Bouquet ID according to the country code after a
	 * factory reset is done. This value is set in the smart card.
	 *
	 * @param BouquetID
	 *            integer specifying bouquet ID to be set.
	 *
	 * @throws VideoGuardException
	 *             if unable to set the bouquet ID.
	 */

	public abstract void setBouquetID(int BouquetID) throws VideoGuardException;

	/**
	 * Get the current active Bouquet ID from Smart Card or from NVRAM if
	 * CLIENT_GET_BOUQUET_ID_FROM_EPG is enabled
	 *
	 * @return integer specifying bouquet ID.
	 *
	 * @throws VideoGuardException
	 *             if unable to get Bouquet ID
	 */
	public abstract int getBouquetID() throws VideoGuardException;

	/**
	 * Get the purchase option for the given locator along with fecm data which
	 * is available to the application, through external means, for example if
	 * the event is an IPEvent, in which case FECM data can be obtained through
	 * {@link com.nds.epg.xtvsi.IPEvent#getFECM()}
	 *
	 * <br>
	 * <b>NOTE:</b> This API expects only the Locators with below locator types.<br>
	 * {@link Locator#LOCATOR_TYPE_IP_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_DVB_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_DVB_REF_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_GROUP_CONTENT} </br> </br>
	 * 
	 * @param locator
	 *            for which the purchase option is requested.
	 * @param fecm
	 *            data available to application.
	 * @throws VideoGuardException
	 *             if unable to get purchase option.
	 * @throws InvalidParameterException
	 *             if the locator is null or if Locator is a service locator.
	 */
	public abstract void requestPurchaseOption(Locator locator, byte[] fecm)
			throws VideoGuardException, InvalidParameterException;
	
	/**
	 * This method can be called to cancel the purchase option enquiry, specific
	 * to VOD and PDL contents and for DVB events, i.e, the purchase option
	 * queried using the function
	 * {@link VideoGuardManager#requestPurchaseOption(Locator locator, byte[] fecm)}
	 * can be canceled.
	 *
	 * <br>
	 * <b>NOTE:</b> This API expects only the Locators with below locator types.<br>
	 * {@link Locator#LOCATOR_TYPE_IP_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_DVB_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_DVB_REF_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_GROUP_CONTENT} </br> </br>
	 * 
	 * @param locator
	 *            Locator of the event to be canceled. can be
	 *            {@link com.nds.epg.si.event.IPEventLocator} or
	 *            {@link com.nds.epg.si.event.DVBEventLocator}.
	 *
	 * @throws VideoGuardException
	 *             if the cancel operations fails.
	 * @throws IllegalArgumentException
	 *             if the locator is null or if Locator is service locator.
	 *
	 */
	public abstract void cancelPurchaseOptionRequest(Locator locator)
			throws VideoGuardException;

	/**
	 * Get the purchase option using respective event's fecm <br>
	 * NOTE: This API should be used only for contents which dont have locator
	 * associated with it but has FECM data.
	 *
	 * @param fecm
	 *            data available to application.
	 * @throws VideoGuardException
	 *             if unable to get purchase option
	 * @throws InvalidParameterException
	 */
	public abstract void requestPurchaseOption(byte[] fecm)
			throws VideoGuardException, InvalidParameterException;

	/**
	 * This method reads the data on region/personal bytes information from
	 * Smart Card. The information contained in the personal bytes is specific
	 * to broadcaster and needs to be parsed by the application.
	 *
	 * @param regionBlockIndex
	 *            indicates index of the region is to be read from SmartCard
	 * @param startPosition
	 *            indicates the starting position in the region block
	 * @param numberOfBytes
	 *            indicates the length of the data to be read
	 *
	 * @return Region block data as byte array
	 *
	 * @throws InvalidParameterException
	 *             Exception will be thrown if the regionBlock index, start
	 *             position or number of bytes is invalid
	 *
	 * @throws VideoGuardException
	 *             Exception will be thrown if this API is unable to retrieve
	 *             the Region Data from Smart Card.
	 */
	public abstract byte[] readCAPersonalBytes(byte regionBlockIndex,
			byte startPosition, byte numberOfBytes)
			throws InvalidParameterException, VideoGuardException;

	/**
	 * This method performs an Service Bitmap blcok for each slot. 
	 *
	 * @param slot
	 *            indicates requested slot
	 *
	 * @throws VideoGuardException
	 *             Exception will be thrown if this API is unable to retrieve
	 *             the Region Data from Smart Card.
	 */
	public abstract byte[] getServiceBitmapData(final short slot)
		throws VideoGuardException;

	/**
	 * This method performs an PPV series for each slot. 
	 *
	 * @param slot
	 *            indicates requested slot
	 *
	 * @throws VideoGuardException
	 *             Exception will be thrown if this API is unable to retrieve
	 *             the Region Data from Smart Card.
	 */
	public abstract byte[] getPpvSeriesData(final short slot)
		throws VideoGuardException;	

	/**
	 * This method performs an OPPV table for each slot. 
	 *
	 * @param slot
	 *            indicates requested slot
	 *
	 * @throws VideoGuardException
	 *             Exception will be thrown if this API is unable to retrieve
	 *             the Region Data from Smart Card.
	 */
	public abstract byte[] getOppvTableData(final short slot)
		throws VideoGuardException;	

	/**
	 * This method performs an Operation required by the IRD. 
	 *
	 * @param parameterType
	 *            indicates request parameter type
	 *
	 * @throws InvalidParameterException
	 *             Exception will be thrown if the regionBlock index, start
	 *             position or number of bytes is invalid
	 *
	 * @throws VideoGuardException
	 *             Exception will be thrown if this API is unable to retrieve
	 *             the Region Data from Smart Card.
	 */
	public abstract String getExtDiagData(final short parameterType)
		throws InvalidParameterException, VideoGuardException;
	
	/**
	 * This function is to retrieve the expiration date for the given
	 * caServiceId from the OPPV card slots.
	 *
	 * @param caServiceIds
	 *            Array of caServiceId for which the expiration date has to be
	 *            found.
	 *
	 * @return Array of Date objects which holds the expiration date of the
	 *         packages which was queried. The date object will be set as null
	 *         if that corresponding ca service id is not found in the card
	 *         slots.
	 *
	 * @throws VideoGuardException
	 *             If smart card is not inserted in the box.
	 */
	public abstract Date[] readExpiryDates(int[] caServiceIds)
			throws VideoGuardException;

	/**
	 * Get the currency ID that is stored in the Smart Card. The currency ID is
	 * used to cross reference the currency name and currency conversion table.
	 *
	 *
	 * @return CurrencyID
	 * @throws VideoGuardException
	 *             Exception will be thrown if the information is not available
	 *             The message id for the exception will be
	 *             UNABLE_TO_RETRIVE_CURRENCY_ID
	 */
	public abstract int getCurrencyID() throws VideoGuardException;

	/**
	 * Converts a token price into a price string using the currently acquired
	 * currency table
	 *
	 * @param tokenPrice
	 *            the price as an integer
	 * @return String The price string
	 */
	public abstract String getPriceStringFromToken(int tokenPrice)
			throws VideoGuardException;

	/**
	 * Gets subscriber's ZipCode From SmartCard
	 *
	 * @return String The ZipCode
	 * @throws VideoGuardException
	 *             if unable to get the zipcode from the smart card.
	 */
	public abstract String getZipCode() throws VideoGuardException;

	/**
	 * This API will retrieve the price information for the specified OPPV event
	 * in a service from MHSI
	 *
	 * @param eventLocator
	 *            event locator for which price info are being requested.
	 *
	 * @return String The complete price info including currency symbol will
	 *         come as a string
	 *
	 * @throws VideoGuardException
	 *             - If unable to retrive price string.
	 * @throws IllegalArgumentException
	 *             - If EventLocator object in null.
	 * @throws FeatureNotSupportedException
	 *             - If FEATURE_MHSI_SUPPORT is not defined.
	 */
	public abstract String getOPPVEventPrice(EventLocator eventLocator)
			throws VideoGuardException;

	/**
	 * CA System listener registration function. Gives notification to
	 * registered listeners if there is any change in card configuration such as
	 * personal bits.
	 *
	 * @param listener
	 *            Object of CASystemListener
	 *
	 * @throws InvalidParameterException
	 *             if listener is not valid
	 */
	public abstract void registerCASystemListener(CASystemListener listener)
			throws InvalidParameterException;

	/**
	 * CA System listener de-registration function.
	 *
	 * @param listener
	 *            Object of CASystemListener
	 *
	 * @throws InvalidParameterException
	 *             if listener is not valid.
	 */
	public abstract void deRegisterCASystemListener(CASystemListener listener)
			throws InvalidParameterException;

	/**
	 * VideoGuardStatusListener registration function. Notifies the registered
	 * listeners for change in VideoGuard Status i.e. CA, CARD, SAC status and
	 * purchase status of future events.
	 * 
	 * @param listener
	 *            Object of VideoGuardStatusListener
	 * 
	 * @throws IllegalArgumentException
	 *             if listener is not valid
	 * 
	 * @see com.nds.epg.videoguard.VideoGuardStatusListener
	 */
	public abstract void addVideoGuardStatusListener(
			VideoGuardStatusListener listener);

	/**
	 * VideoGuardStatusListener de-registration function.
	 * 
	 * @param listener
	 *            Object of VideoGuardStatusListener
	 * 
	 * @throws IllegalArgumentException
	 *             if listener is not valid
	 */
	public abstract void removeVideoGuardStatusListener(
			VideoGuardStatusListener listener);

	/**
	 * Proximity Enforcement listener registration function. Gives notification
	 * to registered listeners if there is any change in Proximity enforcement
	 * status.The proximity enforcement should be supported by the lower layer
	 * for the callback to be invoked.
	 *
	 * @param listener
	 *            Object of ProximityEnforcementListener
	 *
	 * @throws IllegalArgumentException
	 *             if null object is passed
	 */
	public abstract void addProximityEnforcementListener(
			ProximityEnforcementListener listener)
			throws IllegalArgumentException;

	/**
	 * Proximity Enforcement listener deregistration function.
	 *
	 * @param listener
	 *            Object of ProximityEnforcementListener
	 *
	 * @throws IllegalArgumentException
	 *             if null object is passed
	 */
	public abstract void removeProximityEnforcementListener(
			ProximityEnforcementListener listener)
			throws IllegalArgumentException;

    /**
	 * Subscription expiration listener registration function. Gives notification to
	 * registered listeners on registeration, on box entering threshold, on periodcity,
	 * on Day of time to dispaly OSD and on any SE data change.
	 *
	 * @param listener
	 *            Object of SubscriptionExpirationListener
	 *
	 * @throws IllegalArgumentException
	 *             if listener is NULL
	 */
	 public abstract void addSubscriptionExpirationListener(
	 		SubscriptionExpirationListener listener);

	/**
	 * Subscription expiration listener de-registration function.
	 *
	 * @param listener
	 *            Object of SubscriptionExpirationListener
	 *
	 * @throws IllegalArgumentException
	 *             if listener is NULL.
	 */
	 public abstract void removeSubscriptionExpirationListener
	 		(SubscriptionExpirationListener listener);

	/**
 	 * Gets the subscription end date.
 	 *
 	 * @return long - the subscription expiration date in seconds.
 	 *
 	 * @throws DataNotAvailableException
 	 * 			If expiration date is not available.
 	 */
 	 public abstract long getSubscriptionExpirationDate() throws DataNotAvailableException;

	/**
	 * Method to initiate CA call back to acquires EMMs and updates
	 * Entitlements.
	 *
	 * @throws VideoGuardException
	 *             if CACallback failed due to any of the following reasons.
	 *             1.CA_CALLBACK_MODULE_BUSY 2.CA_CALLBACK_NOT_ENABLED
	 *             3.CA_CALLBACK_FAILED
	 * @see com.nds.epg.videoguard.VideoGuardException#CA_CALLBACK_MODULE_BUSY
	 * @see com.nds.epg.videoguard.VideoGuardException#CA_CALLBACK_NOT_ENABLED
	 * @see com.nds.epg.videoguard.VideoGuardException#CA_CALLBACK_FAILED
	 */
	public abstract void initiateCACallback() throws VideoGuardException;

	/**
	* This method gets the subscription status for a given CA service ID.
	*
	* @param caServiceId
	*            CA service ID of the service for which subscription status has
	*            to be checked.
	*
	* @return int CA Subscription status, which can be either of
	*                              {@link CAStatus#CA_SUBSCRIPTION_INVALID} or
	*                              {@link CAStatus#CA_SUBSCRIPTION_VALID}.
	*
	* @throws VideoGuardException
	*             if this API is unable to retrieve the CA subscription status
	*             for the given CA Service ID.
	* @throws IllegalArgumentException
	*             if the given CA Service ID is an invalid id. (Checked for <= 0).
	*/
	public abstract int getCASubscriptionStatus(int caServiceId)
	            throws VideoGuardException, IllegalArgumentException;

	/**
	 * Purchase listener add function. Gives notification to registered
	 * listeners if there is any purchase done. Currently can listen to the
	 * {@link PurchaseActionType#HEAD_END_PURCHASE} or
	 * {@link PurchaseActionType#PPV} or
	 * {@link PurchaseActionType#SILENT_PURCHASE_WHEN_PLAYABLE} or
	 * {@link PurchaseActionType#SILENT_PURCHASE_WHEN_EMM_RETRY} or
	 * {@link PurchaseActionType#SILENT_PURCHASE_WHEN_EPG_REQUEST}
	 * notifications. For silent purchase, EPG has to add this listener before
	 * initiates the PDL/VOD download. EPG need not to call purchase() for
	 * silent purchase. Engine will do the purchase internally and notify the
	 * {@link PurchaseListener#notifyPurchaseEvent(PurchaseEvent)} to EPG.
	 *
	 * @param listener
	 *            Object of PurchaseListener
	 *
	 * @throws IllegalArgumentException
	 *             if listener is not valid
	 */
	public abstract void addPurchaseListener(PurchaseListener listener);

	/**
	 * Purchase listener remove function. For silent purchase, EPG can remove
	 * this listener once all the PDL/VOD download completes.
	 *
	 * @param listener
	 *            Object of PurchaseListener
	 *
	 * @throws IllegalArgumentException
	 *             if listener is not valid.
	 */
	public abstract void removePurchaseListener(PurchaseListener listener);

	/**
	 * Method to trigger the purchase process for an event with the specified
	 * locator along with FECM data which is available to the application. CA
	 * callback will be sent to the HE when the purchase process is failed. A
	 * callback (PurchaseListener#notifyPurchaseEvent()) will be given to notify,
	 * once the purchase process completed if listener registed by
	 * VideoGuardManager#addPurchaseListener().
	 *
	 * @param eventLocator
	 *            the locator for which the purchase process needs to be
	 *            triggered. This locator can be an
	 *            {@link com.nds.epg.si.event.IPEventLocator} or
	 *            {@link com.nds.epg.xtvsi.XTVEventLocator}.
	 * @param fecm
	 *            data available to application. <br>
	 *            If the eventLocator is of type IP then FECM data can be
	 *            obtained through {@link com.nds.epg.xtvsi.IPEvent#getFECM()}.<br>
	 *            If the eventLocator is of XTV then fecm data param will be
	 *            ignored. Internally fetched from catalog.
	 *
	 * @throws VideoGuardException
	 *             if the pruchase request fails then throws {@link VideoGuardException#EVENT_ENQUIRY_FAILED}
	 * @throws IllegalArgumentException
	 *             if locator or fecm is invalid.
	 * @throws FeatureNotSupportedException
	 *             if PDL IPPV silent purchase feature is not supported.
	 */
	public abstract void initiateSilentPurchaseProcess(
			EventLocator eventLocator, byte[] fecm) throws VideoGuardException;

	/**
	 * This method is used to inform Engine that user has watched Expiration
	 * details of the current service. The Prepaid notification will not be sent
	 * to EPG for the same service for "D days" (which is specified in the
	 * Data2IRD EMM by broadcaster) or duration specified by user, once this
	 * function is called.
	 *
	 * This method should be called only for
	 * {@link SubscriptionExpirationInfo#NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION}
	 *
	 * @param snoozeType
	 *            the type will tell whether the duration has to be taken by the
	 *            user given duration or defined by the broadcaster. If the type
	 *            is {@link VideoGuardManager#SNOOZE_DURATION_DEFAULT} then the
	 *            snoozeDuration will be ignored. <br>
	 *            It can be either
	 *            {@link VideoGuardManager#SNOOZE_DURATION_DEFAULT} or
	 *            {@link VideoGuardManager#SNOOZE_DURATION_USER}. Currently
	 *            snooze duration by user is not supported.
	 *
	 * @param snoozeDuration
	 *            the duration (in seconds) on which next notification can be
	 *            sent for Prepaid service expiration of next OPPV service
	 *            switch.
	 *
	 * @throws IllegalArgumentException
	 *             if snoozeType is other than
	 *             {@link VideoGuardManager#SNOOZE_DURATION_DEFAULT} or
	 *             snoozeDuration is lesser than zero.
	 *
	 * @see com.nds.epg.videoguard.SubscriptionExpirationInfo#getNotificationType()
	 *
	 * @return void
	 */
	public abstract void setExpirationDetailsViewed(int snoozeType,
			int snoozeDuration);

	/**
	 * Below method will provision the application to update the extended
	 * purchase Information in the PPV History Info structure of the provided
	 * NVRAM slot. EPG can use this buffer to store information such as last
	 * viewed postion, asset duration, expiry date etc. This NVRAM slot can be
	 * picked from the PurchaseInfo object returned after doing any event
	 * purchase.
	 *
	 * @param nvramSlotNumber
	 *            nvram slot that the corresponding purchase history resides.
	 * @param data
	 *            extended buffer to store EPG specific information for purchase
	 *            events.
	 *
	 * @throws InvalidParameterException
	 *             if slot number is invalid or data is null
	 * @throws VideoGuardException
	 *             with message ID PURCHASE_INFO_UPDATE_FAILED if persisting
	 *             this buffer to NVRAM operation fails.
	 */
	public static void updateExtendedPurchaseData(int nvramSlotNumber,
			byte[] data) throws InvalidParameterException, VideoGuardException {
		if (nvramSlotNumber == Purchase.INVALID_SLOT_NUMBER || data == null) {
			throw new InvalidParameterException(0, "Invalid Data");
		}
		final int ret = natSetExtendedPurchaseData(nvramSlotNumber, data);
		if (ret < 0) {
			throw new VideoGuardException(
					VideoGuardException.PURCHASE_INFO_UPDATE_FAILED);
		}
	}

	//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
	/**
	 * purchaseCredentialsUpdate listener
	 * {@link #PurchaseCredentialsUpdateListener} registration function.
	 *
	 * @param listener
	 *            - Object of PurchaseCredentialsUpdateListener
	 * @throws IllegalArgumentException
	 *             if listener is NULL
	 */
	public abstract void addPurchaseCredentialsUpdateListener(
			PurchaseCredentialsUpdateListener listener);

	/**
	 * purchaseCredentialsUpdate listener
	 * {@link #PurchaseCredentialsUpdateListener} de-registration function.
	 *
	 * @param listener
	 *            - Object of PurchaseCredentialsUpdateListener
	 * @throws IllegalArgumentException
	 *             if listener is NULL
	 */
	public abstract void removePurchaseCredentialsUpdateListener(
			PurchaseCredentialsUpdateListener listener);
	//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//

	/**
	 * The method will indicate EPG if Third party FTA subscription is enabled
	 * or not. On expiry of ThirdParty FTA subscription, the below method will
	 * return false, else if subscribed it will return true.
	 */
	public abstract boolean isThirdPartyFTASubscriptionEnabled();

	/**
	 * Method to get DRM Active Services.
	 *
	 * @throws FeatureNotSupportedException
	 *			   if FEATURE_DRM_SUPPORT is not enabled..
	 *
	 * @return DRM Active Service Mask
	 *		   {@link com.nds.epg.videoguard#DRMActiveServices}
	 */
	public abstract int getDRMActiveServices();

//[FEATURE_HEP_BILL_ON_VIEW_START]//
	/**
	 * Add a listener for getting view report status updates.<br>
	 * Before starting playback, application will check if the given asset is
	 * purchased via HEP. If true, application will register for view report
	 * updates.
	 * 
	 * @param listener
	 *            - Object of {@link com.nds.epg.videoguard.ViewReportStatusListener}
	 * @throws IllegalArgumentException
	 *             if listener is NULL.
	 * 
	 * @see ViewReportStatusListener
	 */
	public abstract void addViewReportListener(
			final ViewReportStatusListener listener);

	/**
	 * Remove the view report listener. <br>
	 * After the HEP asset playback is stopped, application will deregister this
	 * listener.
	 * 
	 * @param listener
	 *            - Object of {@link com.nds.epg.videoguard.ViewReportStatusListener}
	 * @throws IllegalArgumentException
	 *             if listener is NULL.
	 * 
	 * @see ViewReportStatusListener
	 * 
	 */
	public abstract void removeViewReportListener(
			final ViewReportStatusListener listener);
//[FEATURE_HEP_BILL_ON_VIEW_END]//

//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_START]//
	/**
	 * Method to get the DRM Agent status
	 *
	 * @return DRMAStatus object
	 * 
	 * @throws VideoGuardException
	 *             with message ID DRMA_STATUS_QUERY_FAILED if failed to get
	 *             DRMA status.
	 * 
	 * @see {@link com.nds.epg.videoguard.DRMAStatus}
	 */
	public abstract DRMAStatus getDRMAStatus() throws VideoGuardException;

	/**
	 * Method to get the DRM Domain Id <br>
	 *
	 * <b>NOTE:</b> Application has to check DRMAStatus first via
	 * VideoGuardManager.getDRMAStatus() and call the below API only when status
	 * is DRMAStatus.DRMA_STATUS_ACTIVATED <br>
	 *
	 * @return String the Domain Id
	 *
	 * @throws VideoGuardException
	 *             with message ID GET_DOMAIN_ID_FAILED if failed to get DRM
	 *             Domain Id.
	 */
	public abstract String getDRMDomainId() throws VideoGuardException;
//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_END]//

	private static native int natSetExtendedPurchaseData(int nvramSlotNumber,
			byte[] data);

	public abstract PurchaseStatus getPurchaseStatus();

        /**
	 * This method gets the subscription Monitoring status.
	 *
	 * @return int CA Subscription Monitoring status, which can be either of
	 *                              {@link CAStatus#CA_SUBSCRIPTION_INVALID} or
	 *                              {@link CAStatus#CA_SUBSCRIPTION_VALID}.
	 * @throws VideoGuardException
	 *             if this API is unable to retrieve the CA subscription Monitoring status.
	 */
	public abstract int getCASubscriptionMonitoringStatus()
			throws VideoGuardException;

	/**
	 * This method set LD2 services as white listed services on bootup and updating NIT/BAT in
	 * order to allow FTA viewing even when subscription is expired and CA clear mode bit is set.
	 *
	 * @param ftaServiceLocators
	 *             - list of FTA service locator to white list
	 *
	 * @throws IllegalArgumentException
	 *             if locators size is Zero.
	 *
	 * @throws VideoGuardException
	 *             if this API is unable to set white listed FTA services.
	 *
	 */
	public abstract void setWhiteListedFTAServices(Vector ftaServiceLocators)
			throws IllegalArgumentException,VideoGuardException;

	/**
	 * Method to get Ca Service Mapper status
	 *
	 * @return int
     * @see com.nds.epg.videoguard.CaServiceMapperStatusListener	 
     */    
	public abstract int getCaServiceMapperStatus();

	/**
	 * Method to register for listening to Ca Service Mapper Status notifications
	 *
	 * @param listener
	 *            Object of type CaServiceMapperStatusListener{@link CaServiceMapperStatusListener}
	 *
	 * @throws InvalidParameterException
	 *             if the CaServiceMapperStatusListener object is null or invalid
	 */
	public abstract void registerCaServiceMapperStatusListener(CaServiceMapperStatusListener listener)
			throws IllegalArgumentException;

	/**
	 * Method to de-register for Ca Service Mapper Status notifications
	 *
	 * @param listener
	 *            Object of type CaServiceMapperStatusListener {@link CaServiceMapperStatusListener}
	 *
	 * @throws InvalidParameterException
	 *             if the CaServiceMapperStatusListener is null
	 */
	public abstract void deRegisterCaServiceMapperStatusListener(CaServiceMapperStatusListener listener)
			throws IllegalArgumentException;

	/**
	 * Method to register for FP Sanction OSD notifications.
	 * The listener will be called when the FP monitoring timer expires
	 * without receiving an FP EMM and no exempt condition is met.
	 *
	 * @param listener
	 *            Object of type FPSanctionOSDListener{@link FPSanctionOSDListener}
	 *
	 * @throws IllegalArgumentException
	 *             if the FPSanctionOSDListener object is null or already registered
	 */
	public abstract void registerFPSanctionOSDListener(FPSanctionOSDListener listener)
			throws IllegalArgumentException;

	/**
	 * Method to de-register for FP Sanction OSD notifications.
	 *
	 * @param listener
	 *            Object of type FPSanctionOSDListener {@link FPSanctionOSDListener}
	 *
	 * @throws IllegalArgumentException
	 *             if the FPSanctionOSDListener is null
	 */
	public abstract void deRegisterFPSanctionOSDListener(FPSanctionOSDListener listener)
			throws IllegalArgumentException;

	/**
	 * Clears the FP sanction state and prepares for auto-tune to the landing
	 * channel. This restarts the FP monitoring timer for the next monitoring cycle.
	 * <p>
	 * This should be called before auto tune.
	 */
	public abstract void fpMonitorClearSanctionState();

	/**
	 * Watermark Error Handling listener registration function. Gives notification
	 * to registered listeners if there is any Error notified from NG API's for Watermark.
	 * The Watermark Error handling should be supported by the lower layer
	 * for the callback to be invoked.
	 *
	 * @param listener
	 *            Object of WatermarkError
	 *
	 * @throws IllegalArgumentException
	 *             if null object is passed
	 */
	public abstract void addWatermarkListener(
			WatermarkListener listener)
			throws IllegalArgumentException;

	/**
	 * Watermark Error Handling listener deregistration function.
	 *
	 * @param listener
	 *            Object of WatermarkError
	 *
	 * @throws IllegalArgumentException
	 *             if null object is passed
	 */
	public abstract void removeWatermarkListener(
			WatermarkListener listener)
			throws IllegalArgumentException;
}
