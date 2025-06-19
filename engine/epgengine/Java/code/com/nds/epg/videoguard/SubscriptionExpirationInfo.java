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
 *  File Name           :  SubscriptionExpirationInfo.java                      *
 *  Author              :  Basavantak                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to get subscription expiration data        *
 *                      :                                                       *
 *                                                                              *
 *******************************************************************************/
package com.nds.epg.videoguard;

/**
 * Interface to get subscription expiration related information.<br>
 * 
 * If the {@link SubscriptionExpirationInfo#getNotificationType()} is
 * {@link NOTIFICATION_TYPE_LOW_BALANCE}, below are valid.<br>
 * {@link SubscriptionExpirationInfo#getThresholdType()},<br>
 * {@link SubscriptionExpirationInfo#getDaysRemaining()},<br>
 * {@link SubscriptionExpirationInfo#getMinRechargeAmount()},<br>
 * {@link SubscriptionExpirationInfo#getNotificationReason()},<br>
 * {@link SubscriptionExpirationInfo#getFeatureState()}<br>
 * 
 * If the {@link SubscriptionExpirationInfo#getNotificationType()} is
 * {@link NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION}, below are valid.<br>
 * {@link SubscriptionExpirationInfo#getOSDDuration()},<br>
 * {@link SubscriptionExpirationInfo#getThresholdType()},<br>
 * {@link SubscriptionExpirationInfo#getDaysRemaining()}<br>
 * {@link SubscriptionExpirationInfo#getCaServiceId()}<br>
 *
 * @see SubscriptionExpirationListener for more information
 */
public interface SubscriptionExpirationInfo {

    /** subscription expiration Safe period . */
    public static final int THRESHOLD_TYPE_SAFE = 1;

    /** subscription expiration Warning period . */
    public static final int THRESHOLD_TYPE_WARNING = 2;

    /** subscription expiration Critical period. */
    public static final int THRESHOLD_TYPE_CRITICAL = 3;

	/** subscription expiration date elapsed */
    public static final int THRESHOLD_TYPE_ELAPSED = 4;

    /** Subscription expiration feature enabled */
    public static final int FEATURE_ACTIVE = 1;

    /** Subscription expiration feature disabled */
    public static final int FEATURE_DEACTIVE = 2;

	/** Low Balance notification response */
	public static final int NOTIFICATION_TYPE_LOW_BALANCE = 1;

	/** Prepaid Service expiration notification response */
	public static final int NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION = 2;

	/**
	 * Notification reason BIT_MASK_NONE. It means Notification sent because the
	 * STB has reached threshold {@link #THRESHOLD_TYPE_SAFE},
	 * {@link #THRESHOLD_TYPE_WARNING}, {@link #THRESHOLD_TYPE_CRITICAL} or time
	 * of day to display OSD reached or periodicity reached
	 */
    public static final int BIT_MASK_NONE = 0x0000;

	/**
	 * The Constant FEATURE_BIT_MASK. In reason code if this bit is set it
	 * specifies that notification is received because there is change in
	 * feature state
	 */
    public static final int FEATURE_BIT_MASK = 0x0001;

	/**
	 * The Constant RECHARGE_AMOUNT_BIT_MASK. In reason code if this bit is set
	 * it specifies that notification is received because there is change in
	 * minimum recharge amount
	 */
    public static final int RECHARGE_AMOUNT_BIT_MASK = 0x0002;

	/**
	 * The Constant THRESHOLD_BIT_MASK. In reason code if this bit is set it
	 * specifies that notification is received because there is change in
	 * warning or critical threshold period
	 */
    public static final int THRESHOLD_BIT_MASK = 0x0004;

	/**
	 * The Constant TIME_OF_DAY_BIT_MASK. In reason code if this bit is set it
	 * specifies that notification is received because there is change in time
	 * of day value
	 */
    public static final int TIME_OF_DAY_BIT_MASK = 0x0008;

	/**
	 * The Constant PERIODICITY_BIT_MASK. In reason code if this bit is set it
	 * specifies that notification is received because there is change in
	 * periodicty value
	 */
    public static final int PERIODICITY_BIT_MASK = 0x0010;

	/**
	 * The Constant END_DATE_BIT_MASK. In reason code if this bit is set it
	 * specifies that notification is received because there is change in
	 * subscription end date
	 */
    public static final int END_DATE_BIT_MASK = 0x0020;

