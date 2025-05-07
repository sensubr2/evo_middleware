/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Database Manager
*  File Name           :    bat_st.c
*  Author              :    Ian Moore
*  Originated          :    03-03-2004
*
*  Description         :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:26  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>


/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "database.h"
#include "dvb.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "bat_st.h"
#include "ca_core.h"
#include "enqutils.h"
#include "freelist.h"
#include "bat_tb.h"
#include "dbman.h"
#include "coredbg.h"

#define MB5_DIGEST_LENGTH           (16)
#define BAT_SECTION_HEADER_LENGTH   (10)

#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
static void GlobalSubTableSectionAcquiredBAT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
#endif

static void SubTableSectionAcquiredBAT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
void FreeSectionsBAT(SUB_TABLE_BAT *self);
void FreeOldBATSections(SUB_TABLE *self);
void FreeIncomingBATSections(SUB_TABLE *self);
static BOOLEAN CompareBATSignature(UBYTE* ts_loop, USHORT ts_loop_length, UBYTE* bat_signature);
static void CheckBATSubtableValidity(SUB_TABLE *self);
static BOOLEAN CheckBATSectionValidity(SECTION *section);

extern BOOLEAN signed_bat_feature_support;
extern BAT_PASSPHRASE mw_bat_passphrase[MAX_NUM_BAT_PASSPHRASES];

extern void Md5Init (void* contextPtr);
extern void Md5Update (void* contextPtr, UBYTE* inBufPtr, LONG inLen, ULONG offset);
extern void Md5Final (UBYTE* digestPtr, void * contextPtr);

const SUB_TABLE_CLASS_BAT sub_table_class_bat =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParams,
    SubTableSectionAcquiredBAT,
    SubTableStatus,
    FreeSectionsBAT,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionCommon,
    GetXconnectionCommon,
    GetNextSubTable
};

#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
/*******************************************************************************
 *
 *  Function Name : GlobalSubTableSectionAcquiredBAT
 *  Description   : This function is called when BAT sections are collected via
 *                  open filter and based on number of BATs to be collected new subtables are obtained
 *                  and BAT sections are added into it.
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void GlobalSubTableSectionAcquiredBAT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table = NULL;
    TID_EXTENSIONS tid_extensions;
    USHORT bouquet_id = (((*((UBYTE *)(section + 1) + TABLE_ID_EXTENSION_1_OFFSET + 1)) + ((*((UBYTE *)(section + 1) + (TABLE_ID_EXTENSION_1_OFFSET))) * 256)));

    tid_extensions.table_id_extension_1 = bouquet_id;
    tid_extensions.sub_table_id_mask = EXTENSIONS_1;
    sub_table = GetSubTable(self->parent, &tid_extensions, xconnection);

    if (NULL == sub_table)
    {
        /* SSU BAT collection case is not considered here */
        if((((TABLE_BAT *)self->parent)->no_of_subtables_requested < CORE_CONFIG_MAX_NUM_OF_BAT_TO_ACQUIRE) && (sub_table = (*free_bat_sub_tables.Pop)(&free_bat_sub_tables)) != NULL)
        {
        	((TABLE_BAT *)self->parent)->no_of_subtables_requested++;

            /* In case of multi BAT acquisition, store the current_bouquet_id only from the first BAT acquired. */
            if (DBM_GetBouquetId() == 0)
            {
                DBM_SetBouquetId(bouquet_id);
            }

            (*sub_table->class->SetExtensions)(sub_table, &tid_extensions);
            AddSubTable(self->parent, sub_table);
            SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GlobalSubTableSectionAcquiredBAT","Pop new subtable. bouquet_id(%u) DBMBouqID(%u) num_subt_requested(%d) num_bat_2_acquire(%x)",
                    bouquet_id,
                    DBM_GetBouquetId(),
                    ((TABLE_BAT *)self->parent)->no_of_subtables_requested,
                    CORE_CONFIG_MAX_NUM_OF_BAT_TO_ACQUIRE));
        }
    }

    if (NULL != sub_table)
    {
        SubTableSectionAcquiredBAT(sub_table, new_version, section, xconnection);
    }
    else
    {
        (void)FreeSectionBuffer(section);
    }
}

