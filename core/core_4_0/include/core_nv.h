/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  NVRAM Interface
*  File Name           :  core_nv.h
*  Author              :  Leslie Durn
*  Originated          :  1-Feb-1996
*
*  Description         :  Handles most NVRAM functions
*
******************************************************************************/
/****  Modification History                                           ****/
/****  --------------------                                           ****/
/****  $Id: core_nv.h 1.20 1995/05/25 13:44:27 ROGERS_P Exp $         ****/
/****  $Log:   //VMPDBs/Core/archives/core_4_0/include/core_nv.h_v  $
 *
 *    Rev 1.4   Jun 23 2010 19:51:14   KaruppaiyaK
 * CQ: 629057-To avoid unnecessary NVRAM write
 * Wrapper function added to make compatibilty betwen old & new.
 *
 *    Rev 1.3   Aug 23 2006 19:51:14   bharathirajak
 * CQ: 106581
 * Core internal APIs are updated to support NVRAM manager
 *
 *    Rev 1.2   08 Mar 2001 14:53:40   DUPLOCKP
 * Removed all MACRO definitions and function prototypes associated
 * with the allocation and management of NVRAM for email, PPV and
 * CA.
 *
 *    Rev 1.1   Nov 07 1996 09:27:08   COLLYERM
 * word "packed" removed from "packed"
 * enums.  [Currently commented out
 * anyway].
 *
 *    Rev 1.0   Oct 07 1996 11:01:02   ERTLM
 *
 *
 *    Rev 1.1   Apr 04 1996 09:48:54   WALTOND
 * changed verifier NVRAM access from
 * #define position and size to
 * dynamic function
 *
 *    Rev 1.0   Mar 18 1996 16:57:38   WALTOND
 *
 *
 *    Rev 1.4   Mar 15 1996 18:07:54   DURNL
 * UpdateNvramFile() changed to return UBYTE (number of slots allocated)
 *
 *    Rev 1.3   Mar 06 1996 09:32:22   DURNL
 * Nvram filing details chnaged to static data rather than stored in nvram
 *
 *    Rev 1.2   Feb 02 1996 14:23:22   DURNL
 * NVRAM dynamic storage system implemented.
 *
 *    Rev 1.1   Jan 22 1996 13:33:58   FRANKSA
 * added missing semicolon to structure definition
 *
 *    Rev 1.0   Jan 18 1996 11:03:46   FRANKSA
 * first entry into chaned pvcs structure
 *
 *    Rev 1.0   Aug 24 1995 11:50:30   WALTOND
 *
 * Revision 1.20  1995/05/25  13:44:27  ROGERS_P
 * Changed UIF_MTX_PL_UHF_CHANNEL to SYS_MTX_PL_UHF_CHANNEL as message is sent via system task
 *
 * Revision 1.19  1995/05/24  22:14:45  phil
 * added mute functionality
 *
 * Revision 1.18  1995/05/12  14:01:12  Leslie_Durn
 * added uhf channel payload
 *
 * Revision 1.17  1995/04/27  15:09:43  Leslie_Durn
 * *** empty log message ***
 *
 * Revision 1.16  1995/03/10  16:08:43  Leslie_Durn
 * *** empty log message ***
 *
 * Revision 1.15  1995/03/07  16:40:45  Leslie_Durn
 * alarm relay payload added
 *
 * Revision 1.14  1995/02/17  22:57:24  Leslie_Durn
 * global tuner settings removed
 *
 * Revision 1.13  1995/02/17  14:16:29  jon
 * Removed reference to CA_NVRAM space
 *
 * Revision 1.12  1995/02/13  19:15:10  cunningham_j
 * removed definitions for PAL_I and NTSC_M, now in system task
 *
 * Revision 1.11  1995/02/07  21:19:54  Leslie_Durn
 * spectrum inversion changed to boolean
 *
 * Revision 1.10  1995/02/07  19:28:01  Leslie_Durn
 * *** empty log message ***
 *
 * Revision 1.9  1995/02/03  22:40:17  Leslie_Durn
 * minor update
 *                                                               ****/
/****  10/10/94 10:22:18 - v1.0    - Initial version.                 ****/
/****                                                                 ****/
/*************************************************************************/
/*************************************************************************/

#ifndef CORE_NV_HEADER
#define CORE_NV_HEADER

