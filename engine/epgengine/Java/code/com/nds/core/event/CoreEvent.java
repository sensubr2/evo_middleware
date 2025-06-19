/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Krakatoa 2
 *  Task/Module Name    :  com.nds.core.event
 *  File Name           :  CoreEvent.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *  Description         :  
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   CoulS  $$Date:   Jun 19 2002 08:53:10  $
 *
 ******************************************************************************/

package com.nds.core.event;

/**
 * The base class for events within the CORE Event model. Sub classes extend
 * this to add extra information for specific event types.
 */
public abstract class CoreEvent {
	/**
	 * The code of the event that occurred.
	 */
	public int code;

	/**
	 * The time when this key has been generated.
	 */
	public int timeStamp;
}