/*******************************************************************************
 *
 *  Function Name : IsAllBATAcquired
 *  Description   : Validates the total number of BAT's to be acquired via open filter.
 *                  Return TRUE if configured number of BATs are collected via open filter.
 *
 *  Parameters    : TABLE *self
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN IsAllBATAcquired(TABLE *self)
{
    return (((TABLE_BAT *)self)->no_of_bat_acquired == CORE_CONFIG_MAX_NUM_OF_BAT_TO_ACQUIRE);
}
#endif
/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredBAT
 *  Description   : Processes the arrival of a BAT section.
 *                  Adds incoming sections to an alternate section list, then
 *                  swaps subtables over when complete. This means that the
 *                  BAT is constantly available - even during table update
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SubTableSectionAcquiredBAT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    UBYTE new_version_number;
    UBYTE *bat_section = NULL;

#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
    if (self->type == EXTENSIONS_NONE)
    {
        GlobalSubTableSectionAcquiredBAT(self, new_version, section, xconnection);
        return;
    }
#endif
    if (new_version)   /* if this a new version */
    {
        if (section != NULL)
        {
            bat_section = (*section->class->GetSectionData)(section);
            if(bat_section[0] != 0x4A)
            {
                (void) FreeSectionBuffer(section);
                return;
            }
            if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection,TRUE))
            {
                if((*self->class->GetXconnection)(self) == xconnection)
                {
                    if((!(STATUS_SET (self->status, ST_SUPPLEMENTARY)))
                        && STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
                    {
                        if (STATUS_SET(self->status, ST_UPDATING))
                        {
                            FreeSections(self);
                            RESET_STATUS(self->status, ST_UPDATING);
                                (void)(*self->class->Unlock)(self);
                        }
                        else
                        {
                            RESET_STATUS(self->status, ST_NEW_VERSION);
                        }
                        (void) FreeSectionBuffer(section);
                        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                        return;
                    }
                    if ((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))  /* attempt to lock table */
                    {
                        if (!STATUS_SET(self->status, ST_UPDATING))   /* if not already ST_UPDATING */
                        {
                            /* Must be a new sub-table so set/reset the flags */
                            SET_STATUS(self->status, ST_EMPTY);
                            RESET_STATUS(self->status, ST_COMPLETE);
                            RESET_STATUS(self->status, ST_NEW_VERSION);
                            SET_STATUS(self->status, ST_UPDATING);
                            /* Assign the current version number of subtable to old version number
                               as we are going to update the subtable. If new BAT is not valid, we
                               have to reassign the old version nunmber again to version number of
                               subtable*/
                            ((SUB_TABLE_BAT *)self)->old_version_number = self->version_number;
                        }

                        if (STATUS_SET(self->status, ST_UPDATING))       /* parent table locked */
                        {
                                    /* get new_version_number from new section */
                            new_version_number = (*section->class->GetVersionNumber)(section);

                            if (!STATUS_SET(self->status, ST_EMPTY))
                            {
                                if (self->version_number != new_version_number)
                                {
                                    FreeIncomingBATSections(self);
                                    self->version_number = new_version_number;
                                }
                            }
                            else
                            {
                                FreeIncomingBATSections(self);
                                self->version_number = new_version_number;
                            }

                            SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredBAT","Collected Bouquet ID(%u) Sect_no(%d) LastSectNo(%d)",
                                    (((*((UBYTE *)(section + 1) + 3 + 1)) + ((*((UBYTE *)(section + 1) + (3))) * 256))),
                                    (*section->class->GetSectionNumber)(section),
                                    (*section->class->GetLastSectionNumber)(section)));

                            AddSectionBAT(self, section);      /* use modified version of AddSection */

                            if (STATUS_SET(self->status, ST_COMPLETE))
                            {
                                CheckBATSubtableValidity(self);
                                if (((SUB_TABLE_BAT *)self)->valid_bat_signature == TRUE)
                                {
                                    /* free current (old) sections */
                                    FreeOldBATSections(self);
                                            /* swap in the incoming_section section list */
                                    self->section       = ((SUB_TABLE_BAT *)self)->incoming_section;
                                    self->section_count = ((SUB_TABLE_BAT *)self)->incoming_section_count;
                                    ((SUB_TABLE_BAT *)self)->incoming_section = NULL;
                                    ((SUB_TABLE_BAT *)self)->incoming_section_count = 0;
                                }
                                else
                                {
                                    /* Here we have a section whose signature is invalid. Discard the section and proceed as if
                                     * no new section is received. Revert back to old version number and delete the current section */
                                    self->version_number = ((SUB_TABLE_BAT *)self)->old_version_number;
                                    FreeIncomingBATSections(self);
                                    RESET_STATUS(self->status, ST_COMPLETE);
                                }
                                RESET_STATUS(self->status, ST_UPDATING);
                                (void)(*self->class->Unlock)(self);

#ifdef ENABLE_BAT_OPEN_FILTER_COLLECTION
                                /* Increment the no_of_bat_acquired only in bat collection state */
                                if (((TABLE_BAT *)self->parent)->state == SUBTABLE_IN_ACQUISITION)
                                {
                                    ((TABLE_BAT *)self->parent)->no_of_bat_acquired++;
                                }
                                SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableSectionAcquiredBAT","All sections acquired for BAT(%u) num_bat_acquired(%d) bat_state(%x)",
                                        (((*((UBYTE *)(section + 1) + 3 + 1)) | ((*((UBYTE *)(section + 1) + (3))) * 256))),
                                        ((TABLE_BAT *)self->parent)->no_of_bat_acquired,
                                        ((TABLE_BAT *)self->parent)->state));
#endif

                                (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                            }
                            else
                            {
                                (void)(*self->class->Unlock)(self); /* unlock each time as servmon accesses old table */
                            }
                        }

                    }
                    else    /* unable to lock parent table */
                    {
                        (void) FreeSectionBuffer(section);
                    }
                }
                else  /* unable to get xconnection */
                {
                    (void) FreeSectionBuffer(section);
                }
            }
            else    /* crc failure */
            {
                (void) FreeSectionBuffer(section);
            }
        }
        else    /* no memory available for acquisition */
        {
              /* some memory freeing based upon priority */
        }
    }
    else    /* version unchanged */
    {
        if (STATUS_SET(self->status, ST_UPDATING))
        {
            /* (void)(*self->class->Unlock)(self);    shouldn't need to unlock */
            RESET_STATUS(self->status, ST_UPDATING);
        }
        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
    }
}


