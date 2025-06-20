/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name	:  com.nds.core.epg.diagnostics
 *  File Name           	:  PersistentStoreDiagnosticsImpl.java
 *  Author              	:
 *  Originated          	:
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.PersistentStoreDiagnostics;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.diagnostics.DiagnosticsException;


/**
 * The <code>PersistentStoreDiagnosticsImpl</code> interface provides methods to get the
 * Modem diagnostics information.<br>
 * </br>
 */
public final class PersistentStoreDiagnosticsImpl implements PersistentStoreDiagnostics{


	private int recoveryItem[] = null;


	public PersistentStoreDiagnosticsImpl() {

		/** 	 Array of 31 nvram Item is allocated ,
		*	   It is to be updated,
		*	 whenever there is a change in "enum NVRAM_ITEM_ID in Nvaram.h" of native layer
		*/
		recoveryItem = new int[MAX_NO_PERSISTENTSTORE_ITEM];
	}


	/**
	 * Method can be used to get Data integrity Status that have encountered corruption
	 * and restored to default values in PersistentStore
	 *
	 * @param void
	 *
	 * @return Status based on Disaster recovery success or Disaster recovery failure
	 * @throws DiagnosticsException
	 *             Requested Diagnostics information is not available.
	 *
	 */
	 public byte getPersistentStoreItemIntegrityStatus() throws DiagnosticsException
	 {
		int status = JNI.OK;
		int recoveryStatus = 0;
		status = natGetNvramDisasterRecoveryItemList(recoveryItem,(int)recoveryItem.length);

		if(status == JNI.OK )
		{
			recoveryStatus = recoveryItem[0];

			if(recoveryStatus == MAX_NO_PERSISTENTSTORE_ITEM){

				return (INTEGRITY_CHECK_ALL_ITEMS_RECOVERED);
			}
			else if((recoveryStatus > 0)&&(recoveryStatus < MAX_NO_PERSISTENTSTORE_ITEM)){

				return (INTEGRITY_CHECK_FEW_ITEMS_RECOVERED);
			}

			return(INTEGRITY_CHECK_ALL_ITEMS_OK);

		}
		else
		{
				throw new DiagnosticsException(
						PersistentStoreException.OPERATION_FAILED,
						"Unable to retrieve the PersistentStore DisasterRecoveryItem");
		}

	 }
	/**
	* Gets the list of items that have encountered corruption and restored to default values in PersistentStore
	* during the data integrity check on bootup
	*
	* @returns list of disaster recoveryItem
	* @throws InvalidParameterException
	*             If passed parameter diagType is Invaild
	*
	*  @throws DiagnosticsException
	*             Requested Diagnostics information is not available.
	*/
	public int[] getPersistentStoreRecoveredItemList() throws DiagnosticsException
	{

			if(recoveryItem == null)
			{
				throw new DiagnosticsException(
						PersistentStoreException.OPERATION_FAILED,
						"Unable to retrieve the PersistentStore DisasterRecoveryItem");
			}
			return recoveryItem;
	 }

    public int getCorruptionDate(final byte nvramAreaID) throws DiagnosticsException
    {
    	final Integer date = new Integer(0);
        final Integer count = new Integer(0);

        if (nvramAreaID != EPG_AREA_NVRAM) {
            throw new IllegalArgumentException();
        }

        if ( JNI.OK  != natGetNvramCorruptionInfo(date, count)) {
            throw new DiagnosticsException(
                        DiagnosticsException.OPERATION_FAILED);
        }

        return date.intValue();
    }

    public int getCorruptionCount() throws DiagnosticsException
    {
    	final Integer date = new Integer(0);
        final Integer count = new Integer(0);

        if ( JNI.OK  != natGetNvramCorruptionInfo(date,count)) {
            throw new DiagnosticsException(
                        DiagnosticsException.OPERATION_FAILED);
        }

        return count.intValue();
    }

	/**
	 * This native method that returns the list of DisasterRecovery Item if NVRAM recovery has been done
	 *
	 * @param recoveryItem
	 * @return Status based on Disaster recovery success or Disaster recovery failure
	 */
	private static native int natGetNvramDisasterRecoveryItemList(int[] recoveryItem,int ItemLength);

	private static native int natGetNvramCorruptionInfo(Integer date, Integer count);
}
