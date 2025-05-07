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
*  File Name           :    nit_st.c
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
#include "string.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apisienq.h"

/* Intermodule includes */
#include "database.h"
#include "dvb.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "nit_st.h"
#include "ca_core.h"
#include "enqutils.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "sienq.h"
#include "si_nq.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_lib.h"
#endif

#define MB5_DIGEST_LENGTH           (16)
#define NIT_SECTION_HEADER_LENGTH   (10)
#ifndef ENABLE_SAFEC_LIB_SUPPORT
#define strncpy_s(dest, dmax, src, n)           strncpy(dest, src, n)
#define memcpy_s(dest, dmax, src, n)            memcpy(dest, src, n)
#define memset_s(s, smax, c, n)                 memset(s, c, n)
#endif

static void SubTableSectionAcquiredNIT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
void FreeSectionsNIT(SUB_TABLE_NIT *self);
static void FreeOldNITSections(SUB_TABLE *self);
static BOOLEAN CompareNITSignature(UBYTE* ts_loop, USHORT ts_loop_length, UBYTE* nit_signature);
static void CheckNITSubtableValidity(SUB_TABLE *self);
static BOOLEAN IsApplicableNit(SUB_TABLE *self);
static void FreeIncomingNITSections(SUB_TABLE *self);
static BOOLEAN CheckNITSectionValidity(SECTION *section);
static STATUS GetNITLinkageDescriptorFromIncomingNit(
                               SUB_TABLE *self,
                               USHORT network_id,
                               UBYTE linkage_type,
                               UBYTE *private_data_buffer,
                               USHORT *private_data_len,
                               SERVICE_REF *linkage_service);

extern BOOLEAN signed_nit_feature_support;
extern NIT_PASSPHRASE mw_nit_passphrase[MAX_NUM_NIT_PASSPHRASES];

extern void Md5Init (void* contextPtr);
extern void Md5Update (void* contextPtr, UBYTE* inBufPtr, LONG inLen, ULONG offset);
extern void Md5Final (UBYTE* digestPtr, void * contextPtr);
extern DISEQC_SWITCH_MODE GetDiSEqCSwitchMode(void);

const SUB_TABLE_CLASS_NIT sub_table_class_nit =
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
    SubTableSectionAcquiredNIT,
    SubTableStatus,
    FreeSectionsNIT,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionCommon,
    GetXconnectionCommon,
    GetNextSubTable
};



/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredNIT
 *  Description   : Processes the arrival of a NIT section.
 *                  Adds incoming sections to an alternate section list, then
 *                  swaps subtables over when complete. This means that the
 *                  NIT is constantly available - even during table update
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SubTableSectionAcquiredNIT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    UBYTE new_version_number;

    if (new_version)   /* so only if this a new version */
    {
        if (section != NULL)
        {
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
                        (void) FreeSectionBuffer(section); /* moved out common for if and else case */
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
                               as we are going to update the subtable. If new NIT is not valid, we
                               have to reassign the old version nunmber again to version number of
                               subtable*/
                            ((SUB_TABLE_NIT *)self)->old_version_number = self->version_number;
                        }

                        if (STATUS_SET(self->status, ST_UPDATING))       /* parent table locked */
                        {
                            /* get new_version_number from new section */
                            new_version_number = (*section->class->GetVersionNumber)(section);

                            if (!STATUS_SET(self->status, ST_EMPTY))
                            {
                                if (self->version_number != new_version_number)
                                {
                                    FreeIncomingNITSections(self);
                                    self->version_number = new_version_number;
                                }
                            }
                            else
                            {
                                /* CQ695035: Free the incoming sections , incase we have any of previous timedout acquistion.*/
                                FreeIncomingNITSections(self);
                                self->version_number = new_version_number;
                            }

                            AddSectionNIT(self, section);     /* use modified version of AddSection */

                            if (STATUS_SET(self->status, ST_COMPLETE))
                            {
                                CheckNITSubtableValidity(self);
                                if ((((SUB_TABLE_NIT *)self)->valid_nit_signature == TRUE) &&
                                    (TRUE == IsApplicableNit(self)))
                                {
                                    /* free current (old) sections */
                                    FreeOldNITSections(self);
                                    /* swap in the incoming_section section list */
                                    self->section       = ((SUB_TABLE_NIT *)self)->incoming_section;
                                    self->section_count = ((SUB_TABLE_NIT *)self)->incoming_section_count;
                                    ((SUB_TABLE_NIT *)self)->incoming_section = NULL;
                                    ((SUB_TABLE_NIT *)self)->incoming_section_count = 0;
                                }
                                else
                                {
                                    /* Here we have a section whose signature is invalid. Discard the section and proceed as if
                                     * no new section is received. Revert back to old version number and delete the current section */
                                    self->version_number = ((SUB_TABLE_NIT *)self)->old_version_number;
                                    FreeIncomingNITSections(self);
                                    RESET_STATUS(self->status, ST_COMPLETE);
                                }
                                RESET_STATUS(self->status, ST_UPDATING);
                                (void)(*self->class->Unlock)(self);
                                (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                            }
                            else
                            {
                                (void)(*self->class->Unlock)(self);
                            }
                        }
                    }
                    else    /* unable to lock parent table */
                    {
                        (void) FreeSectionBuffer(section);
                    }
                }
                else      /* unable to get xconnection */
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
            /* (void)(*self->class->Unlock)(self);  shouldn't need to unlock */
            RESET_STATUS(self->status, ST_UPDATING);
        }
        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
    }
}

