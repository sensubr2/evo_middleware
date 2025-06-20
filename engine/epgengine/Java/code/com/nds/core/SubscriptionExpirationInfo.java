/* ******************************************************************************
 *           Copyright (c) 2016       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Engine                                               *
 *  Task/Module Name    :  com.nds.core                                         *
 *  File Name           :  SubscriptionExpirationInfo.java                      *
 *  Author              :  VGONUPAL	                                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to get subscription expiration data		*
 *                          	                                                *
 *                                                                              *
 *******************************************************************************/

package com.nds.core;

/**
 * The Class SubscriptionExpirationInfo.
 */
public class SubscriptionExpirationInfo {

	/** Subscription expiration feature enabled */
	public static final int FEATURE_ACTIVE = 1;
	
	/** Subscription expiration feature disabled */
	public static final int FEATURE_DEACTIVE = 2;

    /**  subscription expiration date. */
    private long expirationDate = 0;

    /**number of days before the subscription expiration date warning threshold starts. */
    private int warningThresholdInDays = 0;
	
    /**number of days before the subscription expiration date critical threshold starts. */
    private int criticalThresholdInDays = 0;	
	
	/**  minimum Recharge amount. */
    private int minRechargeAmount = 0;

	/**  time of the day to show low balance OSD. */
    private int timeofDay = 0;

	/**  Periodicity between OSDs in minutes. */
    private int periodicity = 0;

	/** Feature Active status */
	private int featureState = FEATURE_DEACTIVE;


	/**
	 * Internal constant used to handle the exception when data is unavailable.
	 */
	private static final int DATA_UNAVAILABLE = 1;

	/**
	 * Internal constant used to handle the exception when NVRAM read failed.
	 */
	private static final int NVRAM_GET_FAILED = -1;


	/**
	 * Default constructor.
	 *
	 * @throws STBException.DATA_NOT_AVAILABLE
	 *             - if there is no account balance info available or current
	 *             time is not available.
	 * @throws STBException.NVRAM_GET_FAILED
	 *             - if NVRAM read fails
	 */

	public SubscriptionExpirationInfo() throws STBException{		
		final int ret = natGetSubscriptionExpirationParams(this);
		if (ret == DATA_UNAVAILABLE) {
			throw new STBException(STBException.DATA_NOT_AVAILABLE);
		} else if (ret == NVRAM_GET_FAILED) {
			throw new STBException(STBException.NVRAM_GET_FAILED);
		}
	}

	/**
	 * Gets the feature current state. If notification reason is feature active
	 * state application can call this method to get the current feature state.
	 * 
	 * This should be called only if the notification type is
	 * {@link NOTIFICATION_TYPE_LOW_BALANCE}
	 * 
	 * @return int - This may be one of the following.
	 *         {@link SubscriptionExpirationInfo#FEATURE_ACTIVE}
	 *         {@link SubscriptionExpirationInfo#FEATURE_DEACTIVE}
	 */
    public int getFeatureState()
    {
        return this.featureState;
    }
	
    /**
 	 * Gets the subscription end date.
 	 *
 	 * @return long - the subscription expiration date in seconds.
 	 *
 	 */
    public long getSubscriptionExpirationDate() {
        return this.expirationDate;
    }

    /**
	 * Gets number of days before the subscription expiration date
	 * warning threshold starts
	 * 
	 * @return int - warning threshold in days
	 */
    public int getWarningThresholdInDays() {
        return this.warningThresholdInDays;
    }

    /**
	 * Get number of days before the subscription expiration date
	 * critical threshold starts
	 * 
	 * @return int - critical threshold in days
	 */
    public int getCriticalThresholdInDays() {
        return this.criticalThresholdInDays;
    }

	/**
	 * Gets the minimum recharge amount required for subscription.
	 * 
	 * @return int - the minimum re charge amount. This is be positive integer
	 *         value
	 */
    public int getMinRechargeAmount() {
        return this.minRechargeAmount;
    }
	
	/**
	 * Gets the time of day from which the low balance osd display should start
	 * 
	 * @return int - number of minutes from midnight
	 */
    public int getOSDDisplayStartTime() {
        return this.timeofDay;
    }
	
	/**
	 * Gets periodicity between OSD's display in minutes
	 * 
	 * @return int - periodicity in minutes
	 */
    public int getOSDPeriodicity() {
        return this.periodicity;
    }
	
	/**
	* Marks the subscription expiration bmail as read. 
	* subscription expiration bmail is not sent by broadcaster rather 
	* it is auto generated by interactive application.
	* A successful call to this function should hide the bmail notification 
	* icon in EPG until change in threshold state. This state is stored in 
	* EPG persistent area. 
	*/
	public void setLowBalanceBmailAsRead() {
		natSetLowBalanceBmailAsRead();
    }

	public boolean getLowBalanceBmailReadStatus(){
		return natGetLowBalanceBmailReadStatus();
	}
	
	/* Native Functions */
  	private static native int natGetSubscriptionExpirationParams(SubscriptionExpirationInfo expirationInfo);
	private static native void natSetLowBalanceBmailAsRead();
	private static native boolean natGetLowBalanceBmailReadStatus();

	}

