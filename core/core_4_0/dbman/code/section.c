/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: Sub-table sections
*  File Name           :  section.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  General functions to process section acquisition.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:26  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdidemux.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "smem.h"
#include "mfrevent.h"
#include "coretask.h"
#include "dbconfig.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "coredbg.h"
#include "enqutils.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"
#include "filtctl.h"

#define CAL_MCRC(rem, dat) rem = (rem << 4) ^ mask_CRC[((rem >> 28) ^ (dat >> 4)) & 0x0f],\
                           rem = (rem << 4) ^ mask_CRC[((rem >> 28) ^ (dat)) & 0x0f]

#define VERSION_NUMBER_FIELD        (5)
#define SECTION_NUMBER_FIELD        (6)
#define LAST_SECTION_NUMBER_FIELD   (7)

#define SIZE_OF_KILOBYTE            (1024UL)

/* db manager section memory pool */
#define MEMSIZE (DBM_STORAGE_DVB_SECTIONS * SIZE_OF_KILOBYTE) /* defined in dbconfig.h */

#define EXTENSION_1_FIELD_1 3
#define EXTENSION_1_FIELD_2 4

#define EXTENSION_2_FIELD_1 8
#define EXTENSION_2_FIELD_2 9

#define EXTENSION_3_FIELD_1 10
#define EXTENSION_3_FIELD_2 11

static void *section_memory[MEMSIZE/sizeof(void *)];
static MEMORY_POOL section_pool;

/*  CQ 882883 - separating the section memory pool from the existing section memory pool.           */
/****************************************************************************************************/
/*  Based on the NUMBER_OF_NITO_TS, core will to calculate the section memory size for NIT-O        */
/*  supplementary sections.                                                                         */
/*                                                                                                  */
/*  In case of a project is using any of the following...                                           */
/*  FEATURE_TERRESTRIAL_MFN_SUPPORT, FEATURE_THIRD_PARTY_SERVICES, FEATURE_CABLE_VOD, FEATURE_IP_VOD*/
/*  NUMBER_OF_NITO_TS need to be defined at project level.                                          */
/*                                                                                                  */
/*  For PSEUDO_PF Core will internally takes care of memory allocation.                             */
/*                                                                                                  */
/****************************************************************************************************/

/*
we calculated from ExtractDeliverySystemDescriptor(), following is the number of bits(maximum) required
for different delivery descriptors…

DT_SAT_DELIVERY_SYSTEM              88
DT_DMV_SAT_DELIVERY_SYSTEM          104
DT_DMV_S2_SAT_DELIVERY_SYSTEM       104
DT_CABLE_DELIVERY_SYSTEM            92
DT_PRIVATE_CABLE_DELIVERY_SYSTEM    104
DT_TERRESTRIAL_DELIVERY_SYSTEM      88
DT_IP_DELIVERY_SYSTEM               88
DT_PRIVATE_IP_DELIVERY_SYSTEM       344

In which DT_PRIVATE_IP_DELIVERY_SYSTEM is the max(i.e.344).

For each TS we only need to add a delivery descriptor.
Based on the above calculation we can say max TS per NIT section can be 20
thats's why we are allocating memory per TS using calculation below ..
((NUMBER_OF_NITO_TS * SIZE_OF_KILOBYTE)/MAX_COUNT_TS_PER_NIT_SECTION)
*/
#define MAX_NUM_OF_TS_PER_NIT_SECTION    (20)


#ifdef PSEUDO_PF
    #define PF_SUPPLEMENTARY_POOL_MEMSIZE  (6 * SIZE_OF_KILOBYTE)      /*Memory required to support PSEUDO PF*/
                                                                        /*memory required to support EIT Pf */
                                                                        /*In case of Pseudo PF 2KB per XConn...   */
                                                                        /*and we can have 1 Xconn alive at a time */
#elif defined (ENABLE_MEDIA_GATEWAY_CLIENT)                             /*Memory required to support PF for MEDIAGATEWAY*/
    #define PF_SUPPLEMENTARY_POOL_MEMSIZE  (2 * SIZE_OF_KILOBYTE)       /*Client .Currently two section can be registered */
                                                                        /*So at a time 2 Kb is required */
#else
    #define PF_SUPPLEMENTARY_POOL_MEMSIZE  (0)
#endif

#ifdef NDS_VOD_CLIENT_USED
    #define VOD_NIT_SECTION_POOL_MEMSIZE  (1 * SIZE_OF_KILOBYTE)        /*memory required to cable VOD            */
#else                                                                   /*Currently one section can be registered */
    #define VOD_NIT_SECTION_POOL_MEMSIZE  (0)                           /*at a time, so 1KB is required           */
