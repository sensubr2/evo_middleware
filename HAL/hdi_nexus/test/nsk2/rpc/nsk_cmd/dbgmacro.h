#ifndef H_DBGMACRO
#define H_DBGMACRO

#if defined(DEBUG_OUTPUT_ON) || defined(RELEASE_OUTPUT_ON)
void CaDebug(char *text,...);
void CaDebugPrintArray ( char *title, void *buf, int len );
#define CADEBUG(X)				CaDebug X
#define CADEBUGPRINTARRAY(X)	CaDebugPrintArray X
#define OUTPUT_ON
#else
#define CADEBUG(X)
#define CADEBUGPRINTARRAY(X)
#endif /*defined(DEBUG_OUTPUT_ON) || defined(RELEASE_OUTPUT_ON)*/

/* HR2X Platforms Only */
#if defined(SYSLOG_RELEASE_OUTPUT) && !defined(OUTPUT_ON)
#include "syslog.h"
#define SYSLOG_DEBUG(X) syslog X
#else
#define LOG_CRIT
#define LOG_ERR
#define SYSLOG_DEBUG(X)
#endif /*defined(SYSLOG_RELEASE_OUTPUT) && !defined(OUTPUT_ON)*/

/* CADEBUG_EX */

#define FLOW_CDI_NVRAM          0xF000
#define FLOW_CDI_ICAM           0xF001
#define FLOW_CDI_SC             0xF002
#define FLOW_CDI_EMM            0xF003
#define FLOW_CDI_ECM            0xF004
#define FLOW_CDI_DESC           0xF005
#define FLOW_CDI_ECMCOR         0xF006
#define FLOW_CDI_SECSCR         0xF007
#define FLOW_CDI_AV             0xF009
#define FLOW_CDI_MAIN           0xF00A

#define FLOW_VGV_CDI			0xF100
#define FLOW_VGV_VER			0xF101
#define FLOW_VGV_HTTP			0xF102
#define FLOW_VGV_TCP_RP         0xF103
#define FLOW_VGV_DS			    0xF104
#define FLOW_VGV_IPC		    0xF105
#define FLOW_VGV_VGC		    0xF106
#define FLOW_VGV_RP_CON         0xF107

#define FLOW_VGC_PPV            0xF200
#define FLOW_VGC_BNS            0xF201
#define FLOW_VGC_RCI            0xF202
#define FLOW_VGC_RP             0xF203
#define FLOW_VGC_VC		        0xF204
#define FLOW_VGC_IPC		    0xF205
#define FLOW_VGC_INFRA		    0xF206
#define FLOW_VGC_CA_INFO        0xF207

#define FLOW_VG_CONFIG		    0xF250

#define FLOW_OSPORT             0xF300
#define FLOW_MEMALLOC           0xF301

#define FLOW_RESERVED           0xFFFF 

/* CADEBUG_EX "LEVEL" */
#define DBG_FATAL               0x0001
#define DBG_INFO                0x0002
#define DBG_EX_INFO             0x0004

#define DBG_DESTINATION_SPECIAL_1  0x1000
#define DBG_DESTINATION_SPECIAL_2  0x2000
#define DBG_DESTINATION_SPECIAL_3  0x4000
#define DBG_DESTINATION_SPECIAL_4  0x8000
#define DEBUG_DESTINATION_MASK     0xF000

/************************************************************/

/* CADEBUG_EX Return value formats */
#define	CADEBUG_POSIX_FMT       0x01
#define	CADEBUG_RV_FMT          0x02
#define	CADEBUG_NOT_RV_FMT      0x03

#if defined(DEBUG_OUTPUT_ON) || defined(RELEASE_OUTPUT_ON)
#define CADEBUG_EX(flow,level,msg)\
    if(!DBGINFRA_Enter(flow,level))\
    {\
        DBGINFRA_Print msg;\
        DBGINFRA_Exit();\
    }\

#define CADEBUG_EX_DUMP(flow,level,msg_text,buffer,length)\
    if (!DBGINFRA_Enter(flow,level))\
    {\
        DBGINFRA_PrintArray(msg_text,buffer,length);\
        DBGINFRA_Exit();\
    }\
    
#define FATAL_RV(flow,level,text,rv,expected_rv,fmt)\
    if (!DBGINFRA_Enter(flow,DBG_FATAL))\
    {\
        DBGINFRA_CheckRV(flow,level,text,rv,expected_rv,fmt);\
        DBGINFRA_Exit();\
    }\

/* CADEBUG_EX "FLOW" */
#else
#define CADEBUG_EX(flow,level,msg)   
#define CADEBUG_EX_DUMP(flow,level,msg_text,buffer,length)
#define FATAL_RV(flow,level,text,rv,expected_rv,fmt)
#endif /* DEBUG_OUTPUT_ON or RELEASE_OUTPUT_ON */


/****************************** VGV *****************************/ 

#if defined(VGV_VER_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define VGV_VER_DBG(level,msg) CADEBUG_EX(FLOW_VGV_VER,level,msg)
#define VGV_VER_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGV_VER,level,msg_text,buffer,length)
#else
#define VGV_VER_DBG(level,msg) 
#define VGV_VER_DUMP(level,msg_text,buffer,length) 
#endif