	/**
	 * Get threshold type.This value indicates system threshold state.
	 * 
	 * This method can be called for both the low balance and prepaid service
	 * expiration notification.
	 * 
	 * @return int - This may be one of following
	 *         {@link SubscriptionExpirationInfo#THRESHOLD_TYPE_SAFE}
	 *         {@link SubscriptionExpirationInfo#THRESHOLD_TYPE_WARNING}
	 *         {@link SubscriptionExpirationInfo#THRESHOLD_TYPE_CRITICAL}
	 *         {@link SubscriptionExpirationInfo#THRESHOLD_TYPE_ELAPSED}
	 */
    public abstract int getThresholdType();

	/**
	 * Get number of days remaining. Number of days from the current date to the
	 * subscription expiration date.
	 * 
	 * This method can be called for both the low balance and prepaid service
	 * expiration notification.
	 * 
	 * @return int - daysRemaining
	 */
    public abstract int getDaysRemaining();

	/**
	 * Gets the minimum re charge amount required for subscription.
	 * 
	 * This should be called only if the notification type is
	 * {@link NOTIFICATION_TYPE_LOW_BALANCE}
	 * 
	 * @return int - the minimum re charge amount. This is be positive integer
	 *         value
	 */
	public abstract int getMinRechargeAmount();

	/**
	 * Gets the notification reason.Reason may be regular notification or
	 * notification is sent because there is a change in one or combination of
	 * below configuration parameters. 1. feature active state 2. minimum re
	 * charge amount 3. Threshold(warning or/and critical) 4. Time of day to
	 * display OSD 5. Periodicity 6. Subscription end date.
	 * 
	 * In case if it is regular notification(threshold, periodicity or Day of
	 * time to display OSD has reached) reason will be
	 * {@link SubscriptionExpirationInfo#BIT_MASK_NONE} Else if notification is
	 * due to personal data change or subscription end date change application
	 * has to check the reason against the masks to get the correct reason code
	 * Available mask are {@link SubscriptionExpirationInfo#FEATURE_BIT_MASK}
	 * {@link SubscriptionExpirationInfo#RECHARGE_AMOUNT_BIT_MASK}
	 * {@link SubscriptionExpirationInfo#THRESHOLD_BIT_MASK}
	 * {@link SubscriptionExpirationInfo#TIME_OF_DAY_BIT_MASK}
	 * {@link SubscriptionExpirationInfo#PERIODICITY_BIT_MASK}
	 * {@link SubscriptionExpirationInfo#END_DATE_BIT_MASK}
	 * 
	 * Examples: 1. If notification reason is 0 then it is regular
	 * notification.Don't have to compare with other Bit masks. 2. If
	 * notification reason is 1, then {@link #FEATURE_BIT_MASK} is set.In this
	 * case EPG has to use the method {@link #getFeatureState()} to know the new
	 * feature state. 3. If notification reason value is 0x18, then
	 * {@link #TIME_OF_DAY_BIT_MASK} and {@link #PERIODICITY_BIT_MASK} are set.
	 * 
	 * This should be called only if the notification type is
	 * {@link NOTIFICATION_TYPE_LOW_BALANCE}
	 * 
	 * @return int - the notification reason
	 */
	public abstract int getNotificationReason();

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
    public abstract int getFeatureState();

	/**
	 * Gets the duration of the Expiration message OSD (For Prepaid Service
	 * expiration), to be displayed to the User.
	 * 
	 * This should be called only if the notification type is
     * {@link NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION}
	 * 
	 * @return int - The time delay in Seconds.
	 */
	public abstract int getOSDDuration();

	/**
	 * Gets the Notification type. The type will tell whether this notification
	 * came for Low balance Or Prepaid Service expiration.
	 * 
	 * @return int - type will be one of the following.
	 *         {@link SubscriptionExpirationInfo#NOTIFICATION_TYPE_LOW_BALANCE}
	 *         {@link SubscriptionExpirationInfo#NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION}
	 */
	public abstract int getNotificationType();

    /**
     * Gets the CaServiceId.
     *
     * This should be called only if the notification type is
     * {@link NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION}
     *
     * @return int
     */
    public abstract int getCaServiceId();

	/**
	 * Gets the time of day from which the low balance osd display should start
	 * 
	 * @return int - 
	 */
    public int getOSDDisplayStartTime();
	
}

