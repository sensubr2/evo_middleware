/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MH Core
*  Task/Module Name    :  Transport stream data base
*  File Name           :  ts_db.c
*  Author              :  Baskar.A
*  Originated          :  10/03/12
*
*  Description         :  To locate DB index for a particular TS Reference
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>

/*General  Include */
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "dbconfig.h"
#include "ts_db.h"
#include "apixdbg.h"
#include "coredbg.h"

#undef TS_DB_DBG
#define TS_DB_DBG(X) /*CORE_DBG(X)*/

typedef enum
{
    /* 0 */ TS_DB_MOVE_DIRECTION_DOWN,
    /* 1 */ TS_DB_MOVE_DIRECTION_UP
} TS_DB_MOVE_DIRECTION;

static USHORT   TsDbGetTsDbIndex(TS_DB *self, const TS_REF *ts_ref);
static USHORT   TsDbFillItem(TS_DB *self, const TS_REF *ts_ref, USHORT db_idx);
static USHORT   TsDbClearItem(TS_DB *self, const TS_REF *ts_ref, USHORT db_idx);
static STATUS   TsDbMoveItems(TS_DB *self, USHORT db_idx, TS_DB_MOVE_DIRECTION direction);
static STATUS   TsDbLocateItemSlot(TS_DB *self, const TS_REF *ts_ref, USHORT *slot_idx);

static USHORT TsDbGetTsDbIndex(TS_DB *self, const TS_REF *ts_ref)
{
    TS_DB_FREE_SLOT *ts_db_free_slot = NULL;
    USHORT ts_db_idx = TS_DB_INVALID_TS_INDEX;
    ULONG  num_bytes = 0;

    if (NULL != self->head)
    {
        ts_db_free_slot = self->head;
        self->head = self->head->next;
        if (ts_db_free_slot > &(self->list[0]))
        {
            num_bytes = (ULONG)(ts_db_free_slot) - (ULONG)(&(self->list[0]));
        }
        else
        {
            num_bytes = (ULONG)(&(self->list[0])) - (ULONG)(ts_db_free_slot);
        }

        ts_db_idx = num_bytes /sizeof (TS_DB_FREE_SLOT);

        /*Condition for all slots being used though this should not happen*/
        if (self->head == self->tail->next)
        {
            /* This should not happen since total number of expected TS is just half the allocated free indexes */
            self->tail = NULL;
            TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbGetTsDbIndex",
                "SUSPICIOUS !!! there is no free node in ts slot idx"));
        }
    }

    return ts_db_idx;
}

static USHORT TsDbFillItem(TS_DB *self, const TS_REF *ts_ref, USHORT slot_idx)
{
    self->ts_data[slot_idx].db_idx = TsDbGetTsDbIndex(self, ts_ref);
    self->ts_data[slot_idx].ts_ref.nw_id = ts_ref->nw_id;
    self->ts_data[slot_idx].ts_ref.ts_id = ts_ref->ts_id;

    return self->ts_data[slot_idx].db_idx;
}

static USHORT TsDbClearItem(TS_DB *self, const TS_REF *ts_ref, USHORT slot_idx)
{
    USHORT db_idx = self->ts_data[slot_idx].db_idx;

    self->ts_data[slot_idx].db_idx = TS_DB_INVALID_TS_INDEX;
    self->ts_data[slot_idx].ts_ref.nw_id = 0;
    self->ts_data[slot_idx].ts_ref.ts_id = 0;

    return db_idx;
}

