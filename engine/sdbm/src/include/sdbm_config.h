/*******************************************************************************
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************/

/*! \file sdbm_config.h
 *  \brief This file maintains the configuration values for the sdbm.
 *
 *  This module is responsible for updating the states and setting up the
 *  configuration values from apptask(appengine)
 *
 *  \author RavichandranR
 */


#ifndef _SDBMCONFIG_H_
#define _SDBMCONFIG_H_

#define NUM_OF_BITS_IN_BYTE        (8)
/*******************************************************************************
 *                   Public Function Prototypes (Intra-module)                 *
 ******************************************************************************/
/*! \brief This function is used to initialize unitialized global variables
 *  \param void
 *  \return void
 */
void SDBMCONFIG_InitGlobals(void);

/*! \brief This function is used to get  the Bouquetid  from the sdbm global
 *  config structure
 *  \param void
 *  \return ULONG returns the value for Bouquetid
 */
USHORT SDBMCONFIG_GetBouquetId (void);

/*! \brief This function is used to get  the NetworkId  from the sdbm global
 *  config structure
 *  \param void
 *  \return ULONG returns the value for n/w id
 */
USHORT SDBMCONFIG_GetNetworkId (void);

#if defined (FEATURE_EPG_COLOURING)  || defined (FEATURE_SKIP_CHANNEL_BY_CARDBIT)
/*! \brief This function returns the EPG coloring information at the offset.
 *  \param offset Offset from which the information to be retrieved.
 *  \return Value at the specified offset
 */
UBYTE SDBMCONFIG_GetByteFromRegionDataBlock (UBYTE offset);

#endif

/*! \brief This function returns the Network scan start status.
 *  \param void
 *  \return TRUE if network scan started else false
 */
BOOLEAN SDBMCONFIG_IsNetworkScanStarted (void);

/*! \brief This function returns the status of allowing table processing.
 *  \param void
 *  \return TRUE if allowed else false
 */
BOOLEAN SDBMCONFIG_IsTableProcessingAllowed (void);

/*! \brief This function sets the SI table load status.
 *  \param[in] table_id Table Id for which the load status to be set
 *  \param[in] load_status Load Status
 *  \return OK/ERROR
 */
STATUS SDBMCONFIG_SetSITableLoadStatus (BOOLEAN load_status, ULONG table_id);


/*! \brief This function gets the SI table load status.
 *  \param[in] table_id Table Id for which the load status to be got
 *  \param[out] load_status Load Status
 *  \return OK/ERROR
 */
STATUS SDBMCONFIG_GetSITableLoadStatus (BOOLEAN *load_status, ULONG table_id);

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
/*! \brief This function returns BOOLEAN indicating if the SDBM Region Block cache is modified wrto new Region Block data in the card.
 *  \param void
 *  \return TRUE if Card Data is updated wrto last cached data in SDBM cache
 *		   FALSE if Card Data is not updated wrto last cached data/ Same as last cached data
 */
STATUS SDBMCONFIG_GetSkipRegionBlockUpdateStatus(_in_ UBYTE *region_data_block, _in_ BOOLEAN *is_updated);

/*! \brief This function returns BOOLEAN indicating if the cached SDBM Region Block cache is valid or not.
 *  \param void
 *  \return TRUE if Card Data is cached in SDBM cache
 *		   FALSE if Card Data is not written/cached in SDBM Cache. Ex: False in Cardless box, nothing would be written to the cache.
 */
BOOLEAN SDBMCONFIG_IsCachedRegionBlockDataValid(void);
#endif

#endif /*_SDBMCONFIG_H_*/

