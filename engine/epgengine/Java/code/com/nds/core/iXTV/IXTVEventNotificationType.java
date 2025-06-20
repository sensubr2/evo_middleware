/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.iXTV
 *  File Name           :  IXTVEventNotificationType.java
 *  Author              :  Praveen Kaliaperumal
 *  Originated          :  
 *
 ******************************************************************************/

package com.nds.core.iXTV;

//[FEATURE_IXTV_START]//
/**
 * <code>iXTVEventNotificationType</code> provides an interface for the XTV
 * event status type for which the notification has received.
 */
public interface IXTVEventNotificationType {
	/**
	 * Notification if an event is booked
	 */
	public static final int BOOKED = 361;

	/**
	 * Notification if an event is canceled
	 */
	public static final int CANCELED = 360;

	/**
	 * Notification if an event updated
	 */
	public static final int UPDATED = 362;
}

//[FEATURE_IXTV_END]//