/*******************************************************************************
 *
 *  Function Name : AddSectionNIT
 *  Description   : Add the NIT section to the alternate subtable list
 *
 *  Parameters    : SUB_TABLE *self, SECTION *section
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void AddSectionNIT(SUB_TABLE *self, SECTION *section)
{
    UBYTE new_section_number;
    UBYTE next_section_number = 0;
    SECTION *this_section = NULL;
    SECTION *next_section;

    new_section_number = (*section->class->GetSectionNumber)(section);
    next_section = ((SUB_TABLE_NIT *)self)->incoming_section;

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
            ((SUB_TABLE_NIT *)self)->incoming_section = section;
        }
        else    /* must be the highest section - numerically */
        {
            /* so set the next pointer of the previous section to this one */
            (*this_section->class->SetNextSection)(this_section, section);
        }
        /* set this section's next pointer to NULL, increment counter and set statuses */
        (*section->class->SetNextSection)(section, NULL);
        ((SUB_TABLE_NIT *)self)->incoming_section_count++;

        if (((SUB_TABLE_NIT *)self)->incoming_section_count == ((*section->class->GetLastSectionNumber)(section) + 1))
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
            ((SUB_TABLE_NIT *)self)->incoming_section = section;
        }
        else
        {
            /* so set the 'next' pointer of the section below to point to this one */
            (*this_section->class->SetNextSection)(this_section, section);
        }
        /* set this section's 'next' pointer to the one above it, increment counter, etc. */
        (*section->class->SetNextSection)(section, next_section);
        ((SUB_TABLE_NIT *)self)->incoming_section_count++;

        if (((SUB_TABLE_NIT *)self)->incoming_section_count == ((*section->class->GetLastSectionNumber)(section) + 1))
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
 *  Function Name : FreeSectionsNIT
 *  Description   : Free sections of NIT - both current and new sections
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeSectionsNIT(SUB_TABLE_NIT *self)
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
 *  Function Name : FreeIncomingNITSections
 *  Description   : Until ST_COMPLETE is set, the incoming sections are stored at
 *                : self->incoming_section. If any of the section stored at incoming_section
 *                : has invalid signature, the entire incoming_section is freed.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeIncomingNITSections(SUB_TABLE *self)
{
    SECTION *free_section;
    SECTION *next_section;

    free_section = ((SUB_TABLE_NIT *)self)->incoming_section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    ((SUB_TABLE_NIT *)self)->incoming_section_count = 0;
    ((SUB_TABLE_NIT *)self)->incoming_section = NULL;
}


/*******************************************************************************
 *
 *  Function Name : FreeOldSections
 *  Description   : Frees just the obsolete sections of a NIT sub-table
 *                  without modifying the status flags.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeOldNITSections(SUB_TABLE *self)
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
 *  Function Name : CheckNITSectionValidity
 *  Description   : This function is used to check the NIT signature validity for the
 *                : current section.
 *
 *  Parameters    : SECTION *section - Input section structure
 *  Changes       : None
 *  Returns       : None.
 *
 ******************************************************************************/
