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
*  Task/Module Name    :  com.nds.core.iVideoGuard.iVGBmailListener object implementation
*  File Name           :  iVGBmailListener.java
*  Author              :  Simon King
*  Originated          :  Simon King
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   kings  $$Date:   Mar 14 2003 12:10:36  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * <p>Listener event interface for reporting status change of the B-Mail store.</p>
 * <p>Changes may occur to the stored set of Bmail messages due to over-the-air reception 
 * of new messages and cancellations. If in the middle of reading Bmail messages, 
 * the interactive application is notified that the status of the Bmail messages have 
 * changed, the interactive application needs to read the Bmail messages from the 
 * beginning (by querying the number of Bmail messages and setting the index again).</p>
 */

public interface iVGBmailListener 
{
	/**
	 * When a change to the Bmail messages occurs, this listener is invoked.
	 */
	public void statusChange( );
}
 
//[FEATURE_IVG_END]//