/*******************************************************************************
 *
 *  Function Name : AddSectionBAT
 *  Description   : Add the BAT section to the alternate subtable list
 *
 *  Parameters    : SUB_TABLE *self, SECTION *section
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void AddSectionBAT(SUB_TABLE *self, SECTION *section)
{
    UBYTE new_section_number;
    UBYTE next_section_number = 0;
    SECTION *this_section = NULL;
    SECTION *next_section;

    new_section_number = (*section->class->GetSectionNumber)(section);
    next_section = ((SUB_TABLE_BAT *)self)->incoming_section;

    /* starting with the section currently pointed to in SubTable */
    while (next_section != NULL)
    {
        next_section_number = (*next_section->class->GetSectionNumber)(next_section); /* get its number */
        if (new_section_number <= next_section_number) /* is it <= the number of the new section */
        {
            break;    /* if so, jump out */
        }
        this_section = next_section;
        next_section = (*this_section->class->GetNextSection)(this_section); /* get the next section */
    }
    if (next_section == NULL) /* this is first new section or section num > current highest */
    {
        if (this_section == NULL)  /* must be first new section */
        {
            ((SUB_TABLE_BAT *)self)->incoming_section = section;
        }
        else    /* must be the highest section - numerically */
        {
            /* so set the next pointer of the previous section to this one */
            (*this_section->class->SetNextSection)(this_section, section);
        }
        /* set this section's next pointer to NULL, increment counter and set statuses */
        (*section->class->SetNextSection)(section, NULL);
        ((SUB_TABLE_BAT *)self)->incoming_section_count++;

        if (((SUB_TABLE_BAT *)self)->incoming_section_count == ((*section->class->GetLastSectionNumber)(section) + 1))
        {
            /* if we now have all the sections */
            SET_STATUS(self->status, ST_COMPLETE);
        }

        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
    }
    else if (next_section_number != new_section_number)   /* new section must be < next section */
    {
        /* this_section can only be NULL if the 'while' loop above broke on first pass,
           i.e. this new section must be lower numerically than the current minimum */
        if (this_section == NULL)
        {
            /* so set the SubTable start pointer to this new one */
            ((SUB_TABLE_BAT *)self)->incoming_section = section;
        }
        else
        {
            /* so set the 'next' pointer of the section below to point to this one */
            (*this_section->class->SetNextSection)(this_section, section);
        }
        /* set this section's 'next' pointer to the one above it, increment counter, etc. */
        (*section->class->SetNextSection)(section, next_section);
        ((SUB_TABLE_BAT *)self)->incoming_section_count++;

        if (((SUB_TABLE_BAT *)self)->incoming_section_count == ((*section->class->GetLastSectionNumber)(section) + 1))
        {
            /* if we now have all the sections */
            SET_STATUS(self->status, ST_COMPLETE);
        }
        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
    }
    else  /* new section number == an existing section number */
    {
        /* free the section */
        (void) FreeSectionBuffer(section);
    }
}