static BOOLEAN CheckNITSectionValidity(SECTION *section)
{
    USHORT network_descriptor_loop_length = 0, ts_loop_length = 0, ts_loop_start_offset;
    UBYTE *nit_section = NULL, *network_descriptor_loop = NULL, *ts_loop = NULL;
    USHORT bytes_processed;
    BOOLEAN valid_nit_signature = TRUE;

    if (signed_nit_feature_support == TRUE) /* No mutex is required as this is set only once */
    {
        valid_nit_signature = FALSE;
        nit_section = (*section->class->GetSectionData)(section);

        /* Process network descriptor loop to extract signature */
        network_descriptor_loop_length = (((nit_section[8] & (ULONG)SI_LOWER_NIBBLE_MASK ) * (ULONG)BYTE_OFFSET) +
                                   nit_section[9]);
        network_descriptor_loop = &nit_section[10];

        /* Obtain the TS loop */
        ts_loop_start_offset = network_descriptor_loop_length + NIT_SECTION_HEADER_LENGTH; /* 10 bytes till network descriptors loop */
        ts_loop_length = (((nit_section[ts_loop_start_offset] & (ULONG)SI_LOWER_NIBBLE_MASK ) * (ULONG)BYTE_OFFSET) +
                            nit_section[ts_loop_start_offset + 1]);
        ts_loop = &nit_section[ts_loop_start_offset +2];

        for (bytes_processed = 0; bytes_processed < network_descriptor_loop_length;)
        {
            if ( network_descriptor_loop[bytes_processed] == DT_DATA_SIGNATURE_DESC )
            {
                /* Skip the following byetes as they are constant
                 * 1. TAG, Length = 2 bytes
                 * 2. Used Key - always 0xFFFF = 2 bytes
                 * 3. Extra cyphered data length - always 0  = 1 byte
                 * So signature starts from ( bytes_processed + 5 ) */

                /* At this point we have enough information to check signature
                 * Compare NIT signature by passing current signature */
                valid_nit_signature = CompareNITSignature(ts_loop, ts_loop_length, &network_descriptor_loop[bytes_processed + 5]);
                if (valid_nit_signature == TRUE)
                {
                    /* There can be multiple Data Signature Descriptors. For each Data Signature descriptor, the calcuation of
                     * MD5 hashing is done for given TS loop and all of the registered passphrase. Exit once the matching MD5
                     * hashing bytes(signatures) match */
                    break;
                }
            }
            bytes_processed += network_descriptor_loop[bytes_processed + 1] + 2; /* One for TAG and one for Length */
        }
    }
    return (valid_nit_signature);
}


/*******************************************************************************
*
*  Function Name :    CompareNITSignature
*  Description   :    Compares the NIT signature with the signature generated with
                 :   stored passphrase and TS loop of NIT.
*
*  Parameters    :    UBYTE* ts_loop, USHORT ts_loop_length, UBYTE* nit_signature.
*  Changes       :    None.
*  Returns       :    BOOLEAN.
*
******************************************************************************/
static BOOLEAN CompareNITSignature(UBYTE* ts_loop, USHORT ts_loop_length, UBYTE* nit_signature)
{
   Md5Ctx context;
   UBYTE digest[MB5_DIGEST_LENGTH];
   UBYTE passphrse_count;
   BOOLEAN nit_signature_validated = FALSE;

   for (passphrse_count = 0; passphrse_count < MAX_NUM_NIT_PASSPHRASES; ++passphrse_count)
   {
      /* A valid passphrase is found */
      if (mw_nit_passphrase[passphrse_count].passphrase_length != INVALID_PASSPHRASE_LENGTH)
      {
         Md5Init((void*)&context);
         Md5Update((void*)&context, (UBYTE*)mw_nit_passphrase[passphrse_count].passphrase,
            mw_nit_passphrase[passphrse_count].passphrase_length, 0);
          Md5Update((void*)&context, (UBYTE*)ts_loop, ts_loop_length, 0);
         Md5Final(digest, (void*)&context);
         /* Compare the digest calculated with NIT signature */
         if (memcmp(nit_signature, digest, sizeof(UBYTE) * MB5_DIGEST_LENGTH) == 0)
         {
            nit_signature_validated = TRUE;
            break;
         }
      }
   }
   return (nit_signature_validated);
}


/*******************************************************************************
*
*  Function Name :    CheckNITSubtableValidity
*  Description   :    Checks the validity of each section of subtable.
*
*  Parameters    :    SUB_TABLE *self.
*  Changes       :    ((SUB_TABLE_NIT *)self)->valid_nit_signature.
*  Returns       :    BOOLEAN.
*
******************************************************************************/
static void CheckNITSubtableValidity(SUB_TABLE *self)
{
    SECTION *current_section;
    SECTION *next_section;

    ((SUB_TABLE_NIT *)self)->valid_nit_signature = TRUE;
    /* Even though Signature validity is a table feature, it is determined by
     * validity of subtable that belongs to the current broadcaster as only the current
     * broadcaster knows the application of NIT signature and the secret passphrase.
     * There is no need to test for signatures in other subtables as they invariably FAIL*/
    current_section = ((SUB_TABLE_NIT *)self)->incoming_section;
    while (current_section != NULL)
    {
        next_section = (*current_section->class->GetNextSection)(current_section);
        if (CheckNITSectionValidity(current_section) == FALSE)
        {
           ((SUB_TABLE_NIT *)self)->valid_nit_signature = FALSE;
           break;
        }
        current_section = next_section;
    }
}


