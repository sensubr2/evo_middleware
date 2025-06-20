/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Engine                                               *
 *  Task/Module Name    :  com.nds.epg.videoguard                               *
 *  File Name           :  SubscriptionExpirationInfoImpl.java                      *
 *  Author              :  Basavantak                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Implementation class to get subscription expiration  *
 *                          data                                                *
 *                                                                              *
 *******************************************************************************/

package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.SubscriptionExpirationInfo;

/**
 * The Class SubscriptionExpirationInfoImpl.
 */
public class SubscriptionExpirationInfoImpl implements SubscriptionExpirationInfo {

    /** The threshold type. safe (1)/warning(2)/critical(3) */
    private int thresholdType = THRESHOLD_TYPE_SAFE;

    /** Number of days from the current date to the subscription expiration date. */
    private int daysRemaining = 0;

    /** The minimum re charge amount required for subscription */
    private int minRechargeAmount = 0;

    /** Notified reason */
    private int notificationReason = BIT_MASK_NONE;

    /** Feature Active status */
    private int featureState = FEATURE_DEACTIVE;

    /** Duration of Expiration date of the service on OSD */
    private int displayDuration = 0;

    /** Gets the Notification type. Low balance/Prepaid Service expiration. */
    private int notificationType = 0;

    /* This is the Ca service Id of the current watching service */
    private int caServiceId = 0;

	/**  time of the day to show low balance OSD. */
	private int timeofDay = 0;

    /**
     * Default constructor.
     *
     * @param remainingDays - the remaining days
     */
    public SubscriptionExpirationInfoImpl(){
        natGetSubscriptionExpirationInfo(this);
    }

    /* (non-Javadoc)
     * @see com.nds.epg.videoguard.SubscriptionExpirationInfo#getDaysRemaining()
     */
    public int getDaysRemaining() {
        return this.daysRemaining;
    }

    /* (non-Javadoc)
     * @see com.nds.epg.videoguard.SubscriptionExpirationInfo#getMinRechargeAmount()
     */
    public int getMinRechargeAmount() {
        return this.minRechargeAmount;
    }

    /* (non-Javadoc)
     * @see com.nds.epg.videoguard.SubscriptionExpirationInfo#getThresholdType()
     */
    public int getThresholdType() {
        return this.thresholdType;
    }

    /* (non-Javadoc)
     * @see com.nds.epg.videoguard.SubscriptionExpirationInfo#getNotificationReason()
     */
    public int getNotificationReason()
    {
        return this.notificationReason;
    }

    /* (non-Javadoc)
     * @see com.nds.epg.videoguard.SubscriptionExpirationInfo#getFeatureState()
     */
    public int getFeatureState()
    {
        return this.featureState;
    }

    /* (non-Javadoc)
     * @see com.nds.epg.videoguard.SubscriptionExpirationInfo#getOSDDuration()
     */
    public int getOSDDuration()
    {
        return this.displayDuration;
    }

    /* (non-Javadoc)
     * @see com.nds.epg.videoguard.SubscriptionExpirationInfo#getNotificationType()
     */
    public int getNotificationType()
    {
        return this.notificationType;
    }

    /* (non-Javadoc)
     * @see com.nds.epg.videoguard.SubscriptionExpirationInfo#getCaServiceId()
     */
    public int getCaServiceId()
    {
        return this.caServiceId;
    }

	/**
	 * Gets the time of day from which the low balance osd display should start
	 * 
	 * @return int - number of minutes from midnight
	 */
    public int getOSDDisplayStartTime() {
        return this.timeofDay;
    }
	

    /* ****** Native methods ******* */

    private static native void natGetSubscriptionExpirationInfo(SubscriptionExpirationInfoImpl expirationInfo);
}

