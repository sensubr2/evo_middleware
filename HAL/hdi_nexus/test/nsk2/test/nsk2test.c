/******************************************************************************
 *    (c)2008 Broadcom Corporation
 *
 * This program is the proprietary software of Broadcom Corporation and/or its licensors,
 * and may only be used, duplicated, modified or distributed pursuant to the terms and
 * conditions of a separate, written license agreement executed between you and Broadcom
 * (an "Authorized License").  Except as set forth in an Authorized License, Broadcom grants
 * no license (express or implied), right to use, or waiver of any kind with respect to the
 * Software, and Broadcom expressly reserves all rights in and to the Software and all
 * intellectual property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU
 * HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY
 * NOTIFY BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1.     This program, including its structure, sequence and organization, constitutes the valuable trade
 * secrets of Broadcom, and you shall use all reasonable efforts to protect the confidentiality thereof,
 * and to use this information only in connection with your use of Broadcom integrated circuit products.
 *
 * 2.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 * AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 * WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH RESPECT TO
 * THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL IMPLIED WARRANTIES
 * OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE,
 * LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION
 * OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF
 * USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR ITS
 * LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL, INDIRECT, OR
 * EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY RELATING TO YOUR
 * USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM HAS BEEN ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT
 * ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE
 * LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF
 * ANY LIMITED REMEDY.
 *
 * $brcm_Workfile: smartcard.c $
 * $brcm_Revision: 3 $
 * $brcm_Date: 8/5/08 1:13p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /nexus/examples/smartcard.c $
 * 
 * 3   8/5/08 1:13p erickson
 * PR45361: fix c89 build
 * 
 * 2   5/30/08 12:45p erickson
 * PR40034: allow non-smartcard to compile
 *
 * 1   5/29/08 5:24p vishk
 * PR 40034: Develop Nexus Smartcard Interface/Module.
 *
 *****************************************************************************/

#include "nexus_platform.h"

#include "bstd.h"
#include "berr.h"
#include "bkni.h"
#include <stdio.h>
#include <string.h>

#include <ucos.h>       /* uC/OS interface */
#include <ucosdrv.h>    /* uC/OS interface */
#include "ucospriv.h"   /* OSTaskCreate */
#include "bcmtaskpriority.h"

#include "type.h"
#include "xtvtypes.h"

#include "hditype.h"

#include "hdidrive.h"   /* HDIInit() */
#include "hdicore.h"    /* driver_sync_sem */
#include "hdifront.h"   /* frontend driver header file */
#include "hdidemux.h"
#include "dvb.h"

#if 0
#include "nexus_bsp_config.h"
#define SECURE_HEAP_ID NEXUS_MEMC0_SECURE_HEAP
#define SECURE_HEAP_SIZE  (64 * 1024 * 1024)
#endif

/* XCONNECTION */
#define XCON0           0xC000
#define XCON1           0xC001
#define XCON2           0xC002
#define XCON3           0xC003
#define XCON4           0xC004

/* DEVICE_NO for RF Front end */
#define RF_DEV0         0
#define RF_DEV1         1
#define RF_DEV2         2
#define RF_DEV3         3
#define RF_DEV4         4

OS_EVENT * driver_sync_sem;

typedef void *CHANNEL_T;

typedef struct INPUT_Config_t {
	DEVICE_NO			demux_device;
	RF_FRONT_ENDS		eFrontEnd;
	XCONNECTION			xconnection;
	PRODUCER_DEV_TYPE	prod_type;
	DEVICE_NO			prod_device;
	CHANNEL_T			channelInfo;
	char* 				description;
	int vpid;
	int pcrpid;
	int apid;
	int videoType;   // ESD_VIDEO, ESD_VIDEO_HD, or ESD_VIDEO_MPEG4
	int audioType;   // ESD_AUDIO (MPEG), ESD_AUDIO_AC3, ESD_AUDIO_DOLBY_PLUS, or ESD_AUDIO_MPEG4 (AAC)
	bool captureCwps;
	void (*interactive)(struct INPUT_Config_t *p);
} INPUT_Config;

extern int NSK2_CLI_main(
		void *data
);