#if !defined(CORE_NV_HEADER)
/* included, if not available */
typedef USHORT STATUS;

typedef enum boolean {
    FALSE = 0,
    TRUE  = 1
} BOOLEAN;

#endif

#ifdef NVRAM_MANAGER_SUPPORTED


void CORE_InitNvramManager(void);

STATUS CORE_RequestNvram(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes);
STATUS CORE_ReadNvram (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length,void *data_addr);
STATUS CORE_WriteNvram (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length,  void *data_addr);
STATUS CORE_ResizeNvram(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes); /* Need of APIs in doubt; need to be discussed */
HDI_STATUS CORESetNumNvramBytes(USHORT num_nvram_bytes);
HDI_STATUS CORESetNumNvramBytesXt(ULONG num_nvram_bytes);
ULONG CORE_CalculateNVRAMAreaChecksum(NVRAM_AREA_TYPE nvram_area_type); /* Need of APIs in doubt; need to be discussed */
ULONG CORE_CalculateNVRAMBlockChecksum(ULONG offset, ULONG addr,ULONG length); /* Need of APIs in doubt; need to be discussed */
void CORE_RemoveNVRAMArea(void); /* To remove unwanted NVRAM area */


#else

typedef struct {
    USHORT  start;
    USHORT  size;
    USHORT  no_of_slots;
    USHORT  slot_size;
} NVM_FILE;

#define empty_file {NVM_FILE_START, (USHORT)0x0000, (USHORT)0x0000, (USHORT)0x0000}

typedef struct {
    DELIVERY_DESC   delivery_desc;
    SERVICE_REF     service_ref;
} NVM_FAV_SLOT;

UBYTE UpdateNvramFile( NVM_FILE *file, USHORT number, USHORT size);


STATUS FavChSaveServiceReference( UBYTE channel, SERVICE_REF *service);
STATUS FavChRecallServiceReference( UBYTE channel, SERVICE_REF *service);
STATUS FavChSaveDeliveryDescriptor( UBYTE channel, DELIVERY_DESC *delivery_desc);
STATUS FavChRecallDeliveryDescriptor( UBYTE channel, DELIVERY_DESC *delivery_desc);

#endif /* NVRAM_MANAGER_SUPPORTED */

#if defined (ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT) || defined (ENABLE_NVM_DEBUG_PROFILE)

#define MAX_NVRAM_AREA_TYPE                 ( 23 )

/* NVRam corruption status bitmasks */
#define NVM_CLEAR_CORRUPTION_BIT            ( 0X7FFFFFFF )

#define NVM_FILE_KEY_OFFSET_EXT             ( NVRAM_MANAGER_DATA_SIZE - sizeof(ULONG) )
#define NVM_FILE_KEY_CHECK_SUM_OFFSET_EXT   ( NVM_FILE_KEY_OFFSET_EXT - sizeof(ULONG) )
#define NVM_FILE_START_OFFSET_EXT           ( NVM_FILE_KEY_CHECK_SUM_OFFSET_EXT - sizeof(ULONG) )
#define CORE_AREA_CHECKSUM_OFFSET_EXT       ( NVM_FILE_START_OFFSET_EXT - sizeof(ULONG) )
#define NVM_USED_OFFSET_EXT                 ( CORE_AREA_CHECKSUM_OFFSET_EXT - sizeof(ULONG) )
#define SIGNATURE_HARD_CODED                ( 0xDEADBEEF )

typedef struct nvm_file_ext
{
  ULONG  start;
  ULONG  size;
  USHORT checksum;
} NVM_FILE_EXT;

typedef struct
{
  ULONG  start;
  ULONG  size;
  USHORT checksum;
  USHORT dummy;
} NVM_FILE_HEADER_LONG;

static  STATUS   NVM_HandleRollBack(void);
static  ULONG    NVM_CalculateCompAreaChecksum(USHORT offset,  USHORT length);
static  BOOLEAN  NVM_ScanNvmHeaderCorruption(void * common_nvm_file_ext, ULONG nvm_file_start, ULONG nvm_used);
static  void     NVM_SortFileList(void *file, UBYTE file_length);
static  STATUS   NVM_CalculateKeyCheckSum(ULONG* nvm_key_checksum);

