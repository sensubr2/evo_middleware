/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  DB Manager / Si Enquiry
*  File Name           :  dbconfig.h
*  Author              :  Ian Parsons
*  Originated          :  17/06/97 16:31:03
*
*  Description         : Keeps the memory configuration parameters for
*                      : dbman & sienq
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.25  $$Author:   ravis  $$Date:   May 16 2007 19:33:58  $
*
******************************************************************************/
#ifndef _DBCONFIG_HEADER_
#define _DBCONFIG_HEADER_

/*
 * NOTE:
 *
 * This defines in this will need tuning dependant on the amount of ram avaibale and
 * the expected schedule size and depths
 *
 * For current distribution & sizes refer to syops6.doc V3.3
 *
 * All values multiplied by 1024 for kilobyte and word alignment
 *
 * The minimum values for these settings are...
 */


/* Note: the minimum values for these settings are...
 *
 * DBM_STORAGE_DVB_SECTIONS    80
 *
 * should be able to reduce EIT_MAX_CMM_MEM_USAGE
 * to whatever you like - not tested below 50k though
 *
 * If you need more space (and you really shouldn't)
 * you can reduce the heap.c size but this will
 * effect JavaScript memory allocation
 */


#define DIS_AVE_EVENTS_PER_DAY (30) /* Average Event Length 48 minutes */

/* Moved from freelist.h to make accessibility easier for RAM allocation decisions */
#define NUM_OF_EIT_REF_SUB_TABLES (48) /* NVOD Reference Services*/


/* NUM_OF_EIT_SC_SUB_TABLES needs to be divisible by 4 */
#if !defined(NUM_OF_EIT_SC_SUB_TABLES)

/*
 * A sub table is for 4 days of schedule per service. 8 days of schedule
 * deapth for 300 services it is (300 * 2) = 600
 */
#define NUM_OF_EIT_SC_SUB_TABLES    (600)

#endif /* !defined(NUM_OF_EIT_SC_SUB_TABLES) */

#ifdef SKEVT_B_SCHEDULE
/*SKEVTB Schedule is broadcasted in 4 sub-tables (A0 to A3) in a day. 
We request only the sub-table A0 by using a mask field 0xFC. 
Thus we receive all the four sub-tables.
Hence number of subtables are defined as one here*/
#define NUM_OF_SKEVT_B_SUB_TABLES (1)
#else
#define NUM_OF_SKEVT_B_SUB_TABLES (0)
#endif /*SKEVT_B_SCHEDULE*/

#ifdef NORTH_AMERICAN_CABLE
/* For US Cable we can have > 32 transport streams due to the number of analogue channels */
#define NUM_OF_SDT_SUB_TABLES               (135)      /* Supports up to 256 Transport streams */
#else
#ifndef MAX_SDT_SUB_TABLES
#define NUM_OF_SDT_SUB_TABLES               (32)        /* Supports up to 32 Transport streams */
#else
#define NUM_OF_SDT_SUB_TABLES               (MAX_SDT_SUB_TABLES)
#endif
#endif

#ifdef EITSC_FAST_LOAD
    #define SECTION_BUF_INCREASE        (100)
    #define HUFF_MAN_NO_QUEUE
#else
    #define SECTION_BUF_INCREASE        (0)
#endif

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
#ifdef CORE_CONFIG_MAX_EIT_PFO_SUB_TABLES
#define MAX_EIT_PFO_SUB_TABLES              (CORE_CONFIG_MAX_EIT_PFO_SUB_TABLES)
#define NUM_OF_EIT_PFO_SUB_TABLES           (MAX_EIT_PFO_SUB_TABLES + 2)/*Two global subtables added*/
#else
#error " Should define the CORE_CONFIG_MAX_EIT_PFO_SUB_TABLES for those projects which are using ENABLE_EITPF_OTHERS_SUPPORT feature!!"
#endif /* CORE_CONFIG_MAX_EIT_PFO_SUB_TABLES */
#else
#define NUM_OF_EIT_PFO_SUB_TABLES           (0)
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef ENABLE_MHC_SUPPORT
#ifndef DBM_STORAGE_MHC_SECTIONS

/*
 * 3 demuxes(1 live and 2 recording), each demux maximum 5 filters, each filter 20 K
 * 20 K is based on 5 section buffers with size 4 K, by assumption maximum 5 section
 * buffers can be there with out freeing (May be we need to check writing to DISK case and decide correctly)
 * 3 * 5 * 20 = 300
 */
#define DBM_STORAGE_MHC_SECTIONS (300)
#endif
#else
#define DBM_STORAGE_MHC_SECTIONS (0)
#endif

#ifdef HBBTV_AIT_SUPPORT

#ifndef DBM_STORAGE_AIT_SECTIONS
#define DBM_STORAGE_AIT_SECTIONS (256) /* 256K */
#endif /* !defined(DBM_STORAGE_AIT_SECTIONS) */

#else

#define DBM_STORAGE_AIT_SECTIONS (0) /* 256K */

