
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

import com.nds.core.epg.system.pmm.PmmManagerImpl;

/**
*<code> PmmManager </code> class is a singleton which provides information of Application's
* status to middleware on StandByacts whether Application is performing any activity on
* StandBy.
* 
*/
public abstract class PmmManager {

    private static PmmManager _instance = null;

 
    /**
    *this method returns the instance or concrete object of PmmManager class
    *@returns PmmManager instance
    */
    public static PmmManager getInstance() {
    if (_instance == null)
	    _instance = new PmmManagerImpl();
        return _instance;
    }

    /** 
    * This method registers for PmmListener notifications.
    * @param PmmListener instance implemented by application
    */
    public abstract void registerPmmListener(PmmListener listener);

    /** 
    * This method deregisters PmmListener notifications.
    * @param PmmListener instance implemented by application
    */
    public abstract void deregisterPmmListener(PmmListener listener);

}

