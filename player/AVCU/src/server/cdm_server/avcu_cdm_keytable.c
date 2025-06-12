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
#include <stdlib.h>
#include "diag_log.h"
#include "avcu_cdm_config.h"
#include "avcu_cdm_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_server.h"
#include "avcu_cdm_server_ipc.h"
#include <systemutil_tbx.h>
#include <systemutil_dlist.h>

#include "avcu_cdm_keytable.h"
#include "vgc_drm_hardening.h"

/* Support upto 3 kid per decrypter session */
#define AVCU_CDM_MAX_KEY_PER_DECRYPTER (3U)
#define AVCU_CDM_MAX_KEY_ENTRIES ((MAX_CDM_DECRYPTER_SESSION) * (AVCU_CDM_MAX_KEY_PER_DECRYPTER))

extern uint32_t                 gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

/* Returns true if t1 occurs before t2, also takes care of uint16_t rollover at 65536 */
#define AVCU_CDM_T1_IS_BEFORE_T2(t1, t2)   ( ((int16_t) (t1) - (int16_t) (t2)) < 0 )

/* AVCU_CDM_KeyTable_CompareKid()
 *
 *  data : Entry in key table that needs to be worked upon, having type "AVCU_CDM_KeyTable_Entry *"
 *  p_kid: The "kid" we are looking for, having type "ACVU_CDM_RAW_DATA *"
 *
 *  returns 0 if "kid" is found in the key table
 */
static int32_t AVCU_CDM_KeyTable_CompareKid(const void *data, const void *p_kid);

/* AVCU_CDM_KeyTable_UpdateKey_AtEntry updates the "key" in (kid, key) mapping table.
 *
 * pKeyTblEntryToUpdate: Node of KeyTable (non-null)
 * key                 : key to be updated (non-null)
 *
 * Note: Caller to ensure that the parameters are non-null
 */
static SYSTEM_STATUS AVCU_CDM_KeyTable_UpdateKey_AtEntry(
                                            AVCU_CDM_KeyTable_Entry *pKeyTblEntryToUpdate,
                                            const ACVU_CDM_RAW_DATA *key);

/* AVCU_CDM_KeyTable_DeleteEntry deletes a row from the table */
static SYSTEM_STATUS AVCU_CDM_KeyTable_DeleteEntry(SYSTEMUTIL_DLIST_List_t      KeyTableList,
                                                    AVCU_CDM_KeyTable_Entry     *pKeyTblEntryToDelete,
                                                    SYSTEMUTIL_DLIST_ListNode_t dlistNodeToRemove);