#if defined(VGV_CDI_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define VGV_CDI_DBG(level,msg) CADEBUG_EX(FLOW_VGV_CDI,level,msg)
#define VGV_CDI_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGV_CDI,level,msg_text,buffer,length)
#else
#define VGV_CDI_DBG(level,msg) 
#define VGV_CDI_DUMP(level,msg,buffer,length)
#endif

#if defined(VGV_HTTP_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define VGV_HTTP_DBG(level,msg) CADEBUG_EX(FLOW_VGV_HTTP,level,msg)
#define VGV_HTTP_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGV_HTTP,level,msg_text,buffer,length)
#else
#define VGV_HTTP_DBG(level,msg) 
#define VGV_HTTP_DUMP(level,msg_text,buffer,length)
#endif

#if defined(VGV_TCP_RP_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define VGV_TCP_RP_DBG(level,msg) CADEBUG_EX(FLOW_VGV_TCP_RP,level,msg)
#else
#define VGV_TCP_RP_DBG(level,msg) 
#endif


#if defined(VGV_RP_CONNECTION_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define VGV_RP_CON_DBG(level,msg) CADEBUG_EX(FLOW_VGV_RP_CON,level,msg)
#define VGV_RP_CON_DUMP(level,msg,buffer,length) CADEBUG_EX_DUMP(FLOW_VGV_RP_CON,level,msg,buffer,length)
#else
#define VGV_RP_CON_DBG(level,msg) 
#define VGV_RP_CON_DUMP(level,msg,buffer,length)
#endif

#if defined(VGV_DS_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define VGV_DS_DBG(level,msg) CADEBUG_EX(FLOW_VGV_DS,level,msg)
#else
#define VGV_DS_DBG(level,msg) 
#endif

#if defined(VGV_VGC_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define VGV_VGC_DBG(level,msg) CADEBUG_EX(FLOW_VGV_VGC,level,msg)
#else
#define VGV_VGC_DBG(level,msg) 
#endif

/****************************** VGV\VGC *****************************/ 

#if defined(VG_CONFIG_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define VG_CONFIG_DBG(level,msg) CADEBUG_EX(FLOW_VG_CONFIG,level,msg)
#else
#define VG_CONFIG_DBG(level,msg) 
#endif

/****************************** VGC *****************************/ 

#if defined(VGC_CA_INFO_FLOW_CONTROL) && defined(OUTPUT_ON)
#define VGC_CA_INFO_DBG(level,msg) CADEBUG_EX(FLOW_VGC_CA_INFO,level,msg)
#define VGC_CA_INFO_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGC_CA_INFO,level,msg_text,buffer,length)
#else
#define VGC_CA_INFO_DBG(level,msg)
#define VGC_CA_INFO_DUMP(level,msg_text,buffer,length)
#endif

#if defined(VGC_PPV_FLOW_CONTROL) && defined(OUTPUT_ON)
#define VGC_PPV_DBG(level,msg) CADEBUG_EX(FLOW_VGC_PPV,level,msg)
#else
#define VGC_PPV_DBG(level,msg)
#endif

#if defined(VGC_BNS_FLOW_CONTROL) && defined(OUTPUT_ON)
#define VGC_BNS_DBG(level,msg) CADEBUG_EX(FLOW_VGC_BNS,level,msg)
#define VGC_BNS_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGC_VC,level,msg_text,buffer,length)
#else
#define VGC_BNS_DBG(level,msg)
#define VGC_BNS_DUMP(level,msg_text,buffer,length)
#endif

#if defined(VGC_RCI_FLOW_CONTROL) && defined(OUTPUT_ON)
#define VGC_RCI_DBG(level,msg) CADEBUG_EX(FLOW_VGC_RCI,level,msg)
#define VGC_RCI_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGC_VC,level,msg_text,buffer,length)
#else
#define VGC_RCI_DBG(level,msg)
#define VGC_RCI_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGC_VC,level,msg_text,buffer,length)
#endif

#if defined(VGC_RP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define VGC_RP_DBG(level,msg) CADEBUG_EX(FLOW_VGC_RP,level,msg)
#define VGC_RP_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGC_RP,level,msg_text,buffer,length)
#else
#define VGC_RP_DBG(level,msg)
#define VGC_RP_DUMP(level,msg_text,buffer,length) 
#endif

#if defined(VGC_VIEWING_CARD_FLOW_CONTROL) && defined(OUTPUT_ON)
#define VGC_VC_DBG(level,msg) CADEBUG_EX(FLOW_VGC_VC,level,msg)
#define VGC_VC_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGC_VC,level,msg_text,buffer,length)
#else
#define VGC_VC_DBG(level,msg)
#define VGC_VC_DUMP(level,msg_text,buffer,length) 
#endif

#if defined(VGC_INFRA_FLOW_CONTROL) && defined(OUTPUT_ON)
#define VGC_INFRA_DBG(level,msg) CADEBUG_EX(FLOW_VGC_INFRA,level,msg)
#define VGC_INFRA_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGC_INFRA,level,msg_text,buffer,length)
#else
#define VGC_INFRA_DBG(level,msg)
#define VGC_INFRA_DUMP(level,msg_text,buffer,length) 
#endif

#if defined(VGC_IPC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define VGC_IPC_DBG(level,msg) CADEBUG_EX(FLOW_VGC_IPC,level,msg)
#define VGC_IPC_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_VGC_IPC,level,msg_text,buffer,length)
#else
#define VGC_IPC_DBG(level,msg)
#define VGC_IPC_DUMP(level,msg_text,buffer,length) 
#endif
/****************************** CDI *****************************/ 