/*******************************************************************************
 *
 *  Function Name : FreeSectionsBAT
 *  Description   : Free sections of BAT - both current and new sections
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeSectionsBAT(SUB_TABLE_BAT *self)
{
    SECTION *free_section;
    SECTION *next_section;

    /* free current sections */
    free_section = self->section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    self->section_count = 0;
    self->section = NULL;

    /* free incoming sections */
    free_section = self->incoming_section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    self->incoming_section_count = 0;
    self->incoming_section = NULL;


    SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
    RESET_STATUS(self->status, ST_COMPLETE);
    RESET_STATUS(self->status, ST_NEW_VERSION);
    RESET_STATUS(self->status, ST_SUPPLEMENTARY);
}

/*******************************************************************************
 *
 *  Function Name : FreeIncomingBATSections
 *  Description   : Until ST_COMPLETE is set, the incoming sections are stored at
 *                : self->incoming_section. If any of the section stored at
 *                : incoming_section has invalid signature, the entire
 *                : incoming_section is freed.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeIncomingBATSections(SUB_TABLE *self)
{
    SECTION *free_section;
    SECTION *next_section;

    free_section = ((SUB_TABLE_BAT *)self)->incoming_section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    ((SUB_TABLE_BAT *)self)->incoming_section_count = 0;
    ((SUB_TABLE_BAT *)self)->incoming_section = NULL;
}


/*******************************************************************************
 *
 *  Function Name : FreeOldSections
 *  Description   : Frees just the obsolete sections of a BAT sub-table
 *                  without modifying the status flags.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeOldBATSections(SUB_TABLE *self)
{
    SECTION *free_section;
    SECTION *next_section;

    free_section = self->section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    self->section_count = 0;
    self->section = NULL;
}

/*******************************************************************************
 *
 *  Function Name : CheckBATSectionValidity
 *  Description   : This function is used to check the BAT signature validity for the
 *                : current section.
 *
 *  Parameters    : SECTION *section - Input section structure
 *  Changes       : None
 *  Returns       : None.
 *
 ******************************************************************************/