/* AVCU_CDM_KeyTable_Init initialise SYSTEMUTIL_DLIST library */
SYSTEM_STATUS AVCU_CDM_KeyTable_Init(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_Init");

    if(SYSTEMUTIL_STATUS_OK != (call_status = SYSTEMUTIL_DLIST_Init()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Init failed, call_status (0x%X)", call_status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("SYSTEMUTIL_DLIST library initialised"));
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

/* AVCU_CDM_KeyTable_Term terminate SYSTEMUTIL_DLIST library */
SYSTEM_STATUS AVCU_CDM_KeyTable_Term(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_Term");

    if(SYSTEMUTIL_STATUS_OK != (call_status = SYSTEMUTIL_DLIST_Term()))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Term failed, call_status (0x%X)", call_status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("SYSTEMUTIL_DLIST library terminated"));
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}


/* AVCU_CDM_KeyTable_Create creates SYSTEMUTIL_DLIST for AVCU CDM Server Key Mapping Table */
SYSTEM_STATUS AVCU_CDM_KeyTable_Create(SYSTEMUTIL_DLIST_List_t *pKeyTableList)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_Create");

    if(SYSTEMUTIL_STATUS_OK != (call_status = SYSTEMUTIL_DLIST_Create(pKeyTableList,
                                                                    (SYSTEMUTIL_CTX_Context)AVCU_CDM_SVR_GetContext(),
                                                                    AVCU_CDM_MAX_KEY_ENTRIES)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed, call_status (0x%X)", call_status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("AVCU CDM KeyTable created successfully"));
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;

}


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
                                    AVCU_CDM_KeyTable_Entry **ppKeyTblEntry)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;
    SYSTEMUTIL_DLIST_ListNode_t node;
    AVCU_CDM_KeyTable_Entry *pKeyTblEntryToAdd = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_Add");

    /* 1. Search kid in KeyTable, and add it to the KeyTable.
     *    This will also set ref_cnt to 1, initialize VGC Handle
     *    to zero, and allocate memory for key RAW_DATA.
     */
    if(kid == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid parameter"));
    }
    /* Check if kid already exists in keytable */
    else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_Get(KeyTableList, kid, &pKeyTblEntryToAdd, NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_Get failed"));
    }
    else if(pKeyTblEntryToAdd != NULL)
    {
        /* kid already exists in key table, so just increment ref cnt */
        pKeyTblEntryToAdd->ref_cnt_num_decrypters++;

        status = AVCU_CDM_API_STATUS_OK;
    }
    /* Allocate memory for "KeyTable entry" in AVCU CDM memory pool */
    else if(NULL == (pKeyTblEntryToAdd = (AVCU_CDM_KeyTable_Entry *)AVCU_CDM_MEM_malloc(sizeof(AVCU_CDM_KeyTable_Entry))))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_MEM_malloc failed for KeyTbl entry"));
    }
    /* Allocate memory for "kid" value in AVCU CDM memory pool */
    else if(NULL == (pKeyTblEntryToAdd->kid.pData = (uint8_t *)AVCU_CDM_MEM_malloc(kid->size * sizeof(uint8_t))))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_MEM_malloc failed for kid pData"));
        AVCU_CDM_MEM_free((void *)pKeyTblEntryToAdd);
    }
    /* Allocate memory for dlist node */
    else if(SYSTEMUTIL_STATUS_OK != (call_status = SYSTEMUTIL_DLIST_NodeCreate(  &node,
                                                                            (SYSTEMUTIL_CTX_Context)AVCU_CDM_SVR_GetContext(),
                                                                            (void*)pKeyTblEntryToAdd)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed, call_status (0x%X)", call_status));
        /* Cleanup the memory if node creation failed */
        AVCU_CDM_MEM_free((void *)pKeyTblEntryToAdd->kid.pData);
        AVCU_CDM_MEM_free((void *)pKeyTblEntryToAdd);
    }
    else
    {
        /* Copy the received "kid" into KeyTable Entry */
        pKeyTblEntryToAdd->kid.size = kid->size;
        memcpy(pKeyTblEntryToAdd->kid.pData, kid->pData, kid->size);

        /* Initialize VGC handle to be invalid */
        pKeyTblEntryToAdd->vgc_drm_key_handle = VGC_DRM_INVALID_OBJECT_HANDLE;

        /* Used for determining the which is the oldest key, that can be Unset */
        pKeyTblEntryToAdd->timestamp_key_used = 0U;

        /* Set ref cnt to 1 */
        pKeyTblEntryToAdd->ref_cnt_num_decrypters = 1;

        /* Set key to 0 */
        pKeyTblEntryToAdd->key.pData = NULL;
        pKeyTblEntryToAdd->key.size = 0;

        /* Add node to the dlist at the end, when data in pKeyTblEntryToAdd is valid */
        if(SYSTEMUTIL_STATUS_OK != (call_status = SYSTEMUTIL_DLIST_Append(KeyTableList, node)))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed, call_status (0x%X)", call_status));
            /* Cleanup the memory if node append failed */
            (void) SYSTEMUTIL_DLIST_NodeDestroy(node);
            AVCU_CDM_MEM_free((void *)pKeyTblEntryToAdd->kid.pData);
            AVCU_CDM_MEM_free((void *)pKeyTblEntryToAdd);
        }
        else
        {
            /* New entry added successfully in key table */
            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    /* 2. Add/Update key in KeyTable entry.
     *    Do here as it is possible that kid already exists,
     *    and user just wants to update the key.
     */
    if((key != NULL) && (status == AVCU_CDM_API_STATUS_OK) )
    {
        /* Call update only if key is not NULL, as we don't want to
         * replace the key with NULL key as some other decrypter might be using it
         */
        if(AVCU_CDM_API_STATUS_OK != (status = AVCU_CDM_KeyTable_UpdateKey_AtEntry(pKeyTblEntryToAdd, key)) )
        {
            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_UpdateKey_AtEntry failed"));

            /* Cleanup the memory */
            (void) SYSTEMUTIL_DLIST_Remove(KeyTableList, node);
            (void) SYSTEMUTIL_DLIST_NodeDestroy(node);
            AVCU_CDM_MEM_free((void *)pKeyTblEntryToAdd->kid.pData);
            AVCU_CDM_MEM_free((void *)pKeyTblEntryToAdd);
        }
    }

    /* Return key table entry where kid was found/new kid has been added */
    if(ppKeyTblEntry)
    {
        if(status == AVCU_CDM_API_STATUS_OK)
        {
            *ppKeyTblEntry = pKeyTblEntryToAdd;
        }
        else
        {
            *ppKeyTblEntry = NULL;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}


/* AVCU_CDM_KeyTable_UpdateKey updates the "key" in (kid, key) mapping table.
 *
 * KeyTableList: KeyTable
 * kid         : is the primary key for the table (on which this list can be searched for)
 * key         : key to be updated
 */
SYSTEM_STATUS AVCU_CDM_KeyTable_UpdateKey(  SYSTEMUTIL_DLIST_List_t KeyTableList,
                                            const ACVU_CDM_RAW_DATA *kid,
                                            const ACVU_CDM_RAW_DATA *key)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_KeyTable_Entry *pKeyTblEntryToUpdate = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_UpdateKey");

    if( (kid == NULL) || (key == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_Get(KeyTableList, kid, &pKeyTblEntryToUpdate, NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("KeyTable_Get failed"));
    }
    else if(pKeyTblEntryToUpdate == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("pKeyTblEntryToUpdate is NULL (kid not found in KeyTbl)"));
    }
    else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_UpdateKey_AtEntry(pKeyTblEntryToUpdate, key) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_UpdateKey_AtEntry failed"));
    }
    else
    {
        /* key update done successfully */
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}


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
                                       uint32_t *p_vgc_drm_key_handle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_KeyTable_Entry *pKeyTblEntryToRemove = NULL;
    SYSTEMUTIL_DLIST_ListNode_t dlistNodeToRemove = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_Remove");

    if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_Get(KeyTableList, kid, &pKeyTblEntryToRemove, &dlistNodeToRemove) ) /* find kid */
    {
        AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_Get failed"));
    }
    else if(NULL == pKeyTblEntryToRemove)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("KID not found in keytbl"));
    }
    else if(pKeyTblEntryToRemove->ref_cnt_num_decrypters == 1)
    {
        /* Store VGC handle before deleting key table entry */
        if(p_vgc_drm_key_handle != NULL)
        {
            *p_vgc_drm_key_handle = pKeyTblEntryToRemove->vgc_drm_key_handle;
        }

        /* Delete entry as we are the only decrypter using it */
        if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_DeleteEntry(KeyTableList, pKeyTblEntryToRemove, dlistNodeToRemove))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_DeleteEntry failed"));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("kid removed from KeyTbl: ", kid->pData, kid->size);
            status = AVCU_CDM_API_STATUS_OK;
        }
    }
    else if(pKeyTblEntryToRemove->ref_cnt_num_decrypters > 1)
    {
        /* just decrease ref cnt, but don't delete as some other decrypter is using it */
        AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("kid ref_cnt decr in KeyTbl: ", kid->pData, kid->size);
        pKeyTblEntryToRemove->ref_cnt_num_decrypters--;

        /* Return VGC_DRM_INVALID_OBJECT_HANDLE as we are not actually deleting kid from key table */
        if(p_vgc_drm_key_handle != NULL)
        {
            *p_vgc_drm_key_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
        }

        status = AVCU_CDM_API_STATUS_OK;
    }
    else
    {
        /* Cannot come here normally */
        AVCU_CDM_DIAG_LOG_ERROR(("KID found but ref_cnt is 0"));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}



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
                                    SYSTEMUTIL_DLIST_ListNode_t *p_node)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_Get");

    if((NULL == kid) || (NULL == ppKeyTblEntryToGet))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid parameter"));
    }
    else if(NULL == (node = SYSTEMUTIL_DLIST_Find(KeyTableList, (void *)kid, AVCU_CDM_KeyTable_CompareKid)))
    {
        /* kid not found */
        AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("kid not found in KeyTbl: ", kid->pData, kid->size);

        /* Don't print error message as kid not found is also valid case now */
        status = AVCU_CDM_API_STATUS_OK;
    }
    else if(NULL == (*ppKeyTblEntryToGet = (AVCU_CDM_KeyTable_Entry *) SYSTEMUTIL_DLIST_NodeGet(node)))
    {
        /* Error: Some problem with Dlist */
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
    }
    else
    {
        /* kid found and table entry is valid */
        status = AVCU_CDM_API_STATUS_OK;
    }

    if(status == AVCU_CDM_API_STATUS_OK)
    {
        /* if caller wants to access node */
        if(p_node != NULL)
        {
            *p_node = node;
        }
    }

    return status;
}