void configFrontEnd(void)
{
    HDI_STATUS HdiStatus = OK;
    RATE_PARAMS rate;
    MODULATION_PARAMS_EX  modulation;
    DVB_CHANNEL_T DvbChannel =  {SAT_DVB_S,  DVBS_QPSK_2_3, 20000000, FEC_2_3,  FALSE, 1370000, FALSE, LHCP, 0, 0};
    INPUT_Config InputConfig;

    BKNI_Memset (&InputConfig, 0, sizeof(InputConfig));
    InputConfig.xconnection = XCON3;
    InputConfig.eFrontEnd = SATELLITE;
    InputConfig.prod_device = RF_DEV0;

    /* Modulation param doesn't matter -- FE detects it 
      automatically
     */
    modulation.modulation = QPSK_SPECT_NON_INV;        
    modulation.frequency = DvbChannel.freq;
    modulation.mod_sys = DvbChannel.modSystem;
    modulation.rolloff = ROLLOFF_0_35;

    rate.rate_params_index = 0;
    rate.symbol_rate = DvbChannel.symbolRate / 10;
    rate.code_rate = DvbChannel.codeRate;

    printf("HDIActivateRfFrontEndXt(0x%lx, %d, %ld)\n",InputConfig.xconnection, 
                                        InputConfig.eFrontEnd, 
                                        InputConfig.prod_device); 
    
    HdiStatus = HDIActivateRfFrontEndXt(InputConfig.xconnection, 
                                        InputConfig.eFrontEnd, 
                                        InputConfig.prod_device);
    if (HdiStatus != OK) {
        printf("Error activating RF front end\n");
    }

    HdiStatus = HDIRequestSatLockXtEx(InputConfig.prod_device, &modulation, &rate);
    if (HdiStatus != OK) {
        printf("Error requesting frontend lock (%d)\n", HdiStatus);
    }

    OSTimeDly(100);
}

static void nsk2_test(void * data)
{
    UBYTE err;


    /* Allow the HDI Drivers to finish initializtion. This will allow */
    /* higher priority driver initialization tasks to run.            */
    OSSemPost(driver_sync_sem);


    /* Block on global semaphore, which will get posted when driver */
    /* initialization tasks have completed.                         */
    OSSemPend(driver_sync_sem, 0, &err);


    /* BDBG_SetModuleLevel("nsk2hdx", BDBG_eMsg); */
    /* BDBG_SetModuleLevel("nsk2hdx", BDBG_eTrace); */
	/* BDBG_SetModuleLevel("nsk2hdi", BDBG_eTrace); */

    NSK2_CLI_main((void *) NULL);
}