#if defined(CDI_NVRAM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CDI_NVRAM_DBG(level,msg) CADEBUG_EX(FLOW_CDI_NVRAM,level,msg)
#define CDI_NVRAM_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_CDI_NVRAM,level,msg_text,buffer,length)

#else
#define CDI_NVRAM_DBG(level,msg)
#define CDI_NVRAM_DUMP(level,msg_text,buffer,length)
#endif

#if defined(CDI_MAIN_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CDI_MAIN_DBG(level,msg) CADEBUG_EX(FLOW_CDI_MAIN,level,msg)
#else
#define CDI_MAIN_DBG(level,msg) 
#endif

#if defined(CDI_ICAM_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CDI_ICAM_DBG(level,msg) CADEBUG_EX(FLOW_CDI_ICAM,level,msg)
#else
#define CDI_ICAM_DBG(level,msg) 
#endif

#if defined(CDI_EMM_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CDI_EMM_DBG(level,msg) CADEBUG_EX(FLOW_CDI_EMM,level,msg)
#define CDI_EMM_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_CDI_EMM,level,msg_text,buffer,length)
#else
#define CDI_EMM_DBG(level,msg) 
#define CDI_EMM_DUMP(level,msg_text,buffer,length) 
#endif

#if defined(CDI_ECM_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CDI_ECM_DBG(level,msg) CADEBUG_EX(FLOW_CDI_ECM,level,msg)
#define CDI_ECM_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_CDI_ECM,level,msg_text,buffer,length)
#else
#define CDI_ECM_DBG(level,msg) 
#define CDI_ECM_DUMP(level,msg_text,buffer,length) 
#endif

#if defined(CDI_AV_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CDI_AV_DBG(level,msg) CADEBUG_EX(FLOW_CDI_AV,level,msg)
#else
#define CDI_AV_DBG(level,msg) 
#endif

#if defined(CDI_SECSCR_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CDI_SECSCR_DBG(level,msg) CADEBUG_EX(FLOW_CDI_SECSCR,level,msg)
#else
#define CDI_SECSCR_DBG(level,msg) 
#endif

#if defined(CDI_DESC_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CDI_DESC_DBG(level,msg) CADEBUG_EX(FLOW_CDI_DESC,level,msg)
#else
#define CDI_DESC_DBG(level,msg) 
#endif

#if defined(CDI_SC_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CDI_SC_DBG(level,msg) CADEBUG_EX(FLOW_CDI_SC,level,msg)
#define CDI_SC_DUMP(level,msg_text,buffer,length) CADEBUG_EX_DUMP(FLOW_CDI_SC,level,msg_text,buffer,length)
#else
#define CDI_SC_DBG(level,msg) 
#define CDI_SC_DUMP(level,msg_text,buffer,length) 
#endif

#if defined(CDI_ECMCOR_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CDI_ECMCOR_DBG(level,msg) CADEBUG_EX(FLOW_CDI_ECMCOR,level,msg)
#else
#define CDI_ECMCOR_DBG(level,msg) 
#endif

/********************* Verifier - CADEBUG_EX ********************/ 

#if defined(OSPORT_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CADEBUG_OSPORT(level,msg) CADEBUG_EX(FLOW_OSPORT,level,msg)
#else
#define CADEBUG_OSPORT(level,msg) 
#endif

#if defined(MEMALLOC_FLOW_CONTROL)&& defined(OUTPUT_ON)
#define CADEBUG_MEMALLOC(level,msg) CADEBUG_EX(FLOW_MEMALLOC,level,msg)
#else
#define CADEBUG_MEMALLOC(level,msg) 
#endif

/********************** Verifier - CaDebug **********************/

#if defined(CH_1) && defined(OUTPUT_ON)
#define CADEBUG_CH_1(X) CaDebug X
#else
#define CADEBUG_CH_1(X)
#endif

#if defined(ERROR_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_ERROR(X) CaDebug X
#else
#define CADEBUG_ERROR(X)
#endif

