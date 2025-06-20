/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.core.deliverydescriptor
 *  File Name           :  GuardInterval.java
 *  Author              :  Ajith J
 *  Description         :  Defines guard interval values used for terrestrial box
 *
 *******************************************************************************/

package com.nds.core.deliverydescriptor;

/**
 * The GuardInterval interface defines the different guard interval values used
 * for the transmition of data by DVB-T.
 */
public interface GuardInterval {
	/**
	 * Guard Interval 1/32
	 */
	public static final byte GUARD_INTERVAL_1_32 = 0;
	/**
	 * Guard Interval 1/16
	 */
	public static final byte GUARD_INTERVAL_1_16 = 1;
	/**
	 * Guard Interval 1/8
	 */
	public static final byte GUARD_INTERVAL_1_8 = 2;
	/**
	 * Guard Interval 1/4
	 */
	public static final byte GUARD_INTERVAL_1_4 = 3;
	/**
	 * Guard Interval Auto
	 */
	public static final byte GUARD_INTERVAL_AUTO = 4;
}
