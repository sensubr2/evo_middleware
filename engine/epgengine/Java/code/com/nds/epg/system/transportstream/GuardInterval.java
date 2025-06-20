/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Engine
 *  Task/Module Name    :  com.nds.epg.system.TransportStream
 *  File Name           :  GuardInterval.java
 *  Author              :  raghug
 *  Originated          :  
 *  Description         :  Defines guard interval values used for terrestrial box
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.transportstream;

/**
 * The GuardInterval interface defines the different guard interval values used 
 * for a Terrestrial box.
 */
public interface GuardInterval
{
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