/* Find the key entry which has been least recently used for decryption */
SYSTEM_STATUS AVCU_CDM_KeyTable_FindLruEntry(SYSTEMUTIL_DLIST_List_t KeyTableList, AVCU_CDM_KeyTable_Entry **pp_lru_entry)
{
    SYSTEM_STATUS               status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t node;
    AVCU_CDM_KeyTable_Entry     *cur_entry = NULL;
    AVCU_CDM_KeyTable_Entry     *lru_entry = NULL;
    uint32_t                    num_set_keys_compared = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_FindLruEntry");

    if(pp_lru_entry == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid parameter"));
    }
    else
    {
        node = SYSTEMUTIL_DLIST_First(KeyTableList);

        while(node != NULL)
        {
            cur_entry = (AVCU_CDM_KeyTable_Entry *)SYSTEMUTIL_DLIST_NodeGet(node);

            if(cur_entry->vgc_drm_key_handle != VGC_DRM_INVALID_OBJECT_HANDLE)
            {
                if( (lru_entry == NULL) || AVCU_CDM_T1_IS_BEFORE_T2(cur_entry->timestamp_key_used, lru_entry->timestamp_key_used) )
                {
                    lru_entry = cur_entry;

                    /* We can stop once we have compared all the set keys */
                    if(num_set_keys_compared < (VGC_DRM_HARDENING_MAX_CLEAR_KEYS - 1) )
                    {
                        num_set_keys_compared++;
                    }
                    else
                    {
                        /* We have compared all the set keys, so exit */
                        break;
                    }
                }
            }
            node = SYSTEMUTIL_DLIST_Next(KeyTableList, node);
        }

        if(lru_entry != NULL)
        {
            /* found a lru entry */
            AVCU_CDM_DIAG_LOG_INFO(("KEYTBL: LRU key to remove: VH: 0x%x, Time: 0x%x", lru_entry->vgc_drm_key_handle, lru_entry->timestamp_key_used));

            status = AVCU_CDM_API_STATUS_OK;
        }

        *pp_lru_entry = lru_entry;
    }

    return status;
}

