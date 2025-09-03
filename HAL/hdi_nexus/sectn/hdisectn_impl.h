/****************************************************************************
 *   Copyright (c) 2005-2010, Broadcom Corporation
 *   All Rights Reserved
 *   Confidential Property of Broadcom Corporation
 *
 *   THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *   AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *   EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *	Module Description:
 *
 *	Revision History:
 *
 *	$brcm_Log: /HDI/Hdi_4/sectn/hdisectn_impl.h $
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   4/26/10 4:59p ksk
 * CSP310969: Check pes_data_filter_id at BCMDeallocatePesFilterXt()
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/1   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 *
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/3   9/15/08 1:19p agadre
 * CSP175308: Update function definitions.
 *
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/2   9/4/08 11:08a agadre
 * CSP175308: Update function declarations.
 *
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/1   8/29/08 2:23p agadre
 * CSP175308:
 *
 * cnovak_97454_NDS_HDI4/4   2/26/08 12:34p cnovak
 * CSP155088: Replace BCMSectnUnRoute() with BCMSectnGetActiveFilters().
 *
 * cnovak_97454_NDS_HDI4/3   9/25/07 12:57p cnovak
 * CSP114980: Reworking demux and sectn to get some separation.
 *
 * cnovak_97454_NDS_HDI4/2   9/23/07 4:49p cnovak
 * CSP114980: Check point. Initial development.
 *
 ***************************************************************************/

#ifndef _HDI_SECTION_FILTER_IMPLEMENTATION_
#define _HDI_SECTION_FILTER_IMPLEMENTATION_

#include "type.h"		/* DEVICE_NO */
#include "hditype.h"	/* HDI_STATUS */

#include "hdidemux_impl.h"

#include "nexus_core_utils.h"
#include "nexus_pid_channel.h"
#include "nexus_message.h"

#include "hdisectn.h"
#include "hdievent.h"

typedef struct tPesFilter
{
	NEXUS_MessageHandle		hMessage;
	NEXUS_PidChannelHandle 	hPidChannel;

	void					*pBuffer;
	bool					FilterAllocated;	/* Means that HDIAllocatePesFilterXt was called */
	bool					FilterUsed;

	USHORT					FilterId;
	USHORT					FilterQualifier;
	uint16_t				Pid;

	XCONNECTION				Xconn;
	DEVICE_NO 				DemuxNum;

} tPesFilter;

/* Macros and definitions */
#define cMaxMsgSize                 4096
#define cMaxPsiSectionFilters       DEMUX_NUM_OF_SUPPORTED_SECTION_FILTERS
#define cNumPreallocatedBuffers     cMaxPsiSectionFilters
#define cPsiBufferSize              0x4000							/* 16k */
#define cPesBufferSize              0x10000 						/* 64k */
#define cMaxMsgWaitingQ             (cMaxPsiSectionFilters * 4)

#define cMaxPesFilters              5
#define cTeletextFilterId           (cMaxPesFilters - 1) /* Last filter ID for teletxt */

#define PES_SECTION_MAXSIZE			0xFFFF

/*TTX SECTION RETRY = 2 will be enough if there is no problem from nexus or PI*/
#define PES_SECTION_RETRY					0x10
#define PES_SECTION_MORE_AVAILABLE_RETRY	0x10

#define PES_PCKT_LEN_MSB_POS  		4
#define PES_PCKT_LEN_LSB_POS  		5
#define PES_PCKT_HDR_LENGTH   		6
#define PES_PRIVATE_STREAM1  		0xBD

#include "blst_list.h"
#include "blst_squeue.h"

typedef struct tPsiSectionFilter
{
    NEXUS_MessageHandle     hMessage;
    NEXUS_PidChannelHandle  hPidChannel;

    ACQUISITION_PARAMS  	AcqParams;
    SUB_TABLE_PARAMS    	SubTableParams;

    bool                	FilterUsed;
    TAG                 	RequestTag;
    TAG                 	AcqTag;
    XCONNECTION         	Xconn;
    USHORT              	EventQualifier;
    USHORT              	pid;

} tPsiSectionFilter;

typedef enum eMsgErrorType
{
    eMsgErrorType_PsiLength,
    eMsgErrorType_Crc,
    eMsgErrorType_Overflow,
    eMsgErrorType_PesLength,

} eMsgErrorType;

typedef struct SectionFilterList
{
    tPsiSectionFilter	psiSectionFilterList[cMaxPsiSectionFilters];

} SectionFilterList;

#include "bstd.h"
#include "type.h"
#include "bkni.h"

#include "hdidemux_impl.h"
#include "hdisectn_impl.h"
#include "bspcfg.h"
#include "bcmtaskpriority.h"

#include "nexus_platform.h"
#include "nexus_message.h"
#include "nexus_memory.h"
#include "nexus_parser_band.h"

typedef struct HDISECTN_Context
{
    BKNI_MutexHandle	hFilterMutex;
    BKNI_MutexHandle    hPesFilterMutex;
    uint32_t            gAcqTag;

} HDISECTN_Context;

HDI_STATUS SECTN_Init(void);

HDI_STATUS AllocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter);

HDI_STATUS DisablePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter);

HDI_STATUS DeallocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter);

HDI_STATUS SectnGetActiveFilters(DEVICE_NO demux_no, ULONG * pSectnFilters, ULONG * pDataFilters);

HDI_STATUS ConfigurePesFilterXt(DEVICE_NO	device_no,
									UBYTE		pes_data_filter_id,
									USHORT 		filter_qualifier,
									USHORT 		pid,
									void 		*callback,
									void		*context,
									int 		param,
									BOOLEAN		IsTeletextFilter);

HDI_STATUS AllocateTeltextFilter(DEVICE_NO device_no);

HDI_STATUS ConfigureTeltextFilter(DEVICE_NO				device_no,
										USHORT 			pid,
										DEMUX_Callback 	callback,
										void			*context,
										int				param);

HDI_STATUS DeallocateTeletextFilterXt(DEVICE_NO device_no);

#endif /* !defined( _HDI_SECTION_FILTER_IMPLEMENTATION_ ) */