#endif

#ifdef ENABLE_DATA_SERVICE
    #define DATA_SERVICE_PMT_SECTION_POOL_MEMSIZE  (SIZE_OF_KILOBYTE/2)  /*memory required to data service pmt     */
#else                                                                    /*Currently one section can be registered */
    #define DATA_SERVICE_PMT_SECTION_POOL_MEMSIZE  (0)                   /*at a time, so 1/2KB is enogh            */
#endif /* ENABLE_DATA_SERVICE */

/*Projects need to define proper value for NUMBER_OF_NITO_TS if it is using any of the following feature
FEATURE_PSEUDO_PF, FEATURE_TERRESTRIAL_MFN_SUPPORT, FEATURE_HOME_NETWORK_SCAN*/
#if(defined(MFN_SCAN) || (defined(THIRD_PARTY_SERVICES) && !defined(ENABLE_ATSC_SUPPORT)) || defined(HOME_NETWORK_SCAN))
    #ifndef NUMBER_OF_NITO_TS
        #error " should define the NUMBER_OF_NITO_TS for those projects which are using any of the below ..."
        #error " FEATURE_TERRESTRIAL_MFN_SUPPORT, FEATURE_THIRD_PARTY_SERVICES, FEATURE_HOME_NETWORK_SCAN !!!"
    #else
        #define CORE_SUPP_SECTION_POOL_MEMSIZE (((NUMBER_OF_NITO_TS * SIZE_OF_KILOBYTE)/MAX_NUM_OF_TS_PER_NIT_SECTION) + PF_SUPPLEMENTARY_POOL_MEMSIZE + VOD_NIT_SECTION_POOL_MEMSIZE)
    #endif
#else
    #define CORE_SUPP_SECTION_POOL_MEMSIZE  (PF_SUPPLEMENTARY_POOL_MEMSIZE + VOD_NIT_SECTION_POOL_MEMSIZE + DATA_SERVICE_PMT_SECTION_POOL_MEMSIZE)
#endif

#if(CORE_SUPP_SECTION_POOL_MEMSIZE > 0)

    #define CORE_SUPP_SECTION_POOL_USED     /*This compilation swich will be used */
                                            /*saperate section memory pool implementation in Core*/
#endif

#ifdef CORE_SUPP_SECTION_POOL_USED          /* Memory array will be initialized only if */
                                            /*CORE_SUPP_SECTION_POOL_MEMSIZE is nonzero */
static void *supplementary_section_memory[CORE_SUPP_SECTION_POOL_MEMSIZE/sizeof(void *)];
static MEMORY_POOL supplementary_section_pool;

#endif

static void SetNextSection(SECTION *self, SECTION *next);
static SECTION * GetNextSection(SECTION *self);
static BOOLEAN TestCrcOk(SECTION *self, XCONNECTION xconnection, 
                         BOOLEAN chk_hw_crc_availability );
static UBYTE GetVersionNumber(SECTION *self);
static UBYTE GetSectionNumber(SECTION *self);
static UBYTE GetLastSectionNumber(SECTION *self);
static UBYTE * GetSectionData(SECTION *self);
static void GetSectionExtensions(TID_EXTENSIONS *st_extensions, SECTION *self);
static HDI_STATUS GetSectionBuffer(MEMORY_POOL *section_memory_pool, USHORT section_size, UBYTE **section_data, TAG *section);

/* section class used for all sections */
static const SECTION_CLASS section_class =
{
    SetNextSection,
    GetNextSection,
    TestCrcOk,
    GetVersionNumber,
    GetSectionNumber,
    GetLastSectionNumber,
    GetSectionData,
    GetSectionExtensions
};



/*******************************************************************************
 *
 *  Function Name : InitialiseSectionPool
 *  Description   : Initialise memory to be used to store sections.
 *
 *  Parameters    : void
 *  Changes       : section_pool, section_memory
 *  Returns       : none
 *
 ******************************************************************************/
void InitialiseSectionPool(void)
{
#ifdef ENABLE_RAM_ANALYSIS
    memset(section_memory, 0, MEMSIZE);
#endif
    MemoryInitialise(&section_pool,
                     section_memory,
                     MEMSIZE/sizeof(void *),
                     MEMORY_POOL_PROTECTION_METHOD_USE_CRITICAL_SECTION);
}

/*******************************************************************************
 *
 *  Function Name : InitialiseSupplementarySectionPool
 *  Description   : Initialise memory to be used to store supplementary sections.
 *
 *  Parameters    : void
 *  Changes       : section_pool, section_memory
 *  Returns       : none
 *
 ******************************************************************************/
