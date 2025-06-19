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
 *  Task/Module Name	:  com.nds.epg.diagnostics
 *  File Name           	:  PersistentStoreDiagnostics.java
 *  Author              	:
 *  Originated          	:
 *
 ******************************************************************************
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

import com.nds.epg.system.persistentstore.NvramItemType;


/**
 * The <code>PersistentStoreDiagnostics</code> interface provides methods to get the
 * PersistentStore Diagnostics information.<br>
 * </br>
 */
public interface PersistentStoreDiagnostics {

	/**
	 * PersistentStoreDiagnostics Type -Integrity of the PersistentStore Items ok
	 */
	 public static final byte INTEGRITY_CHECK_ALL_ITEMS_OK = 0;

	/**
	 * PersistentStoreDiagnostics Type -PersistentStore Few Items that encountered corruption and restored to default values
	 */
	 public static final byte INTEGRITY_CHECK_FEW_ITEMS_RECOVERED = 1;

	/**
	 * PersistentStoreDiagnostics Type -PersistentStore All  Items that encountered corruption and restored to default values
	 */

	 public static final byte INTEGRITY_CHECK_ALL_ITEMS_RECOVERED = 2;
	/**
  	 *  Max No of NVRAM Item ID present in the nvram Enum
   	*  It is to be updated, whenever there is a change in
   	*  "enum NVRAM_ITEM_ID in Nvaram.h"
   	*
	**/
  	public static final int MAX_NO_PERSISTENTSTORE_ITEM = NvramItemType.NV_ALL_ITEM ;

  	/**
	 * EPG NVRAM area ID.
	 */
	public static final byte EPG_AREA_NVRAM = 10;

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
	public byte getPersistentStoreItemIntegrityStatus() throws DiagnosticsException;
	/**
	* Gets the list of items that have encountered corruption and restored to default values in PersistentStore
	* during the data integrity check on bootup
	*
	* @returns list of disaster recoveryItem
	*
	*  @throws DiagnosticsException
	*             Requested Diagnostics information is not available.
	*/
	public int[] getPersistentStoreRecoveredItemList() throws DiagnosticsException;

	/**
	 * Gets the last occurrence of NVRAM corruption date in MJD format.
	 * Default value is zero in case there was no corruption.
	 *
	 * @param nvramAreaID ID of the interested component {@link #EPG_AREA_NVRAM}
	 *
	 * @return the NVRAM corruption date in MJD format
	 *
	 * @throws DiagnosticsException will be thrown if failed to retrieve date from NVRAM.
	 * @throws IllegalArgumentException If wrong NVRAM Area ID is passed.
	 */
	public int getCorruptionDate(byte nvramAreaID) throws DiagnosticsException;

    /**
     * Gets the count of number of times NVRAM corruption found.
     *
     * @return the corruption count
     *
     * @throws DiagnosticsException will be thrown if failed to retrieve
     *  		corruption count from NVRAM
     */
    public abstract int getCorruptionCount() throws DiagnosticsException;
}