/* AVCU_CDM_KeyTable_UpdateVgcDrmKeyHandle updates vgc_drm_key_handle for the key table entry */
SYSTEM_STATUS AVCU_CDM_KeyTable_UpdateVgcDrmKeyHandle(AVCU_CDM_KeyTable_Entry *entry, uint32_t vgc_drm_key_handle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_UpdateEntry");

    if(NULL == entry)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid parameter"));
    }
    else
    {
        entry->vgc_drm_key_handle = vgc_drm_key_handle;
        status = AVCU_CDM_API_STATUS_OK;
    }

    return status;
}


/* AVCU_CDM_KeyTable_Destroy deallocates the memory of kid, KEY, destroys all the nodes, destroy the key mapping table */
SYSTEM_STATUS AVCU_CDM_KeyTable_Destroy(SYSTEMUTIL_DLIST_List_t KeyTableList)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS call_status;

    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_First(KeyTableList);
    AVCU_CDM_KeyTable_Entry *entry;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_Destroy");

    while(NULL != node)
    {
        entry = (AVCU_CDM_KeyTable_Entry *)SYSTEMUTIL_DLIST_NodeGet(node);

        entry->kid.size = 0U;
        entry->key.size = 0U;

        /* kid cannot be null if an entry exists in the key mapping table */
        AVCU_CDM_MEM_free((void *)entry->kid.pData);

        /* key can be null */
        if(entry->key.pData)
        {
            AVCU_CDM_MEM_free((void *)entry->key.pData);
        }

        AVCU_CDM_MEM_free((void *)entry);

        node = SYSTEMUTIL_DLIST_Next(KeyTableList, node);
    }

    if(SYSTEMUTIL_STATUS_OK != (call_status = SYSTEMUTIL_DLIST_Destroy(KeyTableList)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed, call_status (0x%X)", call_status));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("KeyTable destroyed successfully"));

        status = AVCU_CDM_API_STATUS_OK;
    }

    return status;
}

