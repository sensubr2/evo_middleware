
/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : test/debug over IP
*  File Name           : scripto.c
*  Author              : Bharathiraja K.
*  Originated          : 28 Jan 2009
*
*  Description         :  Handler for non-HDI scripto events to support
*                         Scripto test automization.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apiusrio.h"

#include "scripto.h"
#include "keyhandling.h"
#include "keylog.h"

#include "coredbg.h"
#include "ipdebug.h"

BOOLEAN blockIrKey = FALSE;

#ifdef CORE_IEX_DBG
extern STATUS DumpEITSCData(ULONG  event_start_time,ULONG  event_end_time);
extern ULONG GetTimeStampNow (void);
#endif

/*
 * Handler for non-HDI key events which are only need to be handled in debug release
 * to test automations(BAT). So, these keys will not be posted to corehdi.c
 *
 * NOTE: This handler should only handle the BAT events
 */
void ScriptoHandleDummyKeys(ULONG BAT_key, LONG sockfd)
{
    switch (BAT_key)
    {
        case SCRIPTO_EV_PRINT_NVM_PROFILING:
            {
#ifdef ENABLE_NVM_DEBUG_PROFILE
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to print NVRAM Profiling data"));
            	NVMProfilerPrint();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!ENABLE_NVM_DEBUG_PROFILE not defined. Please enable NVRAM Profiling"));
#endif /* ENABLE_NVM_DEBUG_PROFILE */
            }
            break;
        case SCRIPTO_EV_CLEAR_NVM_PROFILING:
            {
#ifdef ENABLE_NVM_DEBUG_PROFILE
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to clear NVRAM Profiling data"));
            	NVMProfilerReset();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!ENABLE_NVM_DEBUG_PROFILE not defined. Please enable NVRAM Profiling"));
#endif /* ENABLE_NVM_DEBUG_PROFILE */             
            }
        break;

		
        case SCRIPTO_EV_CLEAR_KEY_LIST:
            {
#ifdef DEBUG_OVER_IP_USED
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Clear Key list"));
            	Key_Log_ClearKeyList();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!DEBUG_OVER_IP_USED not defined. Please enable DEBUG_OVER_IP_USED"));
#endif /* DEBUG_OVER_IP_USED */ 
            }
        break;
        case SCRIPTO_EV_PRINT_KEY_LIST:
            {
#ifdef DEBUG_OVER_IP_USED
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Print Key list"));
            	Key_Log_PrintKeyList();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!DEBUG_OVER_IP_USED not defined. Please enable DEBUG_OVER_IP_USED"));
#endif /* DEBUG_OVER_IP_USED */          
            }
        break;      
        case SCRIPTO_EV_FLUSH_KEY_LIST:
            {
#ifdef DEBUG_OVER_IP_USED
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Flush keys to socket"));
            	Key_Log_FlushKeysToSock(sockfd);
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!DEBUG_OVER_IP_USED not defined. Please enable DEBUG_OVER_IP_USED"));
#endif /* DEBUG_OVER_IP_USED */                 
            }
        break;

 
        case SCRIPTO_EV_ENABLE_GRAPHICS_PROFILING:
            {
#ifdef ENABLE_GRAPHICS_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Enable Graphics Profiling data"));
            	daVinci3_EnableGraphicsProfiling();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!ENABLE_GRAPHICS_PROFILING not defined. Please enable Graphics Profiling"));
#endif /* ENABLE_GRAPHICS_PROFILING */      
            }
        break;
        case SCRIPTO_EV_PRINT_GRAPHICS_PROFILING:
            {
#ifdef ENABLE_GRAPHICS_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Print Graphics Profiling data"));
            	daVinci3_PrintGraphicsProfilingData();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!ENABLE_GRAPHICS_PROFILING not defined. Please enable Graphics Profiling"));
#endif /* ENABLE_GRAPHICS_PROFILING */             
            }
        break;  
        case SCRIPTO_EV_DISABLE_GRAPHICS_PROFILING:
            {
#ifdef ENABLE_GRAPHICS_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Disable Graphics Profiling data"));
            	daVinci3_DisableGraphicsProfiling();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!ENABLE_GRAPHICS_PROFILING not defined. Please enable Graphics Profiling"));
#endif /* ENABLE_GRAPHICS_PROFILING */
            }
        break;
        case SCRIPTO_EV_CLEAR_GRAPHICS_PROFILING:
            {
#ifdef ENABLE_GRAPHICS_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Clear Graphics Profiling data"));
            	daVinci3_ClearGraphicsProfilingData();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!ENABLE_GRAPHICS_PROFILING not defined. Please enable Graphics Profiling"));
#endif /* ENABLE_GRAPHICS_PROFILING */
            }
        break;


        case SCRIPTO_EV_PRINT_BOOTUP_PROFILING:
            {
#ifdef BOOTUP_PROFILING_ENABLED
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Print Boot-up Profiling data"));
            	PrintBootupSummary();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!BOOTUP_PROFILING_ENABLED not defined. Please enable Boot-up Profiling"));
#endif /* BOOTUP_PROFILING_ENABLED */
            }
        break;

 
        case SCRIPTO_EV_ENABLE_NATIVE_PROFILING:
            {
#ifdef FEATURE_VM_NATIVE_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Enable Native Profiling data"));
            	EnableNativeCallProfiling(1);
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!FEATURE_VM_NATIVE_PROFILING not defined. Please enable Native Profiling"));
#endif /* FEATURE_VM_NATIVE_PROFILING */           
            }
        break;
        case SCRIPTO_EV_PRINT_NATIVE_PROFILING:
            {
#ifdef FEATURE_VM_NATIVE_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Print Native Profiling data"));
            	PrintNativeProfilingData();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!FEATURE_VM_NATIVE_PROFILING not defined. Please enable Native Profiling"));
#endif /* FEATURE_VM_NATIVE_PROFILING */            
            }
        break;  
        case SCRIPTO_EV_CLEAR_NATIVE_PROFILING:
            {
#ifdef FEATURE_VM_NATIVE_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Clear Native Profiling data"));
            	ClearNativeProfilingData();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!FEATURE_VM_NATIVE_PROFILING not defined. Please enable Native Profiling"));
#endif /* FEATURE_VM_NATIVE_PROFILING */              
            }
        break;  
        case SCRIPTO_EV_DISABLE_NATIVE_PROFILING:
            {
#ifdef FEATURE_VM_NATIVE_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Disable Native Profiling data"));
            	EnableNativeCallProfiling(0);
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!FEATURE_VM_NATIVE_PROFILING not defined. Please enable Native Profiling"));
#endif /* FEATURE_VM_NATIVE_PROFILING */  
            }
        break;


        case SCRIPTO_EV_ENABLE_JAVA_PROFILING:
            {
#ifdef FEATURE_VM_JAVA_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Enable Java Profiling data"));
            	EnableJavaCallProfiling(1);
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!FEATURE_VM_JAVA_PROFILING not defined. Please enable Java Profiling"));
#endif /* FEATURE_VM_JAVA_PROFILING */        
            }
        break;
        case SCRIPTO_EV_PRINT_JAVA_PROFILING:
            {
#ifdef FEATURE_VM_JAVA_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Print Java Profiling data"));
            	PrintJavaProfilingData();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!FEATURE_VM_JAVA_PROFILING not defined. Please enable Java Profiling"));
#endif /* FEATURE_VM_JAVA_PROFILING */             
            }
        break;  
        case SCRIPTO_EV_CLEAR_JAVA_PROFILING:
            {
#ifdef FEATURE_VM_JAVA_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Clear Java Profiling data"));
            	ClearJavaProfilingData();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!FEATURE_VM_JAVA_PROFILING not defined. Please enable Java Profiling"));
#endif /* FEATURE_VM_JAVA_PROFILING */         
            }
        break;  
        case SCRIPTO_EV_DISABLE_JAVA_PROFILING:
            {
#ifdef FEATURE_VM_JAVA_PROFILING
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to Disable Java Profiling data"));
            	EnableJavaCallProfiling(0);
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!FEATURE_VM_JAVA_PROFILING not defined. Please enable Java Profiling"));
#endif /* FEATURE_VM_JAVA_PROFILING */
            }
        break;


		case SCRIPTO_EV_GENERATE_SI_DUMP_IN_FLASH:
			{
#ifdef CORE_IEX_DBG
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : IPKey pressed to dump SI data"));
            	DumpEITSCData(GetTimeStampNow(),GetTimeStampNow()+(2*3600));
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!CORE_IEX_DBG not defined. Please enable IEX defines"));
#endif /* CORE_IEX_DBG */	
			}
		break;

		case SCRIPTO_EV_BLOCK_IR_KEYS:
			{
#ifdef CORE_IPDBG_DBG
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!WARNING!! IR Keys will be BLOCKED from this instant!"));
            	blockIrKey = TRUE;
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!CORE_IPDBG_DBG not defined. Please enable IP key support"));
#endif /* CORE_IPDBG_DBG */	
			}
		break;
		case SCRIPTO_EV_UNBLOCK_IR_KEYS:
			{
#ifdef CORE_IPDBG_DBG
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!WARNING!! IR Keys are UNBLOCKED and can be sent!"));
            	blockIrKey = FALSE;
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!CORE_IPDBG_DBG not defined. Please enable IP key support"));
#endif /* CORE_IPDBG_DBG */				
			}
		break;
		case SCRIPTO_EV_REBOOT_STB:
			{
#ifdef CORE_IPDBG_DBG				
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey : Rebooting the STB!!!"));
            	HDIResetSTB();
#else
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScriptoHandleDummyKeys", "HdiKeyToApiKey !!ERROR!!CORE_IPDBG_DBG not defined. Please enable IP key support"));
#endif /* CORE_IPDBG_DBG */				
			}
		break;
		
		
        default:
            break;
    }
    return;
}