static BOOLEAN CheckBATSectionValidity(SECTION *section)
{
    USHORT boquet_descriptor_loop_length = 0, ts_loop_length = 0, ts_loop_start_offset;
    UBYTE *bat_section = NULL, *boquet_descriptor_loop = NULL, *ts_loop = NULL;
    USHORT bytes_processed;
    BOOLEAN valid_bat_signature = TRUE;

    if (signed_bat_feature_support == TRUE) /* No mutex is required as this is set only once */
    {
        valid_bat_signature = FALSE;
        bat_section = (*section->class->GetSectionData)(section);

        /* Process boquet descriptor loop to extract signature */
        boquet_descriptor_loop_length = (((bat_section[8] & (ULONG)SI_LOWER_NIBBLE_MASK ) * (ULONG)BYTE_OFFSET) +
                                   bat_section[9]);
        boquet_descriptor_loop = &bat_section[10];

        /* Obtain the TS loop */
        ts_loop_start_offset = boquet_descriptor_loop_length + BAT_SECTION_HEADER_LENGTH; /* 10 bytes till bouquet descriptors loop */
        ts_loop_length = (((bat_section[ts_loop_start_offset] & (ULONG)SI_LOWER_NIBBLE_MASK ) * (ULONG)BYTE_OFFSET) +
                            bat_section[ts_loop_start_offset + 1]);
        ts_loop = &bat_section[ts_loop_start_offset +2];

        for (bytes_processed = 0; bytes_processed < boquet_descriptor_loop_length;)
        {
            if ( boquet_descriptor_loop[bytes_processed] == DT_DATA_SIGNATURE_DESC )
            {
                /* Skip the following bytes as they are constant
                 * 1. TAG, Length = 2 bytes
                 * 2. Used Key - always 0xFFFF = 2 bytes
                 * 3. Extra cyphered data length - always 0  = 1 byte
                 * So signature starts from ( bytes_processed + 5 ) */

                /* At this point we have enough information to check signature
                 * Compare BAT signature by passing current signature */
                valid_bat_signature = CompareBATSignature(ts_loop, ts_loop_length, &boquet_descriptor_loop[bytes_processed + 5]);
                if (valid_bat_signature == TRUE)
                {
                    /* There can be multiple Data Signature Descriptors. For each Data Signature descriptor, the calcuation of
                     * MD5 hashing is done for given TS loop and all of the registered passphrase. Exit once the matching MD5
                     * hashing bytes(signatures) match */
                    break;
                }
            }
            bytes_processed += boquet_descriptor_loop[bytes_processed + 1] + 2; /* One for TAG and one for Length */
        }
    }
    return (valid_bat_signature);
}


/*******************************************************************************
*
*  Function Name :    CompareBATSignature
*  Description   :    Compares the BAT signature with the signature generated with
                 :   stored passphrase and TS loop of BAT.
*
*  Parameters    :    UBYTE* ts_loop, USHORT ts_loop_length, UBYTE* bat_signature.
*  Changes       :    None.
*  Returns       :    BOOLEAN.
*
******************************************************************************/
static BOOLEAN CompareBATSignature(UBYTE* ts_loop, USHORT ts_loop_length, UBYTE* bat_signature)
{
   Md5Ctx context;
   UBYTE digest[MB5_DIGEST_LENGTH];
   UBYTE passphrse_count;
   BOOLEAN bat_signature_validated = FALSE;

   for (passphrse_count = 0; passphrse_count < MAX_NUM_BAT_PASSPHRASES; ++passphrse_count)
   {
      /* A valid passphrase is found */
      if (mw_bat_passphrase[passphrse_count].passphrase_length != INVALID_PASSPHRASE_LENGTH)
      {
         Md5Init((void*)&context);
         Md5Update((void*)&context, (UBYTE*)mw_bat_passphrase[passphrse_count].passphrase,
            mw_bat_passphrase[passphrse_count].passphrase_length, 0);
          Md5Update((void*)&context, (UBYTE*)ts_loop, ts_loop_length, 0);
         Md5Final(digest, (void*)&context);
         /* Compare the digest calculated with BAT signature */
         if (memcmp(bat_signature, digest, sizeof(UBYTE) * MB5_DIGEST_LENGTH) == 0)
         {
            bat_signature_validated = TRUE;
            break;
         }
      }
   }
   return (bat_signature_validated);
}


/*******************************************************************************
*
*  Function Name :    CheckBATSubtableValidity
*  Description   :    Checks the validity of each section of subtable.
*
*  Parameters    :    SUB_TABLE *self.
*  Changes       :    ((SUB_TABLE_BAT *)self)->valid_bat_signature.
*  Returns       :    BOOLEAN.
*
******************************************************************************/
static void CheckBATSubtableValidity(SUB_TABLE *self)
{
    SECTION *current_section;
    SECTION *next_section;

    ((SUB_TABLE_BAT *)self)->valid_bat_signature = TRUE;
    /* Even though Signature validity is a table feature, it is determined by
     * validity of subtable that belongs to the current broadcaster as only the current
     * broadcaster knows the application of BAT signature and the secret passphrase.
     * There is no need to test for signatures in other subtables as they invariably FAIL*/
    current_section = ((SUB_TABLE_BAT *)self)->incoming_section;
    while (current_section != NULL)
    {
        next_section = (*current_section->class->GetNextSection)(current_section);
        if (CheckBATSectionValidity(current_section) == FALSE)
        {
           ((SUB_TABLE_BAT *)self)->valid_bat_signature = FALSE;
           break;
        }
        current_section = next_section;
    }
}