void InitialiseSupplementarySectionPool(void)
{
#ifdef CORE_SUPP_SECTION_POOL_USED
#ifdef ENABLE_RAM_ANALYSIS
    memset(supplementary_section_memory, 0, CORE_SUPP_SECTION_POOL_MEMSIZE);
#endif
    MemoryInitialise(&supplementary_section_pool,
                     supplementary_section_memory,
                     CORE_SUPP_SECTION_POOL_MEMSIZE/sizeof(void *),
                     MEMORY_POOL_PROTECTION_METHOD_USE_MUTUAL_EXCLUSION);
#endif /* #ifdef CORE_SUPP_SECTION_POOL_USED */
}

/*******************************************************************************
 *
 *  Function Name : SetNextSection
 *  Description   : first section pointing to second
 *
 *  Parameters    : SECTION *self, SECTION *next
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
static void SetNextSection(SECTION *self, SECTION *next)
{
    self->next = next;
}


/*******************************************************************************
 *
 *  Function Name : GetNextSection
 *  Description   : Get section pointed by the one given as parameter
 *
 *  Parameters    : SECTION *self
 *  Changes       : none
 *  Returns       : SECTION *
 *
 ******************************************************************************/
static SECTION * GetNextSection(SECTION *self)
{
    return (self->next);
}


/*******************************************************************************
 *
 *  Function Name : TestCrcOk
 *  Description   : Test CRC of section given. Xconnection is used to know
 *                  if demux being used has hardware CRC or not.
 *
 *  Parameters    : SECTION *self, XCONNECTION xconnection
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN TestCrcOk(SECTION *self, XCONNECTION xconnection, 
                         BOOLEAN chk_hw_crc_availability )
{
    /* chk_hw_crc_availability is added to maintain the current functionality 
     * as-is & extend this function for other utilisations. 
     * Added during the implementation of FEATURE_NIT_BAT_CACHING.
     * From all the current caller places, pass the value TRUE for
     * backward compatability.
     */
    ULONG CRC;
    SHORT offset;
    ULONG mpeg_crc;
    SHORT crc_data_length;
    UBYTE *addr;


    static const ULONG mask_CRC[] =
    {
        0x00000000L,
        0x04c11db7L,
        0x09823b6eL,
        0x0d4326d9L,
        0x130476dcL,
        0x17c56b6bL,
        0x1a864db2L,
        0x1e475005L,
        0x2608edb8L,
        0x22c9f00fL,
        0x2f8ad6d6L,
        0x2b4bcb61L,
        0x350c9b64L,
        0x31cd86d3L,
        0x3c8ea00aL,
        0x384fbdbdL
    };

    if ( (chk_hw_crc_availability == TRUE ) &&
         ( GetDemuxHwCrcAvailable(xconnection) == TRUE ) )
    {
        return (TRUE);
    }

    self++; /* skip section header */
    addr = (UBYTE *)self;
    offset = 0;
    CRC = 0xffffffffL;
    crc_data_length = (((addr[offset+1] << 8) | addr[offset+2]) & 0xfff) - 1;
    if ((crc_data_length < 8) || (crc_data_length >= 4093))
    {
        return (FALSE); /* failed */
    }
    /* calculate section crc */
    do
    {
        CAL_MCRC(CRC, addr[offset]);
    }
    while (++offset < crc_data_length);
    /* extract section crc */
    mpeg_crc = ((ULONG)addr[crc_data_length] << 24) | ((ULONG)addr[crc_data_length + 1] << 16) |
                ((ULONG)addr[crc_data_length + 2] << 8) | ((ULONG)addr[crc_data_length + 3]);
    /* compare with calculated */
    if ((CRC & 0xffffffffL) != (mpeg_crc & 0xffffffffL))
    {
        return (FALSE);  /* failed */
    }
    else
    {
        return (TRUE);   /* passed */
    }
}


/*******************************************************************************
 *
 *  Function Name : GetVersionNumber
 *  Description   : Get version number of section given
 *
 *  Parameters    : SECTION *self
 *  Changes       : none
 *  Returns       : UBYTE (version number)
 *
 ******************************************************************************/
static UBYTE GetVersionNumber(SECTION *self)
{
    return ((*((UBYTE *)(self + 1) + VERSION_NUMBER_FIELD) >> 1) & 0x1f);
}


/*******************************************************************************
 *
 *  Function Name : GetSectionNumber
 *  Description   : Get section number of section given.
 *
 *  Parameters    : SECTION *self
 *  Changes       : none
 *  Returns       : UBYTE (section number)
 *
 ******************************************************************************/
