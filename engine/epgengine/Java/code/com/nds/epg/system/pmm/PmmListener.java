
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
* <code> PmmListener</code> is the listener needs to be implemented by Application
* to let Engine know that, EPG is not doing any activity on StandBy and Engine may
* perform its standby activities.
*/

public interface PmmListener{

    /**
    * this method is the callback function to be implemented by Application.
    * This helps Engine know whether EPG is doing any activity in StandBy or not.
    * @param void
    * @return byte. for values @link com.nds.core.epg.system.pmm.PmmState.
    */
    public byte notifyPMMReady();
}