#if defined(SNIF_ON_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SNIF_ON(X) CaDebug X
#else
#define CADEBUG_SNIF_ON(X)
#endif
#if defined(STARTSYNC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_STARTSYNC(X) CaDebug X
#else
#define CADEBUG_STARTSYNC(X)
#endif
#if defined(MHPORT_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_MHPORT(X) CaDebug X
#else
#define CADEBUG_MHPORT(X)
#endif
#if defined(MH_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_MH(X) CaDebug X
#define CADEBUGPRINTARRAY_MH(X) CaDebugPrintArray X
#else
#define CADEBUG_MH(X)
#define CADEBUGPRINTARRAY_MH(X)
#endif
#if defined(OPTVEMM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_OPTVEMM(X) CaDebug X
#else
#define CADEBUG_OPTVEMM(X)
#endif
#if defined(OPTVECM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_OPTVECM(X) CaDebug X
#else
#define CADEBUG_OPTVECM(X)
#endif
#if defined(SIGNAL_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SIGNAL(X) CaDebug X
#else
#define CADEBUG_SIGNAL(X)
#endif
#if defined(MESSAGE_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_MESSAGE(X) CaDebug X
#else
#define CADEBUG_MESSAGE(X)
#endif
#if defined(TASK_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_TASK(X) CaDebug X
#else
#define CADEBUG_TASK(X)
#endif
#if defined(BG_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_BG(X) CaDebug X
#else
#define CADEBUG_BG(X)
#endif
#if defined(TOUT_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_TOUT(X) CaDebug X
#else
#define CADEBUG_TOUT(X)
#endif
#if defined(OS_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_OS(X) CaDebug X
#else
#define CADEBUG_OS(X)
#endif
#if defined(NVRAM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_NVRAM(X) CaDebug X
#else
#define CADEBUG_NVRAM(X)
#endif
#if defined(ECM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_ECM(X) CaDebug X
#define CADEBUGPRINTARRAY_ECM(X) CaDebugPrintArray X
#else
#define CADEBUG_ECM(X)
#define CADEBUGPRINTARRAY_ECM(X)
#endif
#if defined(ECM_VERSEC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_ECM_VERSEC(X) CaDebug X
#define CADEBUGPRINTARRAY_ECM_VERSEC(X) CaDebugPrintArray X
#else
#define CADEBUG_ECM_VERSEC(X)
#define CADEBUGPRINTARRAY_ECM_VERSEC(X)
#endif
#if defined(EMM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_EMM(X) CaDebug X
#else
#define CADEBUG_EMM(X)
#endif
#if defined(DATA_TO_IRD_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DATA_TO_IRD(X) CaDebug X
#else
#define CADEBUG_DATA_TO_IRD(X)
#endif
#if defined(VIP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VIP(X) CaDebug X
#else
#define CADEBUG_VIP(X)
#endif
#if defined(POLL_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_POLL(X) CaDebug X
#else
#define CADEBUG_POLL(X)
#endif
#if defined(CAM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CAM(X) CaDebug X
#else
#define CADEBUG_CAM(X)
#endif
#if defined(N2T008_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_N2T008(X) CaDebug X
#define CADEBUG_N2T008_ARRAY(X) CaDebugPrintArray X 
#else
#define CADEBUG_N2T008(X)
#define CADEBUG_N2T008_ARRAY(X) 
#endif
#if defined(N3T009_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_N3T009(X) CaDebug X
#define CADEBUGPRINTARRAY_N3T009(X) CaDebugPrintArray X
#else
#define CADEBUG_N3T009(X)
#define CADEBUGPRINTARRAY_N3T009(X)
#endif

#if defined(MULTI_VERIFIER_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_MULTI_VERIFIER(X) CaDebug X
#define CADEBUGPRINTARRAY_MULTI_VERIFIER(X) CaDebugPrintArray X
#else
#define CADEBUG_MULTI_VERIFIER(X)
#define CADEBUGPRINTARRAY_MULTI_VERIFIER(X)
#endif