int main(int argc, char **argv)
{

    /* Open will block until the card is inserted. */

    NEXUS_PlatformSettings platformSettings;

    NEXUS_ThreadSettings    ThreadSettings;
    unsigned int            mainTaskPriority;   
    NEXUS_ThreadHandle      mainTaskHandle;
    unsigned char err;

#if 0	
	NEXUS_MemoryStatus memoryStatus;
	NEXUS_SecuritySRegionSettings regionSetting;
    NEXUS_PlatformConfiguration platformConfig;

	NEXUS_Platform_GetDefaultSettings(&platformSettings);
	platformSettings.openFrontend = false;
	/* heap[0] is the general heap. It maps the remainder of the memory on MEMC 0 left after specifying the secure heap size. */
	platformSettings.heap[0].memcIndex = 0; /* MEMC 0 */
	platformSettings.heap[0].size = -1; /* remainder */

#if 0
	/* heap[1] is the heap for MEMC1. It maps the remainder of the memory on MEMC 1 left after specifying a potential secure heap size.	*/
	platformSettings.heap[1].memcIndex = 1; /* MEMC 1 */
	platformSettings.heap[1].size = -1; /* reserve enough memory for CDB's, RS and XC buffers. exactly size depends on # of IB's, # of decodes, etc. */
#endif
	platformSettings.heap[NEXUS_MEMC0_GRAPHICS_HEAP].size = 256*1024*1024-SECURE_HEAP_SIZE; /* reserve enough memory for CDB's, 	RS and XC buffers. exactly size depends on # of IB's, # of decodes, etc. */

	/* heap[2] is the secure heap. The user must specify the size of the secure heap based on requirements.
	The location of the secure heap is relative to other heap 	allocations. The exact offset is queried after NEXUS_Platform_Init.
	NOTE: The secure heap cannot be heap[0]. There are spots in nexus where code assumes heap[0] is the general heap. */
	platformSettings.heap[SECURE_HEAP_ID].memcIndex = 0; /* MEMC 0 */
	platformSettings.heap[SECURE_HEAP_ID].size = SECURE_HEAP_SIZE; /*reserve enough memory for CDB's, RS and XC buffers. exactly size depends on # of IB's, # of decodes, etc. */
	platformSettings.heap[SECURE_HEAP_ID].memoryType = NEXUS_MemoryType_eSecure; /* This marks it as the secure heap. There can only be one secure heap. */

	NEXUS_Platform_Init(&platformSettings);
	NEXUS_Platform_GetConfiguration(&platformConfig);

	NEXUS_Heap_GetStatus(platformConfig.heap[SECURE_HEAP_ID],&memoryStatus);
	printf("Secure heap: size %08x, offset %08x\n",memoryStatus.size, memoryStatus.offset);

	BKNI_Memset (&regionSetting, 0,sizeof(NEXUS_SecuritySRegionSettings));
	regionSetting.sRegStartAddress = memoryStatus.offset;
	regionSetting.sRegEndAddress = memoryStatus.offset+memoryStatus.size-256;
	regionSetting.archType = NEXUS_SecurityArchSelect_eSel02;
	regionSetting.DRAMType = NEXUS_SecurityDRAMSelect_eSel00;
	if ( (NEXUS_Security_DefineSecureRegion (&regionSetting)) != NEXUS_SUCCESS )
	{
		printf ("SetArch failed for region DRAM region 2\n");
	}

	/* SECURE ARCH 0 and 1 setting are subject to board configuration. The setting below may not work for all configurations */
	BKNI_Memset (&regionSetting, 0,	sizeof(NEXUS_SecuritySRegionSettings));
	regionSetting.sRegStartAddress = 0x10000000;
	regionSetting.sRegEndAddress = 0x1FFFFE00;
	regionSetting.archType = NEXUS_SecurityArchSelect_eSel00;
	regionSetting.DRAMType = NEXUS_SecurityDRAMSelect_eSel00;
	if ( (NEXUS_Security_DefineSecureRegion (&regionSetting)) != NEXUS_SUCCESS )
{
		printf ("SetArch failed for region DRAM region 0\n");
	}

	BKNI_Memset (&regionSetting, 0,	sizeof(NEXUS_SecuritySRegionSettings));
	regionSetting.sRegStartAddress = 0xD0000000;
	regionSetting.sRegEndAddress = 0xFFFFFE00;
	regionSetting.archType = NEXUS_SecurityArchSelect_eSel01;
	regionSetting.DRAMType = NEXUS_SecurityDRAMSelect_eSel00;
	if ( (NEXUS_Security_DefineSecureRegion (&regionSetting)) != NEXUS_SUCCESS )
	{
		printf ("SetArch failed for region DRAM region 1\n");
	}
    
		
#else

    /* needed by uC/OS */
    OSInit();

#if 0
	NEXUS_Platform_GetDefaultSettings(&platformSettings);
	   platformSettings.openFrontend = true;
	   NEXUS_Platform_Init(&platformSettings);
#else
    /* Create the driver synchronization semaphore */
    driver_sync_sem = OSSemCreate(0);

    /* initialize HDI Drivers */
    HDIInit(NULL);
#ifdef HDI4_HAS_CI
    HDICiInit();
#endif

    /* Create the main task here */
    NEXUS_Thread_GetDefaultSettings(&ThreadSettings);
    ThreadSettings.stackSize *= 2;
    if (!BCMTaskMgr_GetTaskPriority(eTaskPriorityBand_High, &mainTaskPriority))
    {
        BKNI_Printf("Unable to allocate task on priority band %d.\n", eTaskPriorityBand_High);
        BKNI_Fail();
    }

    ThreadSettings.priority = mainTaskPriority;
    mainTaskHandle = NEXUS_Thread_Create("nsk2_test",
        nsk2_test, (void *) NULL,  &ThreadSettings); 
    
   /* start the OS */
    OSStart();

    return 0;
#endif
	   
#endif

	
	NSK2_CLI_main((void *) NULL);

   
    return 0;
}




