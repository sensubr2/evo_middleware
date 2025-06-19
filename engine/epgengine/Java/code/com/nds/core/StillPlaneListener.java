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
*  Task/Module Name    :  com.nds.core.StillPlaneListener  object implementation
*  File Name           :  StillPlaneListener .java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   CoulS  $$Date:   Jun 19 2002 08:53:10  $
*
******************************************************************************/

package com.nds.core;

/**
 * <p>Listener event interface for reporting status of a still plane render
 * operation.</p>
 */

public
interface StillPlaneListener 
{
	/**
	 * When a still plane operation that was being monitored has completed,
	 * this method is invoked.
	 *
	 * @param	code		See below for the status codes.
	 *	 <table border="1">
	 *<thead>
	 *<tr>
	 *	<th align="left">Status Code</th>
	 *	<th align="left">Description</th>
	 *</tr>
	 *</thead>
	 *<tr>
	 *	<td>0</td>
	 *	<td>Decoding SUCCESS</td>
	 *</tr>
	 *<tr>
	 *	<td>1</td>
	 *	<td>Bad parameter.</td>
	 *</tr>
	 *<tr>
	 *	<td>2</td>
	 *	<td>Feature not supported.</td>
	 *</tr>
	 *<tr>
	 *	<td>3</td>
	 *	<td>Decoding FAILED.</td>
	 *</tr>
	 *</table>
	 *
	 */
	public
	void stillPlaneStatus( int code );
}
 
