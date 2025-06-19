/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	
 *                                                                             	
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	
 * without whose prior written permission its contents must not be published,  	
 * adapted or reproduced in any form or disclosed or issued to any third party.	
 *******************************************************************************
 *  Project Name       :  EPGEngine 			                                           	
 *  Task/Module Name   :  com.nds.epg.videoguard							
 *  File Name          :  SubscriptionExpirationListener.java								
 *  Author             :   Basavanta				                                     	
 *  Originated         :									                  	
 *                                                                             	
 *  Description        :  Interface to deal subscription expiration notification.  	
 *                                                                             	
 *******************************************************************************/ 
 

package com.nds.epg.videoguard;

/**
 * Listener for subscription expiration notification. The listener behavior will
 * be different based on notification type
 * {@link SubscriptionExpirationInfo#getNotificationType()}.<br>
 * 
 * 1. If the notification type is {@link NOTIFICATION_TYPE_LOW_BALANCE} then
 * listener will be sent on system entering the threshold. If periodicity and
 * day of time available then notification will be sent for the same on
 * expiration in threshold period. <br>
 * Notification will also be sent if there is any change in any personal
 * data(via Data2IRD EMM) and subscription end date with proper reason code.<br>
 * 
 * 2. If the notification type is
 * {@link NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION} then the listener will
 * be called on each prepaid services (OPPV service) switching, and will not be
 * called on receiving of personal data(via Data2IRD EMM)
 * 
 * @see SubscriptionExpirationInfo
 */
public interface SubscriptionExpirationListener {

    /**
     * Subscription expiration notification.
     *
     * @param subscriptionExpirationInfo - SubscriptionExpirationInfo object
     */
    public void subscriptionExpirationStatus(SubscriptionExpirationInfo subscriptionExpirationInfo);
}