#if defined(CB_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CB(X) CaDebug X
#define CADEBUGPRINTARRAY_CB(X) CaDebugPrintArray X
#else
#define CADEBUG_CB(X)
#define CADEBUGPRINTARRAY_CB(X)
#endif
#if defined(N3T002_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_N3T002(X) CaDebug X
#define CADEBUGPRINTARRAY_N3T002(X) CaDebugPrintArray X
#else
#define CADEBUG_N3T002(X)
#define CADEBUGPRINTARRAY_N3T002(X)
#endif
#if defined(EMAIL_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_EMAIL(X) CaDebug X
#define CADEBUGPRINTARRAY_EMAIL(X) CaDebugPrintArray X
#else
#define CADEBUG_EMAIL(X)
#define CADEBUGPRINTARRAY_EMAIL(X)
#endif
#if defined(EMAIL2_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_EMAIL_2(X) CaDebug X
#else
#define CADEBUG_EMAIL_2(X)
#endif
#if defined(FINGER_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_FINGER(X) CaDebug X
#else
#define CADEBUG_FINGER(X)
#endif
#if defined(AUTH_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_AUTH(X) CaDebug X
#else
#define CADEBUG_AUTH(X)
#endif
#if defined(IPPV_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IPPV(X) CaDebug X
#else
#define CADEBUG_IPPV(X)
#endif
#if defined(IPPV_EX_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IPPV_EX(X) CaDebug X
#else
#define CADEBUG_IPPV_EX(X)
#endif
#if defined(FECM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_FECM(X) CaDebug X
#define CADEBUG_ARRAY_FECM(X) CaDebugPrintArray X
#else
#define CADEBUG_FECM(X)
#define CADEBUG_ARRAY_FECM(X)
#endif
#if defined(HD_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_HD(X) CaDebug X
#define CADEBUGPRINTARRAY_HD(X) CaDebugPrintArray X
#else
#define CADEBUG_HD(X)
#define CADEBUGPRINTARRAY_HD(X)
#endif
#if defined(HD_CAM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_HD_CAM(X) CaDebug X
#define CADEBUGPRINTARRAY_HD_CAM(X) CaDebugPrintArray X
#else
#define CADEBUG_HD_CAM(X)
#define CADEBUGPRINTARRAY_HD_CAM(X)
#endif
#if defined(PECM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_PECM(X) CaDebug X
#define CADEBUG_PECM_ARRAY(X) CaDebugPrintArray X
#else
#define CADEBUG_PECM(X)
#define CADEBUG_PECM_ARRAY(X)
#endif
#if defined(PECM_EXT_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_PECM_EXT(X) CaDebug X
#define CADEBUG_PECM_EXT_ARRAY(X) CaDebugPrintArray X
#else
#define CADEBUG_PECM_EXT(X)
#define CADEBUG_PECM_EXT_ARRAY(X)
#endif
#if defined(OP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_OP(X) CaDebug X
#else
#define CADEBUG_OP(X)
#endif
#if defined(PRINT_RAW_ECM_BUFFER) && defined(OUTPUT_ON)
#define CADEBUG_PRINT_RAW_ECM_BUFFER(X) CaDebug X
#else
#define CADEBUG_PRINT_RAW_ECM_BUFFER(X)
#endif
#if defined(XTV_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_XTV(X) CaDebug X
#else
#define CADEBUG_XTV(X)
#endif
#if defined(BACKCHAN_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_BACKCHAN(X) CaDebug X
#else
#define CADEBUG_BACKCHAN(X)
#endif
#if defined(SCS_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SCS(X) CaDebug X
#else
#define CADEBUG_SCS(X)
#endif
#if defined(DRVGLUE_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DRVGLUE_CONTROL(X) CaDebug X
#else
#define CADEBUG_DRVGLUE_CONTROL(X)
#endif
#if defined(GLUE_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_GLUE(X) CaDebug X
#define CADEBUGPRINTARRAY_GLUE(X) CaDebugPrintArray X
#else
#define CADEBUG_GLUE(X)
#define CADEBUGPRINTARRAY_GLUE(X)
#endif
#if defined(MASTER_SLAVE_DEBUG) && defined(OUTPUT_ON)
#define CADEBUG_MASTER_SLAVE_DEBUG(X) CaDebug X
#else
#define CADEBUG_MASTER_SLAVE_DEBUG(X)
#endif
#if defined(PC_TOOL_DEBUG_ENABLED) && defined(OUTPUT_ON)
#define CADEBUG_PC_TOOL_DEBUG_ENABLED(X) CaDebug X
#else
#define CADEBUG_PC_TOOL_DEBUG_ENABLED(X)
#endif
#if defined(OOB_UDP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_OOB_UDP(X) CaDebug X
#else
#define CADEBUG_OOB_UDP(X)
#endif
#if defined(VECM_WRP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VECM_WRP(X) CaDebug X
#else
#define CADEBUG_VECM_WRP(X)
#endif
#if defined(VEMM_WRP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VEMM_WRP(X) CaDebug X
#else
#define CADEBUG_VEMM_WRP(X)
#endif
#if defined(VECM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VECM(X) CaDebug X
#else
#define CADEBUG_VECM(X)
#endif
#if defined(VEMM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VEMM(X) CaDebug X
#else
#define CADEBUG_VEMM(X)
#endif
#if defined(VEMAIL_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VEMAIL(X) CaDebug X
#else
#define CADEBUG_VEMAIL(X)
#endif
#if defined(VPECM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VPECM(X) CaDebug X
#else
#define CADEBUG_VPECM(X)
#endif
#if defined(VSC_ISO_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VSC_ISO(X) CaDebug X
#else
#define CADEBUG_VSC_ISO(X)
#endif
#if defined(VSC_ACR_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VSC_ACR(X) CaDebug X
#else
#define CADEBUG_VSC_ACR(X)
#endif
#if defined(VSC_STATE_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VSC_STATE(X) CaDebug X
#define CADEBUG_ARRAY_VSC_STATE(X) CaDebugPrintArray X
#else
#define CADEBUG_VSC_STATE(X)
#define CADEBUG_ARRAY_VSC_STATE(X)
#endif
#if defined(VPECM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VPECM(X) CaDebug X
#else
#define CADEBUG_VPECM(X)
#endif
#if defined(VVT030_DSC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VVT030_DSC(X) CaDebug X
#else
#define CADEBUG_VVT030_DSC(X)
#endif
#if defined(N3T282_DSC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_N3T282_DSC(X) CaDebug X
#define CADEBUGARRAY_N3T282_DSC(X) CaDebugPrintArray X
#else
#define CADEBUG_N3T282_DSC(X)
#define CADEBUGARRAY_N3T282_DSC(X)
#endif
#if defined(VGS_TRAFIC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VGS_TRAFIC(X) CaDebug X
#else
#define CADEBUG_VGS_TRAFIC(X)
#endif
#if defined(SYNLTV_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SYNLTV(X) CaDebug X
#else
#define CADEBUG_SYNLTV(X)
#endif
#if defined(SYNLTV_FLOW_CONTROL_VERBOSE) && defined(OUTPUT_ON)
#define CADEBUG_SYNLTV_VERBOSE(X) CaDebug X
#else
#define CADEBUG_SYNLTV_VERBOSE(X)
#endif
#if defined(QWT107_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_QWT107(X) CaDebug X
#else
#define CADEBUG_QWT107(X)
#endif
#if defined(SLTV_APP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SLTV_APP(X) CaDebug X
#else
#define CADEBUG_SLTV_APP(X)
#endif
#if defined(IPBTV_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IPBTV(X) CaDebug X
#else
#define CADEBUG_IPBTV(X)
#endif
#if defined(NMT175_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_NMT175(X) CaDebug X
#else
#define CADEBUG_NMT175(X)
#endif
#if defined(CA20ECM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CA20ECM(X) CaDebug X
#else
#define CADEBUG_CA20ECM(X)
#endif
#if defined(CAOPERA_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CAOPERA(X) CaDebug X
#else
#define CADEBUG_CAOPERA(X)
#endif
#if defined(OSD_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_OSD(X) CaDebug X
#else
#define CADEBUG_OSD(X)
#endif
#if defined(IBIP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IBIP(X) CaDebug X
#else
#define CADEBUG_IBIP(X)
#endif
#if defined(IBIP2_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IBIP2(X) CaDebug X
#else
#define CADEBUG_IBIP2(X)
#endif
#if defined(IBIP_DC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IBIP_DC(X) CaDebug X
#else
#define CADEBUG_IBIP_DC(X)
#endif
#if defined(IBIP_LC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IBIP_LC(X) CaDebug X
#else
#define CADEBUG_IBIP_LC(X)
#endif
#if defined(IBIP_SC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IBIP_SC(X) CaDebug X
#else
#define CADEBUG_IBIP_SC(X)
#endif
#if defined(IBIP_VGS_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IBIP_VGS(X) CaDebug X
#else
#define CADEBUG_IBIP_VGS(X)
#endif
#if defined(SYN_API_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SYN_API(X) CaDebug X
#else
#define CADEBUG_SYN_API(X)
#endif
#if defined(UDP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_UDP(X) CaDebug X
#else
#define CADEBUG_UDP(X)
#endif
#if defined(DVERUTIL_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DVERUTIL(X) CaDebug X
#else
#define CADEBUG_DVERUTIL(X)
#endif
#if defined(UDPSAS_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_UDPSAS(X) CaDebug X
#define CADEBUGPRINTARRAY_UDPSAS CaDebugPrintArray X
#else
#define CADEBUG_UDPSAS(X)
#define CADEBUGPRINTARRAY_UDPSAS(X)
#endif
#if defined(IRD_IDENTIFICATION_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IRD_ID(X) CaDebug X
#else
#define CADEBUG_IRD_ID(X)
#endif
#if defined(SHUTDOWN_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SHUTDOWN(X) CaDebug X
#else
#define CADEBUG_SHUTDOWN(X)
#endif
#if defined(VER_PARENTAL_LIMIT_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_PARENTAL(X) CaDebug X
#else
#define CADEBUG_PARENTAL(X)
#endif
#if defined(PROJDEF_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_PROJDEF(X) CaDebug X
#else
#define CADEBUG_PROJDEF(X)
#endif
#if defined(ECMTOCW_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_ECMTOCW(X) CaDebug X
#else
#define CADEBUG_ECMTOCW(X)
#endif
#if defined(IBIP_API_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IBIP_API(X) CaDebug X
#define CADEBUGPRINTARRAY_IBIP_API(X) CaDebugPrintArray X
#else
#define CADEBUG_IBIP_API(X)
#define CADEBUGPRINTARRAY_IBIP_API(X)
#endif
#if defined(IBIP_DB_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IBIP_DB(X) CaDebug X
#define CADEBUGPRINTARRAY_IBIP_DB(X) CaDebugPrintArray X
#else
#define CADEBUG_IBIP_DB(X)
#define CADEBUGPRINTARRAY_IBIP_DB(X)
#endif
#if defined(DATAFRMT_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DATAFRMT(X) CaDebug X
#else
#define CADEBUG_DATAFRMT(X)
#endif
#if defined(IBIP_TICKET_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IBIP_TICKET(X) CaDebug X
#define CADEBUGPRINTARRAY_IBIP_TICKET(X) CaDebugPrintArray X
#else
#define CADEBUG_IBIP_TICKET(X)
#define CADEBUGPRINTARRAY_IBIP_TICKET(X)
#endif
#if defined(HASH_TABLE_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_HASH_TABLE(X) CaDebug X
#else
#define CADEBUG_HASH_TABLE(X)
#endif
#if defined(VEMM_DB_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VEMM_DB(X) CaDebug X
#else
#define CADEBUG_VEMM_DB(X)
#endif
#if defined(VECM_DB_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VECM_DB(X) CaDebug X
#else
#define CADEBUG_VECM_DB(X)
#endif
#if defined(VEMAIL_DB_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VEMAIL_DB(X) CaDebug X
#else
#define CADEBUG_VEMAIL_DB(X)
#endif
#if defined(VGS_SM_PASSIVE_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VGS_SM_PASSIVE(X) CaDebug X
#else
#define CADEBUG_VGS_SM_PASSIVE(X)
#endif
#if defined(VVT114_PROC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VVT114_PROC(X) CaDebug X
#else
#define CADEBUG_VVT114_PROC(X)
#endif
#if defined(VVT116_PROC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VVT116_PROC(X) CaDebug X
#else
#define CADEBUG_VVT116_PROC(X)
#endif
#if defined(HBSS_PROC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_HBSS_PROC(X) CaDebug X
#else
#define CADEBUG_HBSS_PROC(X)
#endif
#if defined(VVT114_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VVT114(X) CaDebug X
#else
#define CADEBUG_VVT114(X)
#endif
#if defined(VVT116_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VVT116(X) CaDebug X
#else
#define CADEBUG_VVT116(X)
#endif
#if defined(VGS_SM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_VGS_SM(X) CaDebug X
#define CADEBUGPRINTARRAY_VGS_SM(X) CaDebugPrintArray X
#else
#define CADEBUG_VGS_SM(X)
#define CADEBUGPRINTARRAY_VGS_SM(X)
#endif
#if defined(MEDIUM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_MEDIUM(X) CaDebug X
#define CADEBUGPRINTARRAY_MEDIUM(X) CaDebugPrintArray X
#else
#define CADEBUG_MEDIUM(X)
#define CADEBUGPRINTARRAY_MEDIUM(X)
#endif
#if defined(PECM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CONTEXT(X) CaDebug X
#else
#define CADEBUG_CONTEXT(X)
#endif
#if defined(HTTP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_HTTP(X) CaDebug X
#define CADEBUGPRINTARRAY_HTTP(X) CaDebugPrintArray X
#else
#define CADEBUG_HTTP(X)
#define CADEBUGPRINTARRAY_HTTP(X)
#endif
#if defined(SGW_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SGW(X) CaDebug X
#define CADEBUGPRINTARRAY_SGW(X) CaDebugPrintArray X
#else
#define CADEBUG_SGW(X)
#define CADEBUGPRINTARRAY_SGW(X)
#endif
#if defined(SURFOVRD_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SRFOVRD(X) CaDebug X
#else
#define CADEBUG_SRFOVRD(X)
#endif
#if defined(NMT104_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_NMT104(X) CaDebug X
#else
#define CADEBUG_NMT104(X)
#endif
#if defined(CWE_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CWENCRYP_DEBUG(X) CaDebug X
#define CADEBUG_CWE(X) CaDebug X
#define CADEBUGPRINTARRAY_CWE(X) CaDebugPrintArray X
#else
#define CWENCRYP_DEBUG(X)
#define CADEBUG_CWE(X)
#define CADEBUGPRINTARRAY_CWE(X)
#endif
#if defined(IRD_IDENTIFICATION_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IRD_ID(X) CaDebug X
#else
#define CADEBUG_IRD_ID(X)
#endif
#if ( defined(SSF_FORWARD_FLOW_CONTROL) || defined(SSF_API_FLOW_CONTROL) || defined(IADK) ) && defined(OUTPUT_ON)
#define CADEBUG_SSF(X) CaDebug X
#else
#define CADEBUG_SSF(X)
#endif
#if defined(SSF_OFS_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SSF_OFS(X) CaDebug X
#else
#define CADEBUG_SSF_OFS(X)
#endif
#if defined(CDI_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CDI(X) CaDebug X
#else
#define CADEBUG_CDI(X)
#endif
#if ( defined(NSS_DEBUG_ENABLED) || defined( NSS_MSG_DEBUG_ENABLED ) || defined( NSS_SIG_BYPASS ) ) && defined(OUTPUT_ON)
#define CADEBUG_NSS(X) CaDebug X
#else
#define CADEBUG_NSS(X)
#endif
#if defined(DESC_MGR_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DESCMGR(X) CaDebug X
#else
#define CADEBUG_DESCMGR(X)
#endif
#if defined(DESC_FLASH_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DESCFLSH_FC(X) CaDebug X
#else
#define CADEBUG_DESCFLSH_FC(X)
#endif
#if defined(DESC_FLASH_ERROR_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DESCFLSH_ERR_FC(X) CaDebug X
#else
#define CADEBUG_DESCFLSH_ERR_FC(X)
#endif
#if defined(DESC_FLASH_COMPRESSION_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DESCFLSH_COMP_FC(X) CaDebug X
#else
#define CADEBUG_DESCFLSH_COMP_FC(X)
#endif
#if defined(DESC_FLASH_READ_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DESCFLSH_READ_FC(X) CaDebug X
#else
#define CADEBUG_DESCFLSH_READ_FC(X)
#endif
#if defined(DESC_FLASH_WRITE_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DESCFLSH_WRITE_FC(X) CaDebug X
#else
#define CADEBUG_DESCFLSH_WRITE_FC(X)
#endif
#if defined( DESC_NVRAM_FLOW_CONTROL ) && defined(OUTPUT_ON)
#define CADEBUG_DESCNVRAM_FC(X) CaDebug X
#else
#define CADEBUG_DESCNVRAM_FC(X)
#endif
#if defined ( DESC_NVRAM_ERROR_FLOW_CONTROL ) && defined(OUTPUT_ON)
#define CADEBUG_DESCNVRAM_ERROR_FC(X) CaDebug X
#else
#define CADEBUG_DESCNVRAM_ERROR_FC(X)
#endif
#if defined(DESC_MGR_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DESCMGR(X) CaDebug X
#else
#define CADEBUG_DESCMGR(X)
#endif
#if defined(MCWE2_NVRAM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_MCWE2_NVRAM(X) CaDebug X
#define CADEBUGPRINTARRAY_MCWE2(X) CaDebugPrintArray X
#else
#define CADEBUG_MCWE2_NVRAM(X)
#define CADEBUGPRINTARRAY_MCWE2(X)
#endif
#if defined(CWE_MAN_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CWE_MAN_DEBUG(X)       CaDebug X
#define CWE_MAN_DEBUG_ARRAY(X) CaDebugPrintArray X
#else
#define CWE_MAN_DEBUG(X)
#define CWE_MAN_DEBUG_ARRAY(X)
#endif
#if defined(HDISK_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_HDISK_FC(X) CaDebug X
#else
#define CADEBUG_HDISK_FC(X)
#endif
#if defined(STB_PROP_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_STB_PROP(X) CaDebug X
#define CADEBUG_STB_PROP_ARRAY(X) CaDebugPrintArray X
#else
#define CADEBUG_STB_PROP(X)
#define CADEBUG_STB_PROP_ARRAY(X)
#endif
#if defined(RANDOM_IRDID_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_RANDOM_IRDID(X) CaDebug X
#else
#define CADEBUG_RANDOM_IRDID(X)
#endif
#if defined(CONVERT_DT_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CONVERT_DT(X) CaDebug X
#else
#define CADEBUG_CONVERT_DT(X)
#endif
#if defined(ENTCHECK_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_ENTCHECK(X) CaDebug X
#define CADEBUGPRINTARRAY_ENTCHECK(X) CaDebugPrintArray X
#else
#define CADEBUG_ENTCHECK(X)
#define CADEBUGPRINTARRAY_ENTCHECK
#endif
#if defined(SPYVER_FLOW_CONTROL) && defined(OUTPUT_ON)
#define SPYVER_DBG(X) CaDebug X
#else
#define SPYVER_DBG(X)
#endif
#if defined(FWD_PLUGIN_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_FWD_PLUGIN(X) CaDebug X
#else
#define CADEBUG_FWD_PLUGIN(x)
#endif
#if defined(WS_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_WS(X) CaDebug X
#else
#define CADEBUG_WS(x)
#endif
#if defined(WS_CTRL_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_WS_CTRL(X) CaDebug X
#else
#define CADEBUG_WS_CTRL(x)
#endif

