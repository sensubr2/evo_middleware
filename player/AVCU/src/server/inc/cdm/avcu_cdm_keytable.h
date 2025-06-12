/*
  Copyright (c) CISCO 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _AVCU_CDM_KEYTABLE_H_
#define _AVCU_CDM_KEYTABLE_H_

#include <systemutil_dlist.h>
#include "avcu_cdm_config.h"

/* AVCU CDM Server Key Mapping Table Entry */
typedef struct AVCU_CDM_KeyTable_Entry_Tag
{
    ACVU_CDM_RAW_DATA kid; /* struct containing pointer to byte array and its length  */
    ACVU_CDM_RAW_DATA key; /* struct containing pointer to byte array and its length  */
    uint32_t vgc_drm_key_handle; /* a handle that represents the key in VGC DRM */
    uint16_t timestamp_key_used; /* notion of time at which key was used */
    uint16_t ref_cnt_num_decrypters; /* count of number of times key has been referred to by different decrypters */
}AVCU_CDM_KeyTable_Entry;

#define AVCU_CDM_KEYTABLE_UPDATE_TIMESTAMP(entry, cur_timestamp) ((entry)->timestamp_key_used = (cur_timestamp))

/* AVCU_CDM_KeyTable_Init initialise SYSTEMUTIL_DLIST library */
SYSTEM_STATUS AVCU_CDM_KeyTable_Init(void);

/* AVCU_CDM_KeyTable_Term terminate SYSTEMUTIL_DLIST library */
SYSTEM_STATUS AVCU_CDM_KeyTable_Term(void);

/* AVCU_CDM_KeyTable_Create creates SYSTEMUTIL_DLIST for AVCU CDM Server Key Mapping Table */
SYSTEM_STATUS AVCU_CDM_KeyTable_Create(SYSTEMUTIL_DLIST_List_t *KeyTableList);

/* AVCU_CDM_KeyTable_Add adds the (kid, key) pair to the key mapping table.
 * Other data associated with the kid can be stored here as well.
 * Add will also set ref_cnt to 1
 *
 * INPUT
 * KeyTableList: KeyTable
 * kid         : is the primary key for the table (on which this list can be searched for)
 * key         : can be NULL when kid is added to allow key to be added later on
 *               (when media key update happens)
 *
 * OUTPUT
 * ppKeyTblEntry: Returns key table entry row where kid has been added
 *                Can be null if caller doesn't care
 */
SYSTEM_STATUS AVCU_CDM_KeyTable_Add(SYSTEMUTIL_DLIST_List_t KeyTableList,
                                    const ACVU_CDM_RAW_DATA *kid,
                                    const ACVU_CDM_RAW_DATA *key,
                                    AVCU_CDM_KeyTable_Entry **ppKeyTblEntry);

/* AVCU_CDM_KeyTable_UpdateKey updates the "key" in (kid, key) mapping table.
 *
 * KeyTableList: KeyTable
 * kid         : is the primary key for the table (on which this list can be searched for)
 * key         : key to be updated.
 */
SYSTEM_STATUS AVCU_CDM_KeyTable_UpdateKey(  SYSTEMUTIL_DLIST_List_t KeyTableList,
                                            const ACVU_CDM_RAW_DATA *kid,
                                            const ACVU_CDM_RAW_DATA *key);

/* AVCU_CDM_KeyTable_Remove(): Removes an entry from (kid, key) mapping table if ref cnt is 1.
 *
 * KeyTableList         : KeyTable
 * kid                  : is the primary key for the table (on which this list can be searched for)
 * p_vgc_drm_key_handle : Returns vgc_drm_key_handle if the kid is deleted from key table.
 *                        This will be VGC_DRM_INVALID_OBJECT_HANDLE when kid has not
 *                        deleted from key table, or when it has not been set into VGC.
 *                        p_vgc_drm_key_handle can be null if caller is not interested in
 *                        obtaining VGC handle.
 */
SYSTEM_STATUS AVCU_CDM_KeyTable_Remove(SYSTEMUTIL_DLIST_List_t KeyTableList,
                                       const ACVU_CDM_RAW_DATA *kid,
                                       uint32_t *p_vgc_drm_key_handle);

/* AVCU_CDM_KeyTable_Get() retrieves the entry as AVCU_CDM_KeyTable_Entry, and NODE
 * for given kid from the key mapping table.
 *
 * INPUT         :
 * KeyTableList  : key table mapping table
 * kid           : kid to search for in the mapping table
 *
 * OUTPUT        :
 * entry         : will be non NULL when entry is found
 *                 will be NULL when entry is not found
 *
 * p_node        : will be non SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE when entry is found
 *                 will be SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE when entry is not found
 *                 (can be sent as NULL if output is not desired)
 *
 * return status : will be OK for both found and not found
 *                 will be ERROR only when parameters are wrong or Dlist reports a problem
 *
 */
SYSTEM_STATUS AVCU_CDM_KeyTable_Get(SYSTEMUTIL_DLIST_List_t KeyTableList,
                                    const ACVU_CDM_RAW_DATA *kid,
                                    AVCU_CDM_KeyTable_Entry **ppKeyTblEntryToGet,
                                    SYSTEMUTIL_DLIST_ListNode_t *p_node);

/* AVCU_CDM_KeyTable_FindLruEntry retrieves the entry which is least recently used for decryption  */
SYSTEM_STATUS AVCU_CDM_KeyTable_FindLruEntry(SYSTEMUTIL_DLIST_List_t KeyTableList, AVCU_CDM_KeyTable_Entry **pp_lru_entry);

/* AVCU_CDM_KeyTable_UpdateVgcDrmKeyHandle updates vgc_drm_key_handle and timestamp for the key table entry */
SYSTEM_STATUS AVCU_CDM_KeyTable_UpdateVgcDrmKeyHandle(AVCU_CDM_KeyTable_Entry *entry, uint32_t vgc_drm_key_handle);

/* AVCU_CDM_KeyTable_Destroy deallocates the memory of KEYID, KEY, destroys all the nodes, destroy the key mapping table */
SYSTEM_STATUS AVCU_CDM_KeyTable_Destroy(SYSTEMUTIL_DLIST_List_t KeyTableList);

#ifdef AVCU_CDM_DBG_KEY_TABLE
#define AVCU_CDM_KeyTable_PrintKeyTable(KeyTableList) AVCU_CDM_KeyTable_PrintKeyTable_X((KeyTableList), __FUNCTION__)
/* Print the key table */
SYSTEM_STATUS AVCU_CDM_KeyTable_PrintKeyTable_X(SYSTEMUTIL_DLIST_List_t KeyTableList, const char *called_from);
#else
#define AVCU_CDM_KeyTable_PrintKeyTable(KeyTableList)
#endif /* #ifdef AVCU_CDM_DBG_KEY_TABLE */

#endif /* #ifndef _AVCU_CDM_KEYTABLE_H_ */