/*******************************************************************************
*
*  Function Name :    IsApplicableNit
*  Description   :    Check validity of incoming NIT. If incoming NIT section has data of a "TS ID and its frequency"
*                     which is passed in NIT Linkage descriptor then NIT is valid.
*
*  Parameters    :    SUB_TABLE *self.
*  Changes       :
*  Returns       :    BOOLEAN.
*
******************************************************************************/

static BOOLEAN IsApplicableNit(SUB_TABLE *self)
{
    BOOLEAN valid = TRUE;
    STATUS status = NOT_OK;
    SECTION *current_section = NULL;
    SECTION *next_section = NULL;
    UBYTE *section_data = NULL;
    SERVICE_REF service_ref = {0};
    SERVICE_REF transport_ref = {0};
    DELIVERY_DESC delivery = {0};
    USHORT network_id = 0;
    UBYTE hopping_tansponder_linkage = 0;
    UBYTE buffer[HOPPING_TRANSPONDER_NIT_LINKAGE_DESC_LENGTH] = {0};
    USHORT length = HOPPING_TRANSPONDER_NIT_LINKAGE_DESC_LENGTH;
    UBYTE bytes_to_skip = 0;
    ULONG linkage_freq = 0;
    DISEQC_SWITCH_MODE switch_mode = SWITCH_MODE_NONE;
    TABLE_TYPE_LINKAGE_DESC table_type = TABLE_TYPE_NIT;

    status = CLIENT_GetLinkageTypePerFeature(table_type, LINKAGE_DESC_DATA_HOPPING_TRANSPONDER, &hopping_tansponder_linkage);
    if (OK == status)
    {
        switch_mode = GetDiSEqCSwitchMode();

        /* Handling it for SATCR now. If required Universal can be added later */
        if ((SWITCH_MODE_EN50607 == switch_mode) || (SWITCH_MODE_SATCR == switch_mode))
        {
            network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
            status = GetNITLinkageDescriptorFromIncomingNit(self, network_id, hopping_tansponder_linkage, buffer, &length, &service_ref);
            /** the  buffer which is populated above has data as mentioned below.
              * At 0th index TS ID, from 1st to 4th index may have frequency belongs to TS ID present at 1st index.*/

            /* If buffer length is 1, it means frequency is not configured in linakge descriptor then assume NIT is valid. 
             * If buffer has frequency param do further validation */
            if ((OK == status) && (length > 1))
            {
                transport_ref.original_network_id = network_id;

                transport_ref.transport_stream_id = buffer[0];
                bytes_to_skip += sizeof(UBYTE);
                memcpy_s(&linkage_freq, sizeof(ULONG), (buffer + bytes_to_skip), sizeof(ULONG));
                linkage_freq = ntohl(linkage_freq);
                current_section = ((SUB_TABLE_NIT *)self)->incoming_section;
                while (current_section != NULL)
                {
                    section_data = (*current_section->class->GetSectionData)(current_section);
                    /* Handled only for DT_SAT_DELIVERY_SYSTEM. Other use cases can be added later  */
                    delivery.tag = DT_SAT_DELIVERY_SYSTEM;
                    /* Get the delivery descriptor belongs to transport_ref from NIT section_data */
                    status = ProcessGetDeliveryDescriptor(&transport_ref, section_data, &delivery);

                    if (status == OK)
                    {
                        /* if frequency passed in NIT linkage descriptor is not same as in delivery descriptor
                         * then it is invalid NIT */
                        if (delivery.network.satellite.frequency != linkage_freq)
                        {
                            valid = FALSE;
                        }
                        break;
                    }
                    next_section = (*current_section->class->GetNextSection)(current_section);
                    current_section = next_section;
                }
            }
        }
    }

    return valid;
}

static STATUS GetNITLinkageDescriptorFromIncomingNit(
                               SUB_TABLE *self,
                               USHORT network_id,
                               UBYTE linkage_type,
                               UBYTE *private_data_buffer,
                               USHORT *private_data_len,
                               SERVICE_REF *linkage_service)
{
    STATUS status = ERROR;
    SECTION *current_section = NULL;
    SECTION *next_section = NULL;
    UBYTE *section_data = NULL;

    current_section = ((SUB_TABLE_NIT *)self)->incoming_section;

    while ((NULL != current_section) && (OK != status))
    {
        section_data = (*current_section->class->GetSectionData)(current_section);
        status = ProcessBATNITLinkageDescriptor(section_data, linkage_type, private_data_buffer, private_data_len, linkage_service);
        next_section = (*current_section->class->GetNextSection)(current_section);
        current_section = next_section;
    }

    return (status);
}