#if defined(SOCKET_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SOCKET(X) CaDebug X
#define CADEBUG_SOCKET_ARRAY(X) CaDebugPrintArray X 
#else
#define CADEBUG_SOCKET(X)
#define CADEBUG_SOCKET_ARRAY(X) 
#endif
#if defined(IDL_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IDL(X) CaDebug X
#else
#define CADEBUG_IDL(X)
#endif

#if defined(EDM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_EDM(X) CaDebug X
#else
#define CADEBUG_EDM(X)
#endif

#if defined(FP_API_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_FP_API(X) CaDebug X
#else
#define CADEBUG_FP_API(X)
#endif

#if defined(SQLITE_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SQLITE(X) CaDebug X
#else
#define CADEBUG_SQLITE(X)
#endif

#if defined(CABR_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CABR(X) CaDebug X
#define CADEBUGPRINTARRAY_CABR(X) CaDebugPrintArray X
#else
#define CADEBUG_CABR(X)
#define CADEBUGPRINTARRAY_CABR(X)
#endif

#if defined(CHAINING_BG_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CHAINING_BG(X) CaDebug X
#else
#define CADEBUG_CHAINING_BG(X)
#endif

#if defined(CHAINING_US_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CHAINING_US(X) CaDebug X
#else
#define CADEBUG_CHAINING_US(X)
#endif

