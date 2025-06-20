
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************/ 
package com.nds.epg.system.pmm;

/**
* Interface to define state of PMM(Power management Module). To be set by application
* only after EPGE notifies to application after entering standby.
*/
public interface PmmState{
	/**
	* PMM_START: let PMM start activity checking in the standby mode. 
	* Application shall request engine to start activities in standby mode
	* if there are no pending activities from application.
	*/
	public final byte PMM_START = 1;

	/**
	* PMM_POSTPONE: Application post pone checking of any activities in standby mode.
	*/

	public final byte PMM_POSTPONE = 2;
}