#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_PMT_CACHING_SUPPORT
    #ifndef CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE
        #error "Must define CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE for the projects using FEATURE_CORE_CONFIG_ENABLE_PMT_CACHING_SUPPORT"
    #else
        /*
         * Projects need to define proper value for CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE,if it's using PMT caching feature.
         * PMT section size is approximately considered as 512bytes and memory for PMT caching feature is calculated.
         */
        #define MEMORY_FOR_MAX_NUM_OF_PMT_TO_CACHE_IN_BYTES    (CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE * 512UL)
        #define PMT_CACHING_SECTION_POOL_MEMSIZE    (MEMORY_FOR_MAX_NUM_OF_PMT_TO_CACHE_IN_BYTES / 1024)
    #endif /* !CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE */
#else
    #define PMT_CACHING_SECTION_POOL_MEMSIZE    (0)
#endif /* ENABLE_PMT_CACHING_SUPPORT */


/*
 * DO NOT CHANGE THIS.
 * Required section pool size for PSI tables is 64K
 */
#define DBM_STORAGE_PSI_SECTIONS   (64)  /* 64K  */

/*
 * If we are using DEBUG & STB_MINIMAL_RAM_USAGE then use 80 else 320.
 * In total DVB section memory, 64k is allocated for PSI tables.
 * and rest is used for DSMCC and other tables.
 */
#if defined(DEBUG) && defined(STB_MINIMAL_RAM_USAGE)
#ifdef ENABLE_RAM_ANALYSIS
#error..defined(DEBUG) && defined(STB_MINIMAL_RAM_USAGE)
#endif

#define DBM_STORAGE_DVB_SECTIONS   (80 + SECTION_BUF_INCREASE + DBM_STORAGE_MHC_SECTIONS + DBM_STORAGE_AIT_SECTIONS + PMT_CACHING_SECTION_POOL_MEMSIZE) /* Cannot be less than 64K */
#define DBM_STORAGE_DSMCC_SECTIONS (DBM_STORAGE_DVB_SECTIONS - DBM_STORAGE_PSI_SECTIONS)

#else /* !(defined(DEBUG) && defined(STB_MINIMAL_RAM_USAGE)) */

#if !defined(DBM_STORAGE_DSMCC_SECTIONS)
#define DBM_STORAGE_DSMCC_SECTIONS (190) /* 190K */
#endif /* !defined(DBM_STORAGE_DSMCC_SECTIONS) */


#define DBM_STORAGE_DVB_SECTIONS  (DBM_STORAGE_AIT_SECTIONS + DBM_STORAGE_DSMCC_SECTIONS + DBM_STORAGE_PSI_SECTIONS + SECTION_BUF_INCREASE + DBM_STORAGE_MHC_SECTIONS + PMT_CACHING_SECTION_POOL_MEMSIZE)


#endif /* defined(DEBUG) && defined(STB_MINIMAL_RAM_USAGE) */

/*
     Use these values only when not specified in build options.
    Please specify in your build option if you need more CMM memory.

     In order of priority.

1. If DEBUG -> 100
2. If STB_MINIMAL_RAM_USAGE -> (180)
3. DRAMSpace <= 0x200000 -> (960)    #Special case for only 2 MB RAM #
4. DRAMSpace > 0x2000000 -> (4500)   #Special case for only > 32 MB RAM #
5. If Fonts used -> (2660)           #Default case for normal PRODUCT build - 8 days, 200 services#
6. If nothing specified -> (2760)    #Default case for normal PRODUCT build - 8 days, 200 services#

*/
#if !defined (EIT_MAX_CMM_MEM_USAGE)

#ifdef DEBUG
#define EIT_MAX_CMM_MEM_USAGE     (100)
#elif defined(STB_MINIMAL_RAM_USAGE)
#define EIT_MAX_CMM_MEM_USAGE     (180)
#elif (DRAMSpace <= 0x200000)
#define EIT_MAX_CMM_MEM_USAGE     (960)
#elif (DRAMSpace > 0x2000000)
#define EIT_MAX_CMM_MEM_USAGE     (4500)
#elif defined (FONTFUSION_USED) || defined ( BORAZONEFONT_USED ) || defined (SINOTYPEFONT_USED)
#define EIT_MAX_CMM_MEM_USAGE     (2660)
#else
#define EIT_MAX_CMM_MEM_USAGE     (2760)
#endif

#endif

#define EIT_MAX_CMM_MEM_BYTES ((ULONG)1024*(ULONG)EIT_MAX_CMM_MEM_USAGE)/* See above */

#define HOME_NETWORK_SCAN_NO_TABLES   (0X00)
#define HOME_NETWORK_SCAN_BAT               (0X01)
#define HOME_NETWORK_SCAN_NIT               (0X02)
#define HOME_NETWORK_SCAN_SDTA            (0X04)
#define HOME_NETWORK_SCAN_TVCT             (0x08)
#define HOME_NETWORK_SCAN_PAT               (0x10)

#if !defined (SELECT_HOME_NETWORK_SCAN_TABLES)
#define SELECT_HOME_NETWORK_SCAN_TABLES    (HOME_NETWORK_SCAN_SDTA)
#endif

#endif /* _DBCONFIG_HEADER_ */