#if (defined(CHAINING_BG_FLOW_CONTROL) || defined(CHAINING_US_FLOW_CONTROL)) && defined(OUTPUT_ON)
#define CADEBUG_CHAINING_LIB(X) CaDebug X
#else
#define CADEBUG_CHAINING_LIB(X)
#endif

#if defined(IVGRM_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IVGRM_FC(X) CaDebug X
#else
#define CADEBUG_IVGRM_FC(X)
#endif
#if defined(IVG_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IVG(X) CaDebug X
#else
#define CADEBUG_IVG(X)
#endif
#if defined(IVG_API_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_IVG_API(X) CaDebug X
#else
#define CADEBUG_IVG_API(X)
#endif

#if defined(PECM_ENC_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_PECM_ENC(X) CaDebug X
#define CADEBUG_PECM_ENC_ARRAY(X) CaDebugPrintArray X
#else
#define CADEBUG_PECM_ENC(x)
#define CADEBUG_PECM_ENC_ARRAY(X)
#endif

#if defined(ECM_MON_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_ECM_MON(X) CaDebug X
#else
#define CADEBUG_ECM_MON(x)
#endif

#if defined(HDISK_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_HDISK_FC(X) CaDebug X
#else
#define CADEBUG_HDISK_FC(X)
#endif

