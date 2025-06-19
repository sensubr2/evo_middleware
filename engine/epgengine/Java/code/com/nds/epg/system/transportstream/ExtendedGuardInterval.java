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
 *  File Name           :  ExtendedGuardInterval.java
 *  Author              :  Guruprasad Jois
 *  Originated          :
 *  Description         :  Defines different guard interval values supported by
 *                         Terrestrial boxes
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
 * The ExtendedGuardInterval interface defines the different guard interval values
 * currently supported by second generation terrestrial boxes[DVB-T2].
 */
public interface ExtendedGuardInterval extends GuardInterval
{
	/**
	 * Guard Interval 1/128
	 */
	public static final byte GUARD_INTERVAL_1_128 = 5;
	/**
	 * Guard Interval 19/128
	 */
	public static final byte GUARD_INTERVAL_19_128 = 6;
	/**
	 * Guard Interval 19/256
	 */
	public static final byte GUARD_INTERVAL_19_256 = 7;
}

