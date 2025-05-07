/*******************************************************************************
* Copyright (C), 2003-2013, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_tsp.h
* Author:       Jollen Wang
* Version:      2.0
* Date:         2013-03-07
* Description:  SM1670 TSP module compatible layer output APIs declare header file
* History:
*               Jollen Wang   2011-12-13  v1.0 created
*               Oliver Zhang  2013-03-07  v2.0 M
*******************************************************************************/

#ifndef __SM_TSP_H
#define __SM_TSP_H

#include "hal_kl.h"
#include "sm_cp.h"

#ifdef  __cplusplus
extern "C" {
#endif

#define DEMUX_ERROR_BASE   0x00400000
#define MAX_PFLT_NUM		64
#define MAX_FILTER_SIZE		16
#define MAX_CW_SIZE			16
#if SM_CHIP_TYPE == SM_CHIP_1658
#define MAX_PFLT_SIZE		8
#define MAX_FILTER_NUM		64		// (16 hw + 48 sw)
#define MAX_HWFLT_NUM 		16
#define MAX_CW_NUM			16
#elif SM_CHIP_TYPE == SM_CHIP_1659
#define MAX_PFLT_SIZE		16
#define MAX_FILTER_NUM		64		// (32 hw + 32 sw)
#define MAX_HWFLT_NUM 		64
#define MAX_CW_NUM			32
#elif SM_CHIP_TYPE == SM_CHIP_1660
#define MAX_PFLT_SIZE     	16
#define MAX_FILTER_NUM    	32		// (32 hw)
#define MAX_HWFLT_NUM     	32
#define MAX_CW_NUM        	32
#elif SM_CHIP_TYPE == SM_CHIP_1670
#define MAX_PFLT_SIZE     	32      //pidflt size:32bytes
#define MAX_FILTER_NUM    	64		//64 secflt
#define MAX_HWFLT_NUM     	64      //64 pidflt
#define MAX_CW_NUM        	32      //32 CW slot
#endif //end SM_CHIP_TYPE == SM_CHIP_1660

typedef enum
{
	DEMUX_SECFLT_ONCE_ENABLE_SINGLE,
	DEMUX_SECFLT_ONCE_DISABLE_SINGLE,
	DEMUX_SECFLT_ONCE_ENABLE_ALL,
	DEMUX_SECFLT_ONCE_DISABLE_ALL,
}secflt_once_t;

enum
{
   DEMUX_ERROR_ARGUMENT = DEMUX_ERROR_BASE, //invalid argument
   DEMUX_ERROR_INIT,						//demux not inited
   DEMUX_ERROR_NO_RESOURCES,				//not enough hardware/software resources
   DEMUX_ERROR_OVERFLOW,  					//overflow
   DEMUX_ERROR_INVALID_SECFLT_ID,
   DEMUX_ERROR_INVALID_PIDFLT_ID,
   DEMUX_ERROR_PID_NOT_SET,					//pid not set
   DEMUX_ERROR_NULL_POINTER,
   DEMUX_ERROR_SAME_ECM_DATA,
   DEMUX_ERROR_TIMEOUT,
   DEMUX_ERROR_MEM_NOT_ENOUGH,
   DEMUX_ERROR_DESCRAMBLE_TYPE,
   DEMUX_ERROR_DEMUX_POOL_STRATEGY,
   ENGINE_ERROR_NOT_INIT  = 0x40002000,
   ENGINE_ERROR_ARGUMENT,
   ENGINE_LAYER_INVALID,
   ENGINE_CSK_INVALID
};

enum
{
	DEMUX_TRMSK_STATIS	= 0x01,		//trace statistic
	DEMUX_TRMSK_PIDFLT	= 0x02,		//trace pid filters
	DEMUX_TRMSK_FILTER 	= 0x04,		//trace filter(data/mask)
	DEMUX_TRMSK_CW 		= 0x08,		//trace control words
	DEMUX_TRMSK_MISC 	= 0x10,		//trace misc
	DEMUX_TRMSK_ENGINE  = 0x20,     // trace engine(new add)
	DEMUX_TRMSK_ALL		= 0xFF,		//trace all
};

enum
{
	DEMUX_DDM_FORBID,		//DDM forbid
	DEMUX_DDM_ALLOW,		//DDM allow
	DEMUX_DDM_ALLOW_ASC		//allow one DDM comprises a sequence of DDBs entry demux, and the first DDB must be DDB0.
};

enum
{
	DUALMODE_CWE_DISABLE,
	DUALMODE_CWE_ENABLE,
};

enum
{
	UNITE_ECMBUF = 0,
	SEPARATE_ECMBUF,
};

typedef enum //pid options
{
	PID_OPT_SOFTFLT,	            //use software filters
	PID_OPT_CONF,		            //Select descramble conformance mechanism
	PID_OPT_ONCE,		            //filter active once only
	PID_OPT_CHECK_PES_FILTERING,    //check pes filtering
	PID_OPT_CSASEL,                 //CSA version selection(new add)    only for sm1660
	PID_OPT_FULLAUTOSTOP,
	PID_OPT_ALLOWDDM,
	PID_OPT_SOFTMATCH,              //Select SW match in DSR, add by Richard, 20100528
	PID_OPT_DESCRAMBLE_ALG,         //set pidflt use specified descramble algorithm, Jollen, 20121017
	PID_OPT_DROP_PACKET,            //Drop Packet Enable/Disable
	PID_OPT_SWITCH_SUPER_SCRAMBLE_FLG,  //双重加扰输入码流的配置信号
	PID_OPT_EVENT_EN,			/* 12种PID关联事件的检测使能 */
	PID_OPT_PASS_EVT_EN		/* 成功过滤事件的检测使能 */
}pidOption_t;

typedef enum //mpeg options
{
	DEMUX_OPT_TSBUFSIZE,			//ts buffer size,default is 10k bytes.
	DEMUX_OPT_SECBUFSIZE,			//common section buffer size
	DEMUX_OPT_ECMBUFSIZE,			//ecm buffer size
	DEMUX_OPT_SECTIONFILTEREXTSIZE,
	DEMUX_OPT_CWPROTECTMODE,
	DEMUX_OPT_THROW_SAME_ECM,
	DEMUX_OPT_DESCRAMBLER_TYPE,		//CSA2.0 CSA3.0 NSA
	DEMUX_OPT_POOL_STRATEGY,
	DEMUX_OPT_SOFTMATCH_SET_PARAM,	// value1: flt index, value2: an address of struct "soft_match_t"
	DEMUX_OPT_DUALMODE_CWE,
	DEMUX_OPT_LSS_ACTIVATION_MODE,  //二次加扰激活方式设置，0:简单激活模式，由PFC中的SWH_D,SWH_E决定;1:正常激活模式，除判断PFC中SWH_D和SWH_E之外,还要进行原始SCB值等来决定是否激活
	DEMUX_OPT_MONITOR_INTERVAL,     //设置TSP1异常检测监视器时间间隔，单位:ms
	DEMUX_OPT_UPDATE_KLHANDLE,      //在以请求方式使用KL时，更新当前KL handle
}demuxOption_t;

typedef enum     // APP可配的CW模式, 请参照cwProtectMode_t
{
	APP_ENCRYPTED_MODE,    // 加密的控制字保护模式
	APP_CLEAR_MODE         // 透明的控制字保护模式
}CWAppProtectMode_t;

typedef enum
{
   ENGINE_LAYER_ZERO,
   ENGINE_LAYER_ONE,
   ENGINE_LAYER_TWO,
   ENGINE_LAYER_THREE,
   ENGINE_LAYER_FOUR,
   ENGINE_LAYER_FIVE
}engine_layer_t;

typedef enum
{
   ENGINE_DES_ECB,
   ENGINE_DES_CBC,
   ENGINE_TDES_ECB,
   ENGINE_TDES_CBC,
   ENGINE_AES_ECB,
   ENGINE_AES_CBC,
}engine_algorithm_t;

//+++_s20121113,Jollen, add for Irdeto CA to init KL engine use DOB function
typedef enum
{
    ENGINE_RTK_SK0, //KL root key from SK0
    ENGINE_RTK_DOB, //KL root key form DOB result
}engine_rootkey_t;
//+++_e20121113

typedef enum
{
	DESCRAMBLE_TYPE_CURRENT = 0x00,
	DESCRAMBLE_TYPE_CSA20 = 0x01,   //ESA
	DESCRAMBLE_TYPE_CSA30,          //ESA
	DESCRAMBLE_TYPE_SYNAMEDIA_AES,  //ESA
	DESCRAMBLE_TYPE_NSA,            //LSD descrambler
	DESCARMBLE_TYPE_ATIS_IDSA,      //+++20121013,Jollen,for Viaccess CA ATIS_IDSA descramble algorithm
	DESCARMBLE_TYPE_AES_CBC,        //+++20120828,Jollen,for Irdeto CA AES_128_CBC_IV descramble algorihtm
	DESCARMBLE_TYPE_AES_ECB,        //+++20121019,Jollen
}DescramblerAlg_t;

enum
{
	DEMUX_POOL_STRATEGY_DISCARD_ALL_OLD_PACKS = 0x01,
	DEMUX_POOL_STRATEGY_DISCARD_NEW_PACK = 0x02,
};

enum
{
	EMM_MATCH = 0x01,
	EMM_NOMATCH = 0x02,
};

//+++_s20120921,Jollen,add for separate private EMM filtering callback function
typedef enum
{
    PRIVATE_EMMFLT_MSG_EMMBUF_CNT = 0x4ul,           //private EMM buffer count
    PRIVATE_EMMFLT_MSG_EMM_ARRIVED,                  //private EMM arrive message
    PRIVATE_EMMFLT_MSG_EMM_OVERFLOW,                 //private EMM overflow message
}private_emmflt_callback_msg_t;

typedef int (*private_emm_callback_func_t)(private_emmflt_callback_msg_t i_msg, void *i_param);
//+++_e20120921

//emm filtering mode select, for NDS or Comvenient
typedef enum
{
    EMM_MOD_NDS,                                //for NDS EMM filtering
    EMM_MOD_VERIMATRIX,                         //for Verimatrix EMM filtering
}private_emmflt_mod_t;

//TID filtering mode
typedef enum
{
    EMM_PACKETS_IRGNORE           = 0x00,          //'00', ignore EMM packets
    EMM_PACKETS_ACCEPT            = 0x01,          //'01', accept all EMM packets
    EMM_PACKETS_ADDRESS_FILTERING = 0x02,          //'10', private EMM addressing filtering
    EMM_PACKETS_REJECT            = 0x03,          //'11', reject all emm packets
}tid_flg_t;

//emm filter type, vaule of CAM_EMM_CTRL_ID
typedef enum
{
    EMM_LABEL_00,
    EMM_LABEL_01,
    EMM_LABEL_02,
    EMM_LABEL_03,
}private_emmflt_type_t;

//emm filter struct definition
typedef struct
{
    private_emmflt_type_t m_flt_type;
    unsigned char m_addr[4];
    unsigned char m_addr_mask[4];
}private_emmflt_def_t;

//private emm filter structure
typedef struct
{
    private_emmflt_mod_t m_flt_mode;                //EMM filtering: NDS/Comvenient
    unsigned long m_pid;                            //EMM pid
    unsigned long m_num_of_flts;                    //total emm filter number, NDS: max 8 filters, Comvenient: max 32 filters
    unsigned char m_tid[16];
    tid_flg_t m_tid_flg[16];
    private_emmflt_def_t m_flt[32];
}private_emmflt_t;

typedef struct
{
	unsigned char m_bTableId;
	unsigned char m_bMatchLen;
	unsigned char m_abMatchData[4];
}soft_match_t;

//+++_s20121114,Jollen,add for merge primary PID & secondary PID
typedef enum
{
    MERGED_CONTINUE_COUNTER_MODE,
    SEPARATE_CONTINUE_COUNTER_MODE,
}ContinueCounterMod_t;
//+++_e20121114

typedef enum
{
    SM_PID_TYPE_PSI,                                  //PSI pid type(filter)
    SM_PID_TYPE_PES,                                  //PES pid type(descrambler)
    SM_PID_TYPE_CP,                                   //rescrambler pid type
    SM_PID_TYPE_DOWNLOAD,                             //OTA download
    SM_PID_TYPE_PRIVATE_EMM,                          //private EMM do not need send to cbuf
}pidType_t;

#define tspOption_t demuxOption_t

typedef enum
{
	TSP_FORMAT_188,	//format for 188 bytes
	TSP_FORMAT_192,	//format for 192 bytes
}tspFormat_t;

typedef enum//TSP Identifier
{
	TSP_ID1 = 0x01,	//indicate  TSP 1
	TSP_ID2		    //indicate  TSP 2
}tspIdentifier_t;

typedef enum//Keyladder Identifier
{
	KL_ID1 = 0,	//Indicate KeyLadder 1
	KL_ID2,     //Indicate KeyLadder 2
}klIdentifier_t;

typedef enum
{
	TSP_TS_SRC_HOST1,
	TSP_TS_SRC_HOST2,
	TSP_TS_SRC_TSB1,
	TSP_TS_SRC_TSB2,
}tspSource_t;

typedef enum
{
	TSP_OUT_MODE_WITH_FRE_NO_DELAY,//随路时钟频率，随路时序输出
	TSP_OUT_MODE_WITH_FRE_FIXED_DELAY,//随路时钟频率，固定延迟输出
	TSP_OUT_MODE_NOT_OUTPUT_BUF_DATA,//非法设置(缓存数据不被输出)	
	TSP_OUT_MODE_FIX_FRE_FIX_DELAY,	//固定时钟频率，固定延迟输出
}tspOutMode_t;

typedef int (*monitorCallbackfn)(int i_msg, void* i_param);

unsigned long SM_TSPInit(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPSetOptions      
 *Description:  Set The TSP Options
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *              i_optId -   As tspOption_t defined.
 *              i_value1-   Value of some Options as 
 *                          DEMUX_OPT_TSBUFSIZE,DEMUX_OPT_SECBUFSIZE,
 *                          DEMUX_OPT_ECMBUFSIZE,DEMUX_OPT_DESCRAMBLER_TYPE,
 *                          DEMUX_OPT_CWPROTECTMODE.
 *              i_param-    if i_optId use DEMUX_OPT_RECBUF or DEMUX_OPT_PLAYBUF,
 *                          this parameter is used and you should use struct bufInfo_t.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *              DEMUX_ERROR_NO_PERMISSIONS- No Permissions.
 *              DEMUX_ERROR_NO_RESOURCES-   No Resource.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPSetOptions(tspIdentifier_t i_tspId, tspOption_t i_optId, unsigned long i_value1, unsigned long i_value2);

unsigned long SM_TSPSectionFilterSet(tspIdentifier_t i_tspId,
                                     unsigned char i_filterId,
                                     const unsigned char* i_matchPattern,
                                     const unsigned char* i_maskPattern,
                                     unsigned char i_patternLength);
                              
unsigned long SM_TSPPidFilterSet(tspIdentifier_t i_tspId,
                                 unsigned long i_pid,
                                 const unsigned char* i_filterIdList,
                                 unsigned char i_filterIdListLength,
                                 pidType_t i_pidType);

unsigned long SM_TSPPidFiltersAdd(tspIdentifier_t i_tspId,
                                  unsigned long i_pid,
                                  const unsigned char* i_filterIdList,
                                  unsigned char i_filterIdListLength,
                                  pidType_t i_pidType);

unsigned long SM_TSPPidFiltersRemove(tspIdentifier_t i_tspId,
                                     unsigned long i_pid,
                                     const unsigned char* i_filterIdList,
                                     unsigned char i_filterIdListLength);

unsigned long SM_TSPPidStart(tspIdentifier_t i_tspId, unsigned long i_pid);

unsigned long SM_TSPPidStop(tspIdentifier_t i_tspId, unsigned long i_pid);
unsigned long SM_TSPPidRemove(tspIdentifier_t i_tspId, unsigned long i_pid);

unsigned long SM_TSPPidLinkToRescrambler(tspIdentifier_t i_tspId, unsigned long i_pid);
unsigned long SM_TSPPidDeLinkToRescrambler(tspIdentifier_t i_tspId, unsigned long i_pid);

unsigned long SM_TSPPidOptionsSet(tspIdentifier_t i_tspId,
                                  unsigned long i_pid, pidOption_t i_optId,
                                  unsigned long i_value1, unsigned long i_value2);

unsigned long SM_TSPDataGet(tspIdentifier_t i_tspId, unsigned long* io_pid, unsigned char* o_dataBuf, 
                            unsigned long* io_length, unsigned long  i_timeout);

unsigned long SM_TSPEcmDataGet(tspIdentifier_t i_tspId,
                               unsigned long* io_pid, unsigned char* io_dataBuf,
                               unsigned long* io_length, unsigned long  i_timeout);

unsigned long SM_TSPNonEcmDataReceive(tspIdentifier_t i_tspId,
                                      unsigned long*  io_pid, unsigned char** io_address,
                                      unsigned long*  io_length, unsigned long   i_timeout);

unsigned long SM_TSPEcmDataReceive(tspIdentifier_t i_tspId,
                                   unsigned long*  io_pid, unsigned char** io_address,
                                   unsigned long*  io_length, unsigned long   i_timeout);

unsigned long SM_TSPNonEcmBufRelease(tspIdentifier_t i_tspId);

unsigned long SM_TSPEcmBufRelease(tspIdentifier_t i_tspId);

unsigned long SM_TSPControlWordSet(tspIdentifier_t i_tspId, klIdentifier_t i_klId,
                                   unsigned char   i_cwSlot, DescramblerAlg_t i_descrambleAlg,
                                   unsigned char   i_isOdd, unsigned char*  i_pbControlWord,
                                   unsigned long   i_nCWLen, CWAppProtectMode_t i_appCWMode);

unsigned long SM_TSPPidControlWordSet(tspIdentifier_t i_tspId, unsigned long   i_pid, unsigned char   i_cwSlot);

unsigned long SM_TSPLsdAesIvSet(tspIdentifier_t i_tspId, unsigned char i_isOdd, const unsigned char* i_pIv);

unsigned long SM_KLCfg(klIdentifier_t i_klId, hal_kl_cfg_t *i_kl_cfg);

unsigned long SM_KLAuthKeySet(klIdentifier_t i_klId, const unsigned char*  i_pData,
                              unsigned long   i_dataLen, unsigned long   i_isClear);

unsigned long SM_KLSessKeySet(klIdentifier_t i_klId, const unsigned char *i_pData,
                              unsigned long i_dataLen, unsigned long i_isClear);

/*******************************************************************************
* Function:     SM_TSPSourceSelect
* Description:  Select the source Input of  the TSP.
* Input:        i_src:	source input(host1/host2/tsb1/tsb2)
                i_tspId:	The Identifier of the TSP (TSP1/TSP2)
* Output:       None
* Return:       OK                   
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPSourceSelect(tspIdentifier_t i_tspId, tspSource_t i_src);

/*******************************************************************************
* Function:     SM_TSPToHostModeSet
* Description:  TSP output to Host Mode Configure..
* Input:        i_tspId:	The Identifier of the TSP (TSP1/TSP2).
                i_mode:	output mode select.
* Output:       None
* Return:       OK                   
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPToHostModeSet(tspIdentifier_t i_tspId, tspOutMode_t i_mode);

/*******************************************************************************
* Function:     SM_TSPTsOutDisable
* Description:  Disable CAM output TS stream.
* Input:        i_tspId:	The Identifier of the TSP (TSP1/TSP2).
* Output:       None
* Return:       OK
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPTsOutDisable(tspIdentifier_t i_tspId);

/*******************************************************************************
* Function:     SM_TSPTsOutEnable
* Description:  Enable CAM output TS stream.
* Input:        i_tspId:	The Identifier of the TSP (TSP1/TSP2).
* Output:       None
* Return:       OK
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPTsOutEnable(tspIdentifier_t i_tspId);

/*******************************************************************************
* Function:     SM_TSPOutputClkSet
* Description:  Set TSP output Clock..
* Input:        i_tspId:	The Identifier of the TSP (TSP1/TSP2).
*               i_clk:	The Clock to Set (unit is Kilometer)recommend value is 2000.
* Output:       None
* Return:       OK
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPOutputClkSet(tspIdentifier_t i_tspId, unsigned long i_clk);

/*******************************************************************************
* Function:     SM_TSPOutputFixedDelaySet 
* Description:  Set TSP Output Fixed Delay,when select mode as 1/3.
* Input:        i_tspId:	The Identifier of the TSP (TSP1/TSP2).
*               i_cycle:	The value to set to TSP(unit is TSP Cycle)
* Output:       None
* Return:       OK                  
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPOutputFixedDelaySet(tspIdentifier_t i_tspId, unsigned long i_cycle);

/*******************************************************************************
* Function:     SM_TSPRecordFormatSet
* Description:  Set PVR or Timeshift Record Format.
* Input:        i_tspId:	The Identifier of the TSP (TSP1/TSP2).
*               i_format:	The value of format to set to TSP.
* Output:       None
* Return:       OK                   
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPRecordFormatSet(tspIdentifier_t i_tspId, tspFormat_t i_format);

/*******************************************************************************
* Function:     SM_TSPPlayFormatSet
* Description:  Set PVR or Timeshift Play Format.
* Input:        i_tspId:	The Identifier of the TSP (TSP1/TSP2).
*               i_format:	The value of format to set to TSP.
* Output:       None
* Return:       OK                   
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPPlayFormatSet(tspIdentifier_t i_tspId, tspFormat_t i_format);

/*******************************************************************************
* Function:     SM_TSPTimerCountSwitch
* Description:  Switch The TSP Timer Count.
* Input:        i_tspId:	The Identifier of the TSP (TSP1/TSP2).
*               i_enable: 1---Enable TSP Timer Count  & 0---Disable TSP Timer Count.
* Output:       None
* Return:       OK                   
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPTimerCountSwitch(tspIdentifier_t i_tspId, unsigned char i_enable);

/*******************************************************************************
* Function:     SM_TSPTimeStampSet
* Description:  Set Time Stamp.
* Input:        i_tspId:	The Identifier of the TSP (TSP1/TSP2),this function the param is not use.
*               i_time：	The value to set to the tsp time stamp register.
* Output:       None
* Return:       OK                   
* Notice:       None
*******************************************************************************/
unsigned long SM_TSPTimeStampSet(tspIdentifier_t i_tspId, unsigned long i_time);

unsigned long SM_TSPTimeStampGet(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPSoftReset      
 *Description:  软件复位 TSP(全局寄存器某些配置修改后,需要软复位TSP才能正常工作,如包的屏蔽配置).
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       OK
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPSoftReset(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPPktDropRulesCfg      
 *Description:  Configure the Packet Drop rules of TSP.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *              i_rules-    drop rules option
 *                          bit value set to 1 indicate Drop enable,others Packet pass.
 *                          bit0:   正常长度但PID过滤未通过之包丢弃使能
 *                          bit1:   正常长度但PID过滤屏蔽之包丢弃使能.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPPktDropRulesCfg(tspIdentifier_t i_tspId, unsigned long i_rules);

/*******************************************************************************
 *Function:     SM_TSPO2bPktNumReset      
 *Description:  Clear The o2b_pkt_num register.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPO2bPktNumReset(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPO2bPktNumGet      
 *Description:  Get the o2b Packet Numbers.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       Pkt Number
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPO2bPktNumGet(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPCounterEnable      
 *Description:  Enable inner Counter to Count.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPCounterEnable(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPCounterDisable      
 *Description:  Disable Counter.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPCounterDisable(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPMonitorEnable      
 *Description:  Enable TSP Monitor.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPMonitorEnable(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPMonitorDisable      
 *Description:  Disable TSP Monitor.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPMonitorDisable(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPExceptionProcRegister      
 *Description:  Function Call by Monitor, defined by user.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *              i_func -    Function to be call, When TSP Not Get Packet.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPExceptionProcRegister(tspIdentifier_t i_tspId, monitorCallbackfn i_func);

/*******************************************************************************
 *Function:     SM_TSPExceptionProcUnregister      
 *Description:  Remove Monitor call back.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPExceptionProcUnregister(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPO2hIntEnable      
 *Description:  Enable TSP o2h Interrupt.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPO2hIntEnable(tspIdentifier_t i_tspId);

/*******************************************************************************
 *Function:     SM_TSPO2hIntDisable      
 *Description:  Disable TSP o2h Interrrupt.
 *Input:        i_tspId -   The Identifier of the TSP.
 *                          TSP_ID1:    Indicate TSP1;
 *                          TSP_ID2:    Indicate TSP2.
 *Output:       None.
 *Return:       OK
 *              DEMUX_ERROR_ARGUMENT-   Imported invalid parameters.
 *Notice:
 *
*********************************************************************************/
unsigned long SM_TSPO2hIntDisable(tspIdentifier_t i_tspId);

unsigned long SM_TSPMergePid(   tspIdentifier_t i_tspId,
                                unsigned long i_prim_pid,
                                unsigned long i_secondary_pid,
                                ContinueCounterMod_t i_cc_mode);
unsigned long SM_TSPUnMergePid(tspIdentifier_t i_tspId, unsigned long i_prim_pid);
unsigned long SM_TSPCPPidStart(tspIdentifier_t i_tspId, unsigned short i_pid);
unsigned long SM_TSPCPPidStop(tspIdentifier_t i_tspId, unsigned short i_pid);
unsigned long SM_TSPCPDesKeySet(tspIdentifier_t i_tspId, klIdentifier_t i_klId, CP_KEY_TYPE i_keytype,
                                unsigned char *i_key, unsigned short i_keylength);
unsigned long SM_TSPCPAesCIvSet(tspIdentifier_t i_tspId, CP_KEY_TYPE i_keytype, unsigned char *i_civ, unsigned long i_len);
unsigned long SM_TSPCPAesKeySet(tspIdentifier_t i_tspId, klIdentifier_t i_klId, CP_KEY_TYPE i_keytype, unsigned char* i_key, 
                                unsigned char* i_civ,unsigned short i_keylength);
unsigned long SM_TSPCPEncryptArithSelect(tspIdentifier_t i_tspId, unsigned char i_arith);
unsigned long SM_TSPCPKeySelect(tspIdentifier_t i_tspId, CP_KEY_TYPE i_keytype);
unsigned long SM_TSPEmmFltCallbackFuncRegister(tspIdentifier_t i_tspId, private_emm_callback_func_t i_func);
unsigned long SM_TSPEmmFltInit(tspIdentifier_t i_tspId, unsigned long i_emmbuf_cnt);
unsigned long SM_TSPEmmFltSet(tspIdentifier_t i_tspId, private_emmflt_t *i_emmflt);
unsigned long SM_TSPEmmFltStart(tspIdentifier_t i_tspId);
unsigned long SM_TSPEmmFltStop(tspIdentifier_t i_tspId);
unsigned long SM_TSPEmmRecv(tspIdentifier_t i_tspId, unsigned char **io_buf);
unsigned long SM_TSPEmmBufRelease(tspIdentifier_t i_tspId, unsigned char *i_emmbuf);
unsigned long SM_TSPEmmBufCleanup(tspIdentifier_t i_tspId);                       
#ifdef TSP_WATERMARK_OPEN/* WATERMARKING[2013/06/07]增加水印功能 */
unsigned long SM_TSPReqTargetPidFlt(tspIdentifier_t i_tspId, unsigned long i_index, unsigned long i_pid);
unsigned long SM_TSPReleaseTargetPidFlt(tspIdentifier_t i_tspId, unsigned long i_index);
#endif

//+++_s20130408,Jollen, APIs for TS packet replace function
//APP prepared TS packet buffer结构定义，设计成环形FIFO结构
typedef struct {
    unsigned long m_payload[188/4];
}tsPacketBuf_t;

typedef struct {
    tsPacketBuf_t *m_buf;
    unsigned long m_size;
    unsigned long m_head;
    unsigned long m_tail;
}appPrepardTsPacketFIFO_t;

//用于给TS包替换引擎设置选项，如TS包替换策略:当APP还未准备好要替换的包时，采取不替换还是使用空包代替
typedef enum {
    SM_TS_REPLACE_STRATEGY_IGNORE = 0ul,
    SM_TS_REPLACE_STRATEGY_REPLACE_BY_NULL_PACKET,
}tsReplaceStrategy_t;

typedef enum {
    SM_TSREPLACE_ENGINE_OPT_TS2_PIPE_SIZE,      //TS2 pipe FIFO大小，每个node单位为80*192B,15K
    SM_TSREPLACE_ENGINE_OPT_PROC_STRATEGY,      //包替换策略，0:未准备好时不替换;1:未准备好时使用空包替换
    SM_TSREPLACE_ENGINE_OPT_INSTALL_APPBUF,     //设置APP prepared buffer
}tsReplaceOpt_t;

unsigned long SM_TsPacketReplaceOptionSet(tsReplaceOpt_t i_opt, unsigned long i_val1, unsigned long i_val2);
unsigned long SM_TsPacketReplaceEngineInit(void);
unsigned long SM_TsPacketReplaceStart(unsigned long i_pid);
unsigned long SM_TsPacketReplaceStop(unsigned long i_pid);
//+++_e20130408

//+++_s20130731,Jollen,add for Novel SuperTV fingerprint function
/*******************************************************************************
* Function:     SM_NSFpInit
* Description:  Initialization fingerprint module.
* Input:        i_tsNodeCnt - Low level buffer node count, each node contains 80
*                             TS packets, and 1 packet is 192bytes.
* Output:       None.
* Return:       OK     - Initialization successed.
*               Others - Initialization failed.
* Notice:       For Novel Super TV fingerprint function use.
*******************************************************************************/
unsigned long SM_NSFpInit(unsigned long i_tsNodeCnt);

/*******************************************************************************
* Function:     SM_NSFpBFrameBufInstall
* Description:  Install the buffer address of the B frame data.
* Input:        i_bFrame - Pointer to the B frame data buffer.
*               i_size   - Size of the B frame data.
* Output:       None.
* Return:       OK                            - Install B frame data buffer successed.
*               HAL_COMMON_ERROR_NULL_POINTER - If i_bFrame is NULL pointer.
*               HAL_TSP_ERROR_ARGUMENT        - If i_size is 0.
* Notice:       For Novel Super TV fingerprint function use.
*******************************************************************************/
unsigned long SM_NSFpBFrameBufInstall(unsigned char *i_bFrame, unsigned long i_size);

/*******************************************************************************
* Function:     SM_NSFpEsPidSet
* Description:  Set ES PID that contains the B frame data.
* Input:        i_pid - Target PID value of the ES that contains B frame data.
* Output:       None.
* Return:       OK                        - Operation successed.
*               HAL_TSP_ERROR_PID_NOT_SET - If target PID is not set.
* Notice:       For Novel Super TV fingerprint function use.
*******************************************************************************/
unsigned long SM_NSFpEsPidSet(unsigned long i_pid);

/*******************************************************************************
* Function:     SM_NSFpLaunchBframeInject
* Description:  Launch an operation for injecting B frame data to TS stream.
* Input:        None.
* Output:       None.
* Return:       None.
* Notice:       For Novel Super TV fingerprint function use.
*******************************************************************************/
void SM_NSFpLaunchBframeInject(void);
//+++_e20130731

#ifdef  __cplusplus
}
#endif

#endif // __SM_TSP_H
