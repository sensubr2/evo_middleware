/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EpgEngine                                           	*
 *  Task/Module Name    :  com.nds.core.epg.user								*
 *  File Name           :  ViewingTimeStatusEvent.java              			*
 *  Author              :  Vivekanand Bollapinni                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Profile Viewing Time        	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.user;

import com.nds.epg.user.ViewingTimeStatusEvent;

public class ViewingTimeStatusEventImpl implements ViewingTimeStatusEvent {

	private int viewingStatus;

	public ViewingTimeStatusEventImpl(final int status) {
		this.viewingStatus = status;
	}

	public int getStatus() {
		return this.viewingStatus;
	}
}