static STATUS TsDbMoveItems(TS_DB *self, USHORT slot_idx, TS_DB_MOVE_DIRECTION direction)
{
    STATUS status = TS_DB_STATUS_OK;

    if (direction == TS_DB_MOVE_DIRECTION_UP)
    {
        memmove((void *)(&(self->ts_data[slot_idx])),
                (void *)(&(self->ts_data[slot_idx + 1])),
                ((self->ts_cnt - slot_idx) * sizeof(self->ts_data[0])));

    }
    else
    {
        if (self->ts_cnt < self->ts_cnt_max)  /* To ensure there is a place to move */
        {
            memmove(&(self->ts_data[slot_idx + 1]),
                    &(self->ts_data[slot_idx]),
                    ((self->ts_cnt - slot_idx) * sizeof(self->ts_data[0])));
        }
        else
        {
            status = TS_DB_STATUS_SLOT_NOT_AVAIL;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TsDbLocateItemSlot
 *  Description   : Locates a TS DB item slot
 *  Parameters    : TS_DB *self
 *                      - Self pointer to the TS database
 *                  TS_REF *ts_ref
 *                      - Transport stream reference
 *                  USHORT *db_idx
 *                      - Database index corresponding the transport reference
 *  Returns       : STATUS
 *                      TS_DB_STATUS_OK - successfully added
 *                      TS_DB_STATUS_NOT_AVAIL - Item is not in list
 *
 ******************************************************************************/
static STATUS TsDbLocateItemSlot(TS_DB *self, const TS_REF *ts_ref, USHORT *slot_idx)
{
    SHORT    low = 0;
    SHORT    high = 0;
    USHORT   mid = 0;
    ULONG   key = 0;
    STATUS  status = TS_DB_STATUS_NOT_OK;

    key = TS_DB_TS_REF_TO_KEY((*ts_ref));
    if(self->ts_cnt <= self->ts_cnt_max)
    {
        high = (LONG)self->ts_cnt - 1;

        while(low <= high)
        {
            mid = (low + high)/2;

            if(key == TS_DB_TS_REF_TO_KEY(self->ts_data[mid].ts_ref))
            {
                status = TS_DB_STATUS_OK;
                *slot_idx = mid;
                break;
            }
            else if(key == TS_DB_TS_REF_TO_KEY(self->ts_data[high].ts_ref))
            {
                status = TS_DB_STATUS_OK;
                *slot_idx = (USHORT)high;
                break;
            }

            if(mid == low)
            {
                if((key > TS_DB_TS_REF_TO_KEY(self->ts_data[low].ts_ref)) && (key < TS_DB_TS_REF_TO_KEY(self->ts_data[high].ts_ref)))
                {
                    *slot_idx = (USHORT)(low + 1);
                    break;
                }
                else if ((key > TS_DB_TS_REF_TO_KEY(self->ts_data[low].ts_ref)) && (key > TS_DB_TS_REF_TO_KEY(self->ts_data[high].ts_ref)))
                {
                    *slot_idx = (USHORT)(high + 1);
                    break;
                }
                else if (key < TS_DB_TS_REF_TO_KEY(self->ts_data[low].ts_ref))
                {
                    *slot_idx = (USHORT)low;
                    break;
                }
            }
            else if (mid == high)
            {
                if(key < TS_DB_TS_REF_TO_KEY(self->ts_data[high].ts_ref))
                {
                    *slot_idx = (USHORT)high;
                    break;
                }
                else if(key > TS_DB_TS_REF_TO_KEY(self->ts_data[high].ts_ref))
                {
                    *slot_idx = (USHORT)(high + 1);
                    break;
                }
            }

            if(key < TS_DB_TS_REF_TO_KEY(self->ts_data[mid].ts_ref))
            {
                high = mid - 1;
            }
            else if(key > TS_DB_TS_REF_TO_KEY(self->ts_data[mid].ts_ref))
            {
                low = mid + 1;
            }
        }

        TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbLocateItemSlot",
            "TS entry is located ts <%d %d> slot_idx %d",
            ts_ref->ts_id, ts_ref->nw_id, *slot_idx));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TsDbInit
 *  Description   : Initializes TS_DB database
 *  Parameters    : TS_DB *self
 *                      - Self pointer to the TS database
 *  Returns       : void
 *
 ******************************************************************************/
void TsDbInit(TS_DB *self)
{
    USHORT  cnt = 0;

    TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbInit",
                            "list_cnt %d", self->list_cnt));
    self->ts_cnt = 0;
    memset(&(self->list[0]), 0x00, (sizeof (TS_DB_FREE_SLOT) * self->list_cnt));
    for (cnt = 0; cnt < self->list_cnt; cnt++)
    {
        if ((cnt + 1) < self->list_cnt)
        {
            self->list[cnt].next = &(self->list[cnt + 1]);
        }
        else
        {
            self->list[cnt].next = NULL;
        }
    }

    self->head = &(self->list[0]);
    self->tail = &(self->list[self->list_cnt - 1]);
}

/*******************************************************************************
 *
 *  Function Name : TsDbRegisterCallback
 *  Description   : Registers callback for TS Database
 *  Parameters    : TS_DB *self
 *                      - Self pointer to the TS database
 *                  TsDbChangedCb cb
 *                      - Function pointer to the callback
 *  Returns       : STATUS
 *                      TS_DB_STATUS_OK - successfully added
 *                      TS_DB_STATUS_SLOT_NOT_AVAIL - number of slots exceeded
 *
 ******************************************************************************/
STATUS TsDbRegisterCallback(TS_DB *self, TsDbChangedCb cb)
{
    STATUS  status = TS_DB_STATUS_SLOT_NOT_AVAIL;

    if (self->cb_cnt_regd < self->cb_cnt_max)
    {
        self->cb_list[self->cb_cnt_regd++] = cb;
        status = TS_DB_STATUS_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TsDbAddItem
 *  Description   : Adds a TS DB item
 *  Parameters    : TS_DB *self
 *                      - Self pointer to the TS database
 *                  TS_REF *ts_ref
 *                      - Transport stream reference
 *                  USHORT *db_idx
 *                      - Database index corresponding the transport reference
 *                          which was added
 *  Returns       : STATUS
 *                      TS_DB_STATUS_OK - successfully added
 *                      TS_DB_STATUS_ALRDY_AVAIL - Item already is in list
 *                      TS_DB_STATUS_SLOT_NOT_AVAIL - number of slots exceeded
 *
 ******************************************************************************/
STATUS TsDbAddItem(TS_DB *self, const TS_REF *ts_ref, USHORT *db_idx)
{
    STATUS  status = TS_DB_STATUS_OK;
    USHORT  slot_idx = TS_DB_INVALID_TS_INDEX;

    if (self->ts_cnt > 0)
    {
        status = TsDbLocateItemSlot(self, ts_ref, &slot_idx);
        if (TS_DB_STATUS_OK == status)
        {
            *db_idx = self->ts_data[slot_idx].db_idx;
            status = TS_DB_STATUS_ALRDY_AVAIL;
            TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbAddItem",
                "TS entry is already available ts <%d %d>, db_idx %d",
                ts_ref->ts_id, ts_ref->nw_id, *db_idx));
        }
        else if(self->ts_cnt < self->ts_cnt_max)
        {
            status = TsDbMoveItems(self, slot_idx, TS_DB_MOVE_DIRECTION_DOWN);
            if (TS_DB_STATUS_OK == status)
            {
                self->ts_cnt++;
                *db_idx = TsDbFillItem(self, ts_ref, slot_idx);
                TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbAddItem",
                    "TS entry is added ts <%d %d>, db_idx %d",
                    ts_ref->ts_id, ts_ref->nw_id, *db_idx));
            }
            else
            {
                *db_idx = TS_DB_INVALID_TS_INDEX;
                status = TS_DB_STATUS_SLOT_NOT_AVAIL;
                TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbAddItem",
                    "SUSPICIOUS !!! TS_DB_STATUS_SLOT_NOT_AVAIL"));
            }
        }
        else
        {
            *db_idx = TS_DB_INVALID_TS_INDEX;
            status = TS_DB_STATUS_SLOT_NOT_AVAIL;
            TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbAddItem",
                "SUSPICIOUS !!! TS_DB_STATUS_SLOT_NOT_AVAIL"));
        }
    }
    else if (0 == self->ts_cnt)
    {
        slot_idx = 0;
        self->ts_cnt++;
        *db_idx = TsDbFillItem(self, ts_ref, slot_idx);
        TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbAddItem",
            "First TS entry is added ts <%d %d>, db_idx %d",
            ts_ref->ts_id, ts_ref->nw_id, *db_idx));
    }
    else
    {
        status = TS_DB_STATUS_SLOT_NOT_AVAIL;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TsDbRemoveItem
 *  Description   : Removes a TS DB item
 *  Parameters    : TS_DB *self
 *                      - Self pointer to the TS database
 *                  TS_REF *ts_ref
 *                      - Transport stream reference
 *                  USHORT *db_idx
 *                      - Database index corresponding the transport reference
 *                          which was removed
 *  Returns       : STATUS
 *                      TS_DB_STATUS_OK - successfully added
 *                      TS_DB_STATUS_NOT_AVAIL - Item is not in list
 *
 ******************************************************************************/
STATUS TsDbRemoveItem(TS_DB *self, const TS_REF *ts_ref, USHORT *db_idx)
{
    STATUS  status = TS_DB_STATUS_OK;
    USHORT  slot_idx = TS_DB_INVALID_TS_INDEX;

    status = TsDbLocateItemSlot(self, ts_ref, &slot_idx);
    if (TS_DB_STATUS_OK == status)
    {
        *db_idx = TsDbClearItem(self, ts_ref, slot_idx);
        /*TS COunt should be decremented before moving the number of items*/
        self->ts_cnt--;
        (void)TsDbMoveItems(self, slot_idx, TS_DB_MOVE_DIRECTION_UP);

        /* Free slot list should be allowed to grow once reaching the end of the free slot list */
        if(*db_idx != TS_DB_INVALID_TS_INDEX)
        {
            self->tail->next = &(self->list[(*db_idx)]);
            self->tail = self->tail->next;
            self->tail->next = NULL;

            TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbRemoveItem",
                            "TS entry is removed ts <%d %d>, db_idx %d",
                            ts_ref->ts_id, ts_ref->nw_id, *db_idx));
        }
        else
        {
            TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbRemoveItem",
                "TS entry doesn't exist ts <%d %d>, db_idx %d",
                ts_ref->ts_id, ts_ref->nw_id, *db_idx));
        }
    }
    else
    {
        *db_idx = TS_DB_INVALID_TS_INDEX;
        status = TS_DB_STATUS_NOT_AVAIL;
        TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbRemoveItem",
            "SUSPICIOUS !!! TS entry is not found ts <%d %d>",
            ts_ref->ts_id, ts_ref->nw_id));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TsDbLocateItem
 *  Description   : Locates a TS DB item
 *  Parameters    : TS_DB *self
 *                      - Self pointer to the TS database
 *                  TS_REF *ts_ref
 *                      - Transport stream reference
 *                  USHORT *db_idx
 *                      - Database index corresponding the transport reference
 *  Returns       : STATUS
 *                      TS_DB_STATUS_OK - successfully added
 *                      TS_DB_STATUS_NOT_AVAIL - Item is not in list
 *
 ******************************************************************************/
