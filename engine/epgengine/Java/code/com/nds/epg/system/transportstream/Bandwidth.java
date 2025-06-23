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
 *  File Name           :  Bandwidth.java
 *  Author              :  Guruprasad Jois
 *  Originated          :
 *  Description         :  Defines the different bandwidth values supported by
 *                         terrestrial box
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
 * The Bandwidth interface defines the different bandwidth values supported
 * by terrestrial box.
 */
public interface Bandwidth
{
	/**
	 * Bandwidth 8 mega hertz
	 */
	public static final byte BANDWIDTH_8MHZ = 0;
	/**
	 * Bandwidth 7 mega hertz
	 */
	public static final byte BANDWIDTH_7MHZ = 1;
	/**
	 * Bandwidth 6 mega hertz
	 */
	public static final byte BANDWIDTH_6MHZ = 2;
	/**
	 * Bandwidth 5 mega hertz
	 */
	public static final byte BANDWIDTH_5MHZ = 3;
}

