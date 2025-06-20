/* ***************************************************************************
 *  Copyright (c) 2017  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.stream
 *  File Name           :  TuneRequestNotificationListener.java
 *  Author              :  vinaykumarb
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:        $$Author:         $$Date:             $
 *
 ******************************************************************************/
package com.nds.epg.stream;

/**
 * This class notifies a tune request initiated in lower layers. Application can
 * register to this listener to take appropriate action on tune request
 * depending on the reason
 */

public interface TuneRequestNotificationListener {

	/**
	 * UNKNOWN reason
	 */
	public static final int TUNE_REQUEST_REASON_UNKNOWN = 0;
	/**
	 * Reason to notify application when app engine tries to switch to OTT from
	 * SAT or IPMC service instance
	 */
	public static final int SWITCH_CURRENT_SERVICE_FROM_HYBRID_TO_OTT = 1;

	/**
	 * This method is used to notify the application when a tune request is
	 * initiated from lower layers. When the application is in a situation(only
	 * special cases like PIP video with OTT and main service tries to switch
	 * from hybrid instance to OTT instance and only single instance of OTT
	 * allowed) in which it wants to be notified if the lower layer tries to
	 * tune to a service, then the application registers itself with the lower
	 * layers. When the lower layer proceeds to tune to a service and finds that
	 * there is a listener registered, then it notifies the registered listener
	 * using this method with appropriate reason and does not proceed tune. This
	 * tune notification is notified ONLY is special situations like mentioned
	 * above.
	 *
	 * @param reason
	 *            SWITCH_CURRENT_SERVICE_FROM_HYBRID_TO_OTT
	 */
	public void notifyTuneRequest(final int reason);
}
