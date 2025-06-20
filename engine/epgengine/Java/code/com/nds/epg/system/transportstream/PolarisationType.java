/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.epg.system.TransportStream
 *  File Name           :  PolarisationType.java
 *  Author              :  rakesh sethia
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:42  $
 *
 ******************************************************************************/

package com.nds.epg.system.transportstream;

/**
 * The PolarisationType interface defines the various Polarisation types of the
 * transmitted signal. Used only for a satellite box.
 */
public interface PolarisationType {

	/**
	 * Horizontal Polarisation type
	 */
	public static final int HORIZONTAL = 0;

	/**
	 * Vertical Polarisation type
	 */
	public static final int VERTICAL = 1;

	/**
	 * Circular Left Polarisation type
	 */
	public static final int CIRCULAR_LEFT = 2;

	/**
	 * Circular Right Polarisation type
	 */
	public static final int CIRCULAR_RIGHT = 3;
}
