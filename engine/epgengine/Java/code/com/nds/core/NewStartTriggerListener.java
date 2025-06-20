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
*  Task/Module Name    :  com.nds.core.NewStartTriggerListener  object implementation
*  File Name           :  NewStartTriggerListener .java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   gibsonw  $$Date:   Sep 29 2003 10:25:24  $
*
******************************************************************************/

package com.nds.core;

import java.net.URL;

/**
 * <p>Specifies the interface to a listener for receiving start trigger events
 * which are not part of a service tune operation. (IE carousel changes).</p>
 */

public
interface NewStartTriggerListener 
{
	/**
     * This method is invoked when a start trigger is received. A start trigger
     * will be received when a tune has completed to a service that holds data.
	 *
	 * @param	url		A URL describing the new start trigger.
     *                  For example: <I>dsmcc:/00000003/index.htm</I>
	 * @return <code>true</code> if the event is handled by the application or
     *         <code>false</code> otherwise. Returning <code>false</code> will
     *         cause the application to exit.
	 */
	public 
	boolean newStartURLReceived( URL url );
}
 
