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
 *  File Name           :  ExtendedBandwidth.java
 *  Author              :  Guruprasad Jois
 *  Originated          :
 *  Description         :  Defines the different bandwidth values supported by
 *                         second generation terrestrial boxes[DVB-T2]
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
 * The ExtendedBandwidth interface defines the different bandwidth values
 * currently supported by second generation terrestrial boxes[DVB-T2].
 */
public interface ExtendedBandwidth extends Bandwidth
{
	/**
	 * Bandwidth 10 mega hertz
	 */
	public static final byte BANDWIDTH_10MHZ = 4;
	/**
	 * Bandwidth 1,712 mega hertz
	 */
	public static final byte BANDWIDTH_1_712MHZ = 5;
}