#if defined(DSSD2_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DSSD2_FC(X) CaDebug X
#else
#define CADEBUG_DSSD2_FC(X)
#endif

#if defined(DSSP5_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DSSP5_FC(X) CaDebug X
#else
#define CADEBUG_DSSP5_FC(X)
#endif

#if defined(DSSP6_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_DSSP6_FC(X) CaDebug X
#else
#define CADEBUG_DSSP6_FC(X)
#endif

#if defined(HG_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_HG_FC(X) CaDebug X
#else
#define CADEBUG_HG_FC(X)
#endif
#if defined(C_SLAP5Y_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SLAP5Y_FC(X) CaDebug X
#else
#define CADEBUG_SLAP5Y_FC(X)
#endif
#if defined(CARD_SWDL_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_CARD_SWDL(X) CaDebug X
#else
#define CADEBUG_CARD_SWDL(X)
#endif
#if defined(SECOND_SCR_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_SECOND_SCR(X) CaDebug X
#define CADEBUG_SECOND_SCR_ARRAY(X) CaDebugPrintArray X
#else
#define CADEBUG_SECOND_SCR(X)
#define CADEBUG_SECOND_SCR_ARRAY(X)
#endif
#if defined(MR_FLOW_CONTROL) && defined(OUTPUT_ON)
#define CADEBUG_MR(X) CaDebug X
#else
#define CADEBUG_MR(X)
#endif

#endif     /*H_DBGMACRO*/