/* AVCU_CDM_KeyTable_CompareKid()
 *
 *  data : Entry in key table that needs to be worked upon, having type "AVCU_CDM_KeyTable_Entry *"
 *  p_kid: The "kid" we are looking for, having type "ACVU_CDM_RAW_DATA *"
 *
 *  returns 0 if "kid" is found in the key table
 */
static int32_t AVCU_CDM_KeyTable_CompareKid(const void *data, const void *p_kid)
{
    AVCU_CDM_KeyTable_Entry *entry = (AVCU_CDM_KeyTable_Entry *)data;
    ACVU_CDM_RAW_DATA *kid = (ACVU_CDM_RAW_DATA *)p_kid;
    int32_t found = -1; /* not found */

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_CompareKid");
    if((kid == NULL) || (entry == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid Param"));
    }
    else if((kid->pData==NULL) || (entry->kid.pData==NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("null values for kids"));
    }
    else if(kid->size != entry->kid.size)
    {
        AVCU_CDM_DIAG_LOG_INFO(("Size is not equal kid->size=%d,entry->kid.size=%d ",kid->size, entry->kid.size));
    }
    else if(memcmp(kid->pData, entry->kid.pData, kid->size) == 0U)
    {
       found = 0; /* found */
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(found);
    return found;
}


/* AVCU_CDM_KeyTable_UpdateKey_AtEntry updates the "key" in (kid, key) mapping table.
 *
 * pKeyTblEntryToUpdate: Node of KeyTable (non-null)
 * key                 : key to be updated (non-null)
 *
 * Note: Caller to ensure that the parameters are non-null
 */
static SYSTEM_STATUS AVCU_CDM_KeyTable_UpdateKey_AtEntry(
                                            AVCU_CDM_KeyTable_Entry *pKeyTblEntryToUpdate,
                                            const ACVU_CDM_RAW_DATA *key)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint8_t *pu8Key = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_UpdateKey");

#ifdef AVCU_CDM_DISABLE_KEY_UPDATE
    if(pKeyTblEntryToUpdate->key.pData != NULL)
    {
        /* When key update is not supported */

        /* Key update is disabled for now. We can remove this check if key update
         * needs to be allowed.
         *
         * Still return OK here to keep behaviour same as previous versions.
         */
        AVCU_CDM_DIAG_LOG_WARN(("Cannot update key as key already exist"));
        status = AVCU_CDM_API_STATUS_OK;
    }
    else if( NULL == (pu8Key = (uint8_t *) AVCU_CDM_MEM_malloc(key->size * sizeof(uint8_t))) )
    {
        /* Error: Unable to allocate memory */
        AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate mem for key"));
    }
    else
    {
        /* Copy the received "key" into KeyTable Entry */
        memcpy(pu8Key, key->pData, key->size);
        pKeyTblEntryToUpdate->key.pData = pu8Key;
        pKeyTblEntryToUpdate->key.size = key->size;

        status = AVCU_CDM_API_STATUS_OK;
    }
#else
    /* Allocate memory for new key before freeing up old key as we don't want to
     * end up in a situation where we have freed old key, but we cannot allocate
     * memory for new key
     */
    if( NULL == (pu8Key = (uint8_t *) AVCU_CDM_MEM_malloc(key->size * sizeof(uint8_t))) )
    {
        /* Error: Unable to allocate memory */
        AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate mem for key"));
    }
    else
    {
        if(pKeyTblEntryToUpdate->key.pData != NULL)
        {
            /* Free up old key */
            AVCU_CDM_MEM_free((void *)pKeyTblEntryToUpdate->key.pData);
        }

        /* Copy the received "key" into KeyTable Entry */
        memcpy(pu8Key, key->pData, key->size);
        pKeyTblEntryToUpdate->key.pData = pu8Key;
        pKeyTblEntryToUpdate->key.size = key->size;

        status = AVCU_CDM_API_STATUS_OK;
    }
#endif

    return status;
}


/* AVCU_CDM_KeyTable_DeleteEntry deletes a row from the table */
static SYSTEM_STATUS AVCU_CDM_KeyTable_DeleteEntry(SYSTEMUTIL_DLIST_List_t      KeyTableList,
                                                    AVCU_CDM_KeyTable_Entry     *pKeyTblEntryToDelete,
                                                    SYSTEMUTIL_DLIST_ListNode_t dlistNodeToRemove)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS call_status;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_KeyTable_DeleteEntry");

    /* remove node from list */
    if(SYSTEMUTIL_STATUS_OK != (call_status = SYSTEMUTIL_DLIST_Remove(KeyTableList, dlistNodeToRemove)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed, call_status (0x%X)", call_status));
        status = AVCU_CDM_API_STATUS_ERROR;
    }

    /* free node */
    if(SYSTEMUTIL_STATUS_OK != (call_status = SYSTEMUTIL_DLIST_NodeDestroy(dlistNodeToRemove)))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed, call_status (0x%X)", call_status));
        status = AVCU_CDM_API_STATUS_ERROR;
    }

    /* free "kid" */
    pKeyTblEntryToDelete->kid.size = 0U;
    AVCU_CDM_MEM_free((void *)pKeyTblEntryToDelete->kid.pData);

    /* free "key" */
    pKeyTblEntryToDelete->key.size = 0U;
    if(pKeyTblEntryToDelete->key.pData)
    {
        AVCU_CDM_MEM_free((void *)pKeyTblEntryToDelete->key.pData);
    }

    /* free pKeyTblEntryToDelete */
    AVCU_CDM_MEM_free((void *)pKeyTblEntryToDelete);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}