#endif /* ENABLE_EXTENDED_TO_LEGACY_NVRAM_ROLLBACK_SUPPORT */

#ifdef ENABLE_NVM_DEBUG_PROFILE
/* data struct that profiles NVRAM write access */
typedef struct tag_NVM_PROFILER
{
    ULONG write_executed;           /* no. of time HDI nvm write executed */
    ULONG write_ignored;            /* no. of duplicate HDI calls ignored */
    ULONG write_buffer_length;      /* total length of buffer used to write in all write calls */
    USHORT write_time_total;        /* total time for all write calls */
    USHORT write_time_hdi;          /* total time for all HDI write calls */

    ULONG read_executed;            /* no. of time HDI nvm read called */
    ULONG read_ignored;             /* no. of duplicate HDI calls ignored */
    ULONG read_buffer_length;       /* total length of buffer used to read in all write calls */
    USHORT read_time;               /* total time for all read calls */

}NVM_PROFILER;

typedef struct tag_NVM_EPG_PROFILER
{
     USHORT read_calls,write_calls;
     char area_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR];
}NVM_EPG_PROFILER;

typedef enum
{
    READ = 1,
    WRITE = 2
}NVM_OPERATION_TYPE;
#endif /* ENABLE_NVM_DEBUG_PROFILE */

USHORT FavChGetPrivateLength( void);
UBYTE  FavChGetNumberChannels( void);

STATUS FavChReadNvram( UBYTE channel, UBYTE offset, UBYTE length, void *data);
STATUS FavChWriteNvram( UBYTE channel, UBYTE offset, UBYTE length, void *data);

STATUS FavChWritePrivate( UBYTE channel, USHORT offset, USHORT length, void *data);
STATUS FavChReadPrivate( UBYTE channel, USHORT offset, USHORT length, void *data);

void NCIEraseNdsNvram( UBYTE value);

STATUS NVM_WriteDataToCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p);
STATUS NVM_ReadDataFromCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p);

STATUS NVM_ReadNvramWrapper(ULONG offset, ULONG length, UBYTE *data_p);
STATUS NVM_WriteNvramWrapper(ULONG offset, ULONG length, UBYTE *data_p);
void NVM_SetNVRAMMode(BOOLEAN mode);
BOOLEAN NVM_GetNVRAMMode(void);

#if (defined (NVRAM_MANAGER_SUPPORTED) && defined (ENABLE_NVRAM_CUNIT_TEST))
void TestFunc_ReadNvmManagerContent(void);
void TestFunc_WriteNvmManagerContent(void);
void TestFunc_ReadWordFromNVRAM(ULONG offset, ULONG* data_read);
void TestFunc_WriteWordToNVRAM(ULONG offset, ULONG* data_write);
void TestFunc_PrintExtNvmManagerContent(void);
void TestFunc_PrintLegacyNvmManagerContent(void);
void TestFunc_PrintCorruptedListContent(void);
void TestFunc_PrintUnCorruptedListContent(void);
void TestFunc_CorruptCommonNvmFiles(void);
STATUS TestFunc_WrapStoreCommonNvmFile(NVRAM_AREA_TYPE nvm_area_type);
STATUS TestFunc_WrapCalcKeyCheckSumWrite(BOOLEAN write_key, BOOLEAN write_checksum, ULONG* nvm_key_checksum);
USHORT TestFunc_WrapCalcStartSizeCheckSum(UBYTE* start, UBYTE* size);
void TestFunc_ExtendedResizeCheckSumValues(BOOLEAN state);
void TestFunc_LegacyResizeCheckSumValues(BOOLEAN state);
#endif /* (defined (NVRAM_MANAGER_SUPPORTED) && defined (ENABLE_NVRAM_CUNIT_TEST)) */

#ifdef ENABLE_NVM_DEBUG_PROFILE
STATUS Profiler_NVM_SortFileList(void *file, UBYTE file_length);
void CheckLegacyBoxCorruption(void);
void ProfilerPrintLegacyNvmManagerContent(void);
void NVMProfilingUpdateEPGArea(NVM_OPERATION_TYPE operation, const UBYTE * field_name);
void NVMProfilingPrintEPGArea(void);
void NVMProfilerPrint(void);
void NVMProfilerReset(void);
#endif

#endif /* CORE_NV_HEADER */