STATUS TsDbLocateItem (TS_DB *self, const TS_REF *ts_ref, USHORT *db_idx)
{
    STATUS  status = TS_DB_STATUS_OK;
    USHORT  slot_idx = TS_DB_INVALID_TS_INDEX;

    status = TsDbLocateItemSlot(self, ts_ref, &slot_idx);
    if (TS_DB_STATUS_OK == status)
    {
        *db_idx = self->ts_data[slot_idx].db_idx;
        TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbLocateItem",
            "TS entry is located ts <%d %d> db_idx %d",
            ts_ref->ts_id, ts_ref->nw_id, *db_idx));
    }
    else
    {
        *db_idx = TS_DB_INVALID_TS_INDEX;
        status = TS_DB_STATUS_NOT_AVAIL;
        TS_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsDbLocateItem",
            "TS entry is not located ts <%d %d> db_idx %d",
            ts_ref->ts_id, ts_ref->nw_id, *db_idx));
    }

    return status;
}

#if 0   /* CORE Future use, when there is a need for unified TS DB for more than one feature, this shall be used */
static STATUS TsDbBuild(TRANSPORT_REF *transport_ref, USHORT num_transport_ref)
{
    STATUS  status = OK;
    ULONG   key = 0;
    TS_REF  ts_ref = {0};
    USHORT  cnt = 0;

    for (cnt = 0; ((cnt < num_transport_ref) && (OK == status)); cnt++)
    {
        TsDbAddItem(f_ts_db, &ts_ref);
    }

    return status;
}

STATUS TsDbUpdate(TABLE_TYPE type)
{
    STATUS          status = NOT_OK;
    UBYTE           delivery_tag = SATELLITE_DELIVERY_TAG;
    USHORT          num_transport_ref = 0;
    USHORT          cnt = 0;
    TAG             MemTag = NULL;
    TRANSPORT_REF   transport_ref[NUM_OF_SDT_SUB_TABLES];

    status = NumberOfTransportReferences(&num_transport_ref, type);

    if(status == OK)
    {
        if (num_transport_ref > NUM_OF_SDT_SUB_TABLES)
        {
            num_transport_ref = NUM_OF_SDT_SUB_TABLES;
        }

        status = GetTransportReferences(table, transport_ref, num_transport_ref);
        if (OK == status)
        {
            TsDbBuild(transport_ref, num_transport_ref);
        }
    }
    else if(status == DB_TABLE_TIMEOUT)
    {
        /* Post self event and retry after some time */
    }

    return status;
}
#endif  /* #if 0 */