#ifdef AVCU_CDM_DBG_KEY_TABLE
/* Print the key table */
SYSTEM_STATUS AVCU_CDM_KeyTable_PrintKeyTable_X(SYSTEMUTIL_DLIST_List_t KeyTableList, const char *called_from)
{
    SYSTEM_STATUS               status = AVCU_CDM_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t node;
    AVCU_CDM_KeyTable_Entry     *cur_entry = NULL;
    uint32_t                    idx = 1;
    char                        *p_out_keytext = NULL;
    char                        *p_out_kidtext = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_KeyTable_PrintKeyTable");

    AVCU_CDM_DIAG_LOG_INFO(("KEYTBL: called_from: %s", called_from));

    if(KeyTableList == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        AVCU_CDM_DIAG_LOG_WARN(("Cannot print empty list"));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        node = SYSTEMUTIL_DLIST_First(KeyTableList);

        if(node == NULL)
        {
            AVCU_CDM_DIAG_LOG_INFO(("KEYTBL: is empty"));
        }
        else
        {
            while(node != NULL)
            {
                cur_entry = (AVCU_CDM_KeyTable_Entry *)SYSTEMUTIL_DLIST_NodeGet(node);

                if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_Cvt_Bin2Hex(&p_out_keytext, cur_entry->key.pData, cur_entry->key.size) )
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_MEM_malloc failed for p_out_keytext"));
                    status = AVCU_CDM_API_STATUS_ERROR;
                    break;
                }

                if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_Cvt_Bin2Hex(&p_out_kidtext, cur_entry->kid.pData, cur_entry->kid.size) )
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_MEM_malloc failed for p_out_kidtext"));
                    status = AVCU_CDM_API_STATUS_ERROR;
                    AVCU_CDM_MEM_free(p_out_keytext);
                    break;
                }

                AVCU_CDM_DIAG_LOG_INFO(("KEYTBL: Entry %2u: Kid[%p, %u]: %s; Key:[%p, %u]: %s; VH: 0x%x; Time: 0x%x; RefCnt: %d",
                    idx, cur_entry->kid.pData, cur_entry->kid.size, p_out_kidtext,
                    cur_entry->key.pData, cur_entry->key.size, p_out_keytext,
                    cur_entry->vgc_drm_key_handle, cur_entry->timestamp_key_used,
                    cur_entry->ref_cnt_num_decrypters));

                AVCU_CDM_MEM_free(p_out_kidtext);
                AVCU_CDM_MEM_free(p_out_keytext);

                idx++;
                node = SYSTEMUTIL_DLIST_Next(KeyTableList, node);
            }
        }
    }

    return status;
}


#endif /* #ifdef AVCU_CDM_DBG_KEY_TABLE */

