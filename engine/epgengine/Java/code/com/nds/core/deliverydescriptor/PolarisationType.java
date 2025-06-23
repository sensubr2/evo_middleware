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
 *  File Name           :  PolarisationType.java
 *  Author              :  Ajith J
 *  Description         :  														*
 *
 *******************************************************************************/

package com.nds.core.deliverydescriptor;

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