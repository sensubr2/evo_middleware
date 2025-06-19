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
*  Project Name        :  VOD over CABLE
*  Task/Module Name    :  VOD service Group ID 
*  File Name           :  VODGroupIDListener.java
*  Author              :  SHIV KEDIA
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   $$Author:    $$Date:    $
*
******************************************************************************/

package com.nds.core.vod;

/**
 * @deprecated : Please use new listener class {@link GroupIDInfoListener}
 * <P>This interface is used to handle VOD serive group ID events that are triggered to indicate
 * the status and GroupID for the VOD session.
 * </P>
 */

public interface VODGroupIDListener {
	/**
	  * Below interface is used to get the VOD group ID asynchronously throug call back.
	  */
	  
    /**
     *  Inbelow interface the status value will be eithe OK or one of the below expected constants.
     *  @status	An extended VOD GROUP ID status code constant. The following values are
     *  supported:
     *  {@link com.nds.core.vod.session #STATUS_GROUP_ID_NOT_ACQUIRED_YET},
     *  {@link com.nds.core.vod.session #STATUS_NETWORK_CONNECTIVITY_LOST},
     *  {@link com.nds.core.vod.session #STATUS_ASYNCHRONOUS},
     *  {@link com.nds.core.vod.session #STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS},
     */

    /**
     * Invoked when  application need service group ID  STATUS.
     */
    public void notifyVODGroupID(int status,int groupID);
}

/****************************************************************************
 ********************* END OF Flle ******************************************
 ****************************************************************************/