static UBYTE GetSectionNumber(SECTION *self)
{
    return (*((UBYTE *)(self + 1) + SECTION_NUMBER_FIELD));
}


/*******************************************************************************
 *
 *  Function Name : GetLastSectionNumber
 *  Description   : Get last section number of section given.
 *
 *  Parameters    : SECTION *self
 *  Changes       : none
 *  Returns       : UBYTE (last section number)
 *
 ******************************************************************************/
static UBYTE GetLastSectionNumber(SECTION *self)
{
    return (*((UBYTE *)(self + 1) + LAST_SECTION_NUMBER_FIELD));
}


/*******************************************************************************
 *
 *  Function Name : GetSectionData
 *  Description   : Returns a pointer where section data starts.
 *
 *  Parameters    : SECTION *self
 *  Changes       : none
 *  Returns       : UBYTE*
 *
 ******************************************************************************/
static UBYTE * GetSectionData(SECTION *self)
{
    return ((UBYTE *)(self + 1));
}

/*******************************************************************************
 *
 *  Function Name : GetSectionExtensions
 *  Description   : Get extensions from the section depending on the mask
 *
 *  Parameters    : SUB_TABLE *self, TID_EXTENSIONS *tid_extensions
 *  Changes       : st_extensions
 *  Returns       : none
 *
 ******************************************************************************/
static void GetSectionExtensions(TID_EXTENSIONS *st_extensions, SECTION *self)
{
    UBYTE *sec_data = (*self->class->GetSectionData)(self);

    /*lint -e616*/  /*Since this switch doesn't require break, we can supress PCLint*/
    switch(st_extensions->sub_table_id_mask)
    {
        case EXTENSIONS_123:
                st_extensions->table_id_extension_3  = (USHORT)((sec_data[EXTENSION_3_FIELD_1] * BYTE_OFFSET) + sec_data[EXTENSION_3_FIELD_2]);

        case EXTENSIONS_12:
                st_extensions->table_id_extension_2  = (USHORT)((sec_data[EXTENSION_2_FIELD_1] * BYTE_OFFSET) + sec_data[EXTENSION_2_FIELD_2]);

        case EXTENSIONS_1:
                st_extensions->table_id_extension_1 = (USHORT)((sec_data[EXTENSION_1_FIELD_1] * BYTE_OFFSET) + sec_data[EXTENSION_1_FIELD_2]);
          break;

        case EXTENSIONS_NONE:

        default:
          break;
      /*lint -e616*/
    }
}

/*******************************************************************************
 *
 *  Function Name : FreeSectionBuffer
 *  Description   : Post message to section memory manager (smem) saying the
 *                  memory area to be freed. It is calle when the Drivers want
 *                  to free a section and also from the subtable methods if
 *                  the section has been already passed to the Core.
 *
 *  Parameters    : TAG section
 *  Changes       : section memory
 *  Returns       : USHORT (OS_STATUS)
 *
 ******************************************************************************/
USHORT FreeSectionBuffer (TAG section)
{
    MFR_PL_FREE_BUFFER pl_buffer;
    BOOLEAN pool_found = FALSE;
    HDI_STATUS hdi_status = OK;

    /* Find which section pool this section belongs */
/*CQ 899281 */
    if((section >= (TAG)section_pool.pool_bottom) && (section < (TAG)section_pool.pool_top))
    {
        pl_buffer.pool = &section_pool;
        pool_found = TRUE;
    }
#ifdef CORE_SUPP_SECTION_POOL_USED

/*CQ 899281 */

    else if ((section >= (TAG)supplementary_section_pool.pool_bottom) && (section < (TAG)supplementary_section_pool.pool_top))
    {
        pl_buffer.pool = &supplementary_section_pool;
        pool_found = TRUE;
    }
#endif /* #ifdef CORE_SUPP_SECTION_POOL_USED */
    else
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"FreeSectionBuffer","Invalid Section pointer [0x%X]", section));
    }

    if(TRUE == pool_found)
    {
        pl_buffer.buffer_tag = section;

        if (OSQPostPayload(MFR_EV_QUEUE,
                        MFR_EV_FREE_BUFFER,
                        &pl_buffer,
                        sizeof(MFR_PL_FREE_BUFFER))!=OS_NO_ERR)
        {
            MemoryFreeOnFailure(pl_buffer.pool, pl_buffer.buffer_tag);
        }
    }
    else
    {
        hdi_status = NOT_OK;
    }

    return hdi_status;
}

/*******************************************************************************
 *
 *  Function Name : COREFreeSectionBuffer
 *  Description   : Called by the drivers to free a section buffer if an
 *                  acquisition request is cancelled by the Core at any time.
 *
 *  Parameters    : TAG section
 *  Changes       : section memory
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS COREFreeSectionBuffer(TAG section)
{
    return ((HDI_STATUS) FreeSectionBuffer(section));
}

/*******************************************************************************
 *
 *  Function Name : GetSectionBuffer
 *  Description   : Allocates the section memory from the given memory pool.
 *
 *  Parameters    : MEMORY_POOL *section_memory_pool, USHORT section_size, UBYTE **section_data, TAG *section
 *  Changes       : Section Memory
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
static HDI_STATUS GetSectionBuffer(MEMORY_POOL *section_memory_pool, USHORT section_size, UBYTE **section_data, TAG *section)
{
    USHORT buffer_size;
    SECTION *new_section;
    HDI_STATUS status = OK;

    buffer_size = section_size + sizeof(SECTION) - sizeof(MEM_HEADER);

    if ((new_section = (SECTION *)MemoryAllocate(section_memory_pool, buffer_size)) != NULL)
    {
        new_section->next = NULL;
        new_section->class = &section_class;
        *section = new_section;
        *section_data = GetSectionData(new_section);
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSectionBuffer", "FAIL to alloc %u", buffer_size));
        status = BUFFER_NOT_AVAILABLE;
    }

    return(status);
}



/*******************************************************************************
 *
 *  Function Name : COREGetSectionBuffer
 *  Description   : Called by the drivers to request a buffer to store a
 *                  section requested by the Core.
 *
 *  Parameters    : USHORT section_size, UBYTE **section_data, TAG *section
 *  Changes       : Section Memory
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS COREGetSectionBuffer(USHORT section_size, UBYTE **section_data, TAG *section)
{
    HDI_STATUS status;

    status = GetSectionBuffer(&section_pool, section_size, section_data, section);

    if(status != OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "COREGetSectionBuffer", "FAIL to alloc %u", section_size));
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetSupplementarySectionBuffer
 *  Description   : Called by the core to request a buffer to store supplementary
 *                  section.
 *
 *  Parameters    : USHORT section_size, UBYTE **section_data, TAG *section
 *  Changes       : Section Memory
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS GetSupplementarySectionBuffer(USHORT section_size, UBYTE **section_data, TAG *section)
{
    HDI_STATUS status = NOT_OK;
#ifdef CORE_SUPP_SECTION_POOL_USED
    status = GetSectionBuffer(&supplementary_section_pool, section_size, section_data, section);

    if(status != OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSupplementarySectionBuffer", "FAIL to alloc %u", section_size));
    }
#endif /* #ifdef CORE_SUPP_SECTION_POOL_USED */
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetFreeSectionMemoryStat
 *  Description   : Get memory left in the section pool for debug purpose only.
 *
 *  Parameters    : void
 *  Changes       : none
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG GetFreeSectionMemoryStat (void)
{
    MEM_HEADER *pp = NULL;
    ULONG memory_left = MEMSIZE;

    pp=(MEM_HEADER *)section_pool.pool_key;

    if (pp != NULL )
        memory_left = MemoryLeft(pp);

    return memory_left;
}

#ifdef ENABLE_RAM_ANALYSIS
void Section_PoolBreakup (void)
{
    MEM_ANALYSIS_LOG(("\n======================= MEMSIZE :: %d bytes===========\n",MEMSIZE));
    MEM_ANALYSIS_LOG(("\n DBM_STORAGE_DVB_SECTIONS                 :   %d kbytes\n",DBM_STORAGE_DVB_SECTIONS));
    MEM_ANALYSIS_LOG(("\n DBM_STORAGE_AIT_SECTIONS                 :   %d kbytes\n",DBM_STORAGE_AIT_SECTIONS));
    MEM_ANALYSIS_LOG(("\n DBM_STORAGE_DSMCC_SECTIONS               :   %d kbytes\n",DBM_STORAGE_DSMCC_SECTIONS));
    MEM_ANALYSIS_LOG(("\n DBM_STORAGE_PSI_SECTIONS                 :   %d kbytes\n",DBM_STORAGE_PSI_SECTIONS));
    MEM_ANALYSIS_LOG(("\n SECTION_BUF_INCREASE                     :   %d kbytes\n",SECTION_BUF_INCREASE));
    MEM_ANALYSIS_LOG(("\n DBM_STORAGE_MHC_SECTIONS                 :   %d kbytes\n",DBM_STORAGE_MHC_SECTIONS));
    MEM_ANALYSIS_LOG(("\n PMT_CACHING_SECTION_POOL_MEMSIZE         :   %d kbytes\n",PMT_CACHING_SECTION_POOL_MEMSIZE));
}
#endif
