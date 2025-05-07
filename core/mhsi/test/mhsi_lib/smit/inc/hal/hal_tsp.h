/*******************************************************************************
* Copyright (C), 2003-2011, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_tsp.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2011-12-22
* Description:  SM1670 TSP1 & TSP2 module HAL output types header file
* History:
*               Jollen Wang  2011-12-22  v1.0 created
*******************************************************************************/

#ifndef __HAL_TSP_H
#define __HAL_TSP_H

#include "hal_errors.h"
#include "hal_issue.h"                      //CW mode type
#include "hal_common.h"                     //callback func type
#include "hal_kl.h"

#ifdef  __cplusplus
extern "C" {
#endif

/*******************TSP PID filter configure macro definition******************/
//options for setting pidflt
#define HAL_PID_MASK_FULL                   0x1FFFul

#define HAL_PIDFLT_OUTPUT_ENABLE            (0x1ul << 26)       //switch E on,解扰后的数据允许输出
#define HAL_PIDFLT_OUTPUT_DISABLE           (0x0ul << 26)       //switch E off,解扰后的数据不允许输出

#define HAL_BPYS_SECFLT_ENABLE              (0x1ul << 27)       //section filter bypass enable
#define HAL_BPYS_SECFLT_DISABLE             (0x0ul << 27)       //section filter bypass disable

#define HAL_DESC_ONLY_CBUF_ENABLE           (0x1ul << 28)       //使能LSS加扰前的数据只写入cpu
#define HAL_DESC_ONLY_CBUF_DISABLE          (0x0ul << 28)       //禁止LSS加扰前的数据只写入cpu

#define HAL_PIDFLT_ONCE_ENABLE              (0x1ul << 29)       //pidflt once enable
#define HAL_PIDFLT_ONCE_DISABLE             (0x0ul << 29)       //pidflt onve disable

#define HAL_SEND_CBUF_ENABLE                (0x1ul << 31)       //data before lss send to cpubuf enable
#define HAL_SEND_CBUF_DISABLE               (0x0ul << 31)       //data before lss send to cpubuf disable

//options for set section filter
#define HAL_SECFLT_ONCE_ENABLE              (0x1ul << 0)
#define HAL_SECFLT_ONCE_DISABLE             (0x0ul << 0)
#define HAL_SECFLT_ADD                      (0x1ul << 1)
#define HAL_SECFLT_SET                      (0x0ul << 1)

#define NULL_PID                            0x1FFFul
#define INVALID_PID                         -1

#define HAL_COMVENIENT_EMMFLT_CNT           32        //20130315,Jollen,add for Comvenient EMM filtering

//TSP1 module error code enum define
typedef enum
{
    HAL_TSP_ERROR_ARGUMENT = HAL_TSP_ERROR_BASE,      //invalid argument
    HAL_TSP_ERROR_NULL_POINTER,                       //null pointer
    HAL_TSP_ERROR_OVERFLOW,                           //overflow
    HAL_TSP_ERROR_TIMEOUT,
    HAL_TSP_ERROR_NOT_INIT,                           //tsp not init
    HAL_TSP_ERROR_NO_PERMISSIONS,                     //no permissions
    HAL_TSP_ERROR_NO_RESOURCES,                       //not enough hardware/software resources
    HAL_TSP_ERROR_BUF_BUSYING,                        //buffer is busying
    HAL_TSP_ERROR_SOFT_MATCH_FAILED,                  //PSI header_len <= 3, soft match failed
    HAL_TSP_ERROR_PID_NOT_SET,                        //pid not set
    HAL_TSP_ERROR_EMM_FILTER_NOT_INIT,
    HAL_TSP_ERROR_CW_MODE,
    HAL_TSP_ERROR_CW_POLARITY,
    HAL_TSP_ERROR_CW_INDEX,
    HAL_TSP_ERROR_DESCREMBLER,
    HAL_TSP_ERROR_DESCRAMBLER_ALG,
    HAL_TSP_ERROR_DESCRAMBLER_NOT_INIT,               //descrambler is not init
    HAL_TSP_ERROR_DESCRAMBLE_TYPE,
    HAL_TSP_ERROR_SCRAMBLER_NOT_INIT,
    HAL_TSP_ERROR_SCRAMBLER_NO_INPUT,
    HAL_TSP_ERROR_SCRAMBLER_ALG,
    HAL_TSP_ERROR_SCRAMBLER_CCK_MOD,
    HAL_TSP_ERROR_SCRAMBLER_CCK_POLARITY,
    HAL_TSP_ERROR_KEYLADDER_NOT_INIT,                 //keyladder is not init
    HAL_TSP_ERROR_KEYLADDER_ALGORITHM,
    HAL_TSP_ERROR_KEYLADDER_LAYER,
    HAL_TSP_ERROR_INVALID_OUTPUT_MODE,
    HAL_TSP_ERROR_NO_EFFECT_OPERATION,
    HAL_TSP_ERROR_INVALID_DESTINATION,
}hal_tsp_err_t;

//TSP CBUF相关中断控制,在CBUF初始化时设置
typedef enum {
    HAL_TSP_CBUF_INT_NEW_DATA_IN = (1ul << 18),
    HAL_TSP_CBUF_INT_FULL        = (1ul << 17),
    HAL_TSP_CBUF_INT_LOST_PACKET = (1ul << 16),
}ha_tsp_cbuf_int_t;

/*****************TSP1 & TSP2 module output data type define*******************/
//pid type
typedef enum
{
    HAL_PID_TYPE_PSI,                                  //PSI pid type(filter)
    HAL_PID_TYPE_PES,                                  //PES pid type(descrambler)
    HAL_PID_TYPE_CP,                                   //rescrambler pid type
    HAL_PID_TYPE_DOWNLOAD,                             //OTA download
    HAL_PID_TYPE_PRIVATE_EMM,                          //private EMM do not need send to cbuf
}hal_pid_type_t;

//descrambler
typedef enum
{
    HAL_LSS_SCREMBLE_NONE = 0ul,    //LSS scrambler disable
    HAL_LSS_CPCMI_LSA_CBC_MDI,      //configure as 0
    HAL_LSS_CPCMI_LSA_CBC_MDD,      //configure as 2
    HAL_LSS_MICROSOFT_DRM,          //configure as 7
    HAL_LSS_DTCP_CLEAR,             //configure as 8
    HAL_LSS_DTCP_SCRAMBLED,         //configure as 9
    HAL_LSS_AES_CBC_CLEAR_TAIL,     //configure as a(CI+ AES)
    HAL_LSS_DES_ECB_CLEAR_TAIL,     //configure as b
    HAL_LSS_AES_ECB_CLEAR_TAIL,     //configure as c
    HAL_LSS_TDES_ECB_CLEAR_TAIL,    //configure as d
    HAL_LSS_CHINA_CI20_CBC,         //configure as e
    HAL_LSS_CHINA_CI20_FFM,         //configure as f
}hal_lss_alg_t;

typedef enum
{
    HAL_LSD_CPCM_LSA_CBC_MDI,       //configure as 0,1660: NSA_MDI, 0,default
    HAL_LSD_CPCM_LSA_CBC_MDD,       //configure as 2,1660: NSA_MDD, 1
    HAL_LSD_CPCM_LSA_RCBC_MDI,      //configure as 4
    HAL_LSD_CPCM_LSA_RCBC_MDD,      //configure as 6
    HAL_LSD_ATIS_IDSA,              //configure as 8
    HAL_LSD_AES_CBC_CLEAR_TAIL,     //configure as a(CI+ AES)
    HAL_LSD_AES_ECB_CLEAR_TAIL,     //configure as c
    HAL_LSD_DESCREMBLE_NONE,        //LSD descrambler is not effect
}hal_lsd_alg_t;

typedef enum
{
    HAL_ESA_DVB_CPCMI_LSA_CBC_MDI,  //bit[83:77] configure as 0x00
    HAL_ESA_SYNAMEDIA_AES,          //bit[83:77] configure as 0x10
    HAL_ESA_AES_ECB_CLEAR_TAIL,     //bit[83:77] configure as 0x30
    HAL_ESA_DVB_CSA_12,             //bit[83:77] configure as 0x01, no conformance
    HAL_ESA_DVB_CSA_20,             //bit[83:77] configure as 0x05, with conformance
    HAL_ESA_DVB_CSA_30,             //bit[83:77] configure as 0x06
    HAL_ESA_DESCREMBLE_NONE,        //ESA descrambler is not effect
}hal_esa_alg_t;

typedef enum
{
    HAL_TSP_LSD = 0ul,
    HAL_TSP_ESA,
}hal_descrambler_t;

typedef enum
{
    HAL_POLARITY_EVEN,
    HAL_POLARITY_ODD,
    HAL_POLARITY_CLEAR,
}hal_polarity_t;

//app control CW mode
typedef enum
{
    HAL_APP_CW_MOD_CLEAR = 0ul,
    HAL_APP_CW_MOD_ENCRYPTED,
}hal_app_cw_mod_t;

//TSP1 module callback function message
typedef enum
{
    HAL_MSG_TSP_ECM_ARRIVAL = 0ul,                    //common ECM section arrive message
    HAL_MSG_TSP_NONECM_ARRIVAL,                       //common section arrive message
    HAL_MSG_TSP_PRIVATE_ECMBUF_PAIRS,                 //private ECM buffer pairs notify message
    HAL_MSG_TSP_PRIVATE_ECM_ARRIVED,                  //private ECM arrived
    HAL_MSG_TSP_PRIVATE_EMMBUF_CNT,                   //private EMM buffer count
    HAL_MSG_TSP_PRIVATE_EMM_ARRIVED,                  //private EMM arrive message
    HAL_MSG_TSP_PRIVATE_EMM_OVERFLOW,                 //private EMM overflow message
}hal_tsp_callback_msg_t;

//emm filtering mode select, for NDS or Comvenient
typedef enum
{
    HAL_EMMFLT_MOD_NDS,                                //for NDS EMM filtering
    HAL_EMMFLT_MOD_COMVENIENT,                         //for Comvenient EMM filtering
}hal_private_emmflt_mod_t;

//TID filtering mode
typedef enum
{
    HAL_IRGNORE_EMM_PACKETS           = 0x00,          //'00', ignore EMM packets
    HAL_ACCEPT_EMM_PACKETS            = 0x01,          //'01', accept all EMM packets
    HAL_ADDRESS_FILTERING_EMM_PACKETS = 0x02,          //'10', NDS private EMM filtering
    HAL_REJECT_EMM_PACKETS            = 0x03,          //'11', reject all emm packets
}hal_tid_flg_t;

//emm filter type, vaule of CAM_EMM_CTRL_ID
typedef enum
{
    HAL_LABEL_00,
    HAL_LABEL_01,
    HAL_LABEL_02,
    HAL_LABEL_03,
}hal_private_emmflt_type_t;

//emm filter struct definition
typedef struct
{
    hal_private_emmflt_type_t m_flt_type;
    unsigned char m_addr[4];
    unsigned char m_addr_mask[4];
}hal_private_emmflt_def_t;

//private emm filter structure
typedef struct
{
    hal_private_emmflt_mod_t m_flt_mode;               //EMM filtering: NDS/Comvenient
    unsigned long m_pid;                               //EMM pid
    unsigned long m_num_of_flts;                       //total emm filter number, NDS: max 8 filters, Comvenient: max 32 filters
    unsigned char m_tid[16];
    hal_tid_flg_t m_tid_flg[16];
    hal_private_emmflt_def_t m_flt[32];
}hal_private_emmflt_t;

//TS source select:Host1/Host2/TSB1/TSB2
typedef enum
{
    HAL_TSP_SOURCE_HOST1 = 0ul,
    HAL_TSP_SOURCE_HOST2,
    HAL_TSP_SOURCE_TSB1,
    HAL_TSP_SOURCE_TSB2,
}hal_tsp_source_t;

//TS destination select:Host1/Host2/TSB, TSP1 no OBUF
typedef enum
{
    HAL_TSP_DEST_HOST1 = 0ul,
    HAL_TSP_DEST_HOST2,
    HAL_TSP_DEST_TSB,
}hal_tsp_dest_t;

//TS output mode
typedef enum
{
    HAL_TSP_OUTPUT_MOD_FOLLOW_CLK_FOLLOW_SCHEDULE = 0ul, //随路时钟，随路时序输出
    HAL_TSP_OUTPUT_MOD_FOLLOW_CLK_FIXED_DELAY,           //随路时钟，固定延迟输出
    HAL_TSP_OUTPUT_MOD_DISABLE_OUTPUT,                   //非法设置，只缓存不输出
    HAL_TSP_OUTPUT_MOD_FIXED_CLK_FIXED_DELAY,            //固定时钟，固定延迟输出
}hal_tsp_output_t;

//play/record TS format
typedef enum
{
    HAL_TS_FORMAT_188B = 0ul,
    HAL_TS_FORMAT_192B,
}hal_ts_format_t;

//TSP全局配置结构
typedef struct
{
    hal_tsp_source_t m_source;                        //TS来源,default:Host1
    hal_tsp_dest_t   m_dest;                          //TS去向，Host1/2,TSB1/2
    hal_tsp_output_t m_output_mod;                    //TS输出模式,default:follow
    hal_ts_format_t  m_play_format;                   //播放格式188/192,default:188
    hal_ts_format_t  m_record_format;                 //录制格式188/192,default:188
    hal_switch_t     m_drop_short_packet;             //异常短包丢弃使能
    hal_switch_t     m_drop_pf_masked_packet;         //正常长度但pid过滤被屏蔽之包的丢弃使能
    hal_switch_t     m_drop_pf_unpass_packet;         //正常长度但pid过滤未通过之包的丢弃使能
    hal_switch_t     m_hw_clk_adapt_en;               //固定输出时钟之硬件自适应激活使能(case mod_cfg == 3)
    hal_switch_t     m_glb_cnt_en;                    //硬件内部时钟计数器使能
    hal_switch_t     m_tsi_en;                        //输入TS流存入IN缓存的使能信号
    unsigned long    m_fixed_clk_dev;                 //固定输出时钟分频系数(case mod_cfg == 3)，range:2~255
    unsigned long    m_fixed_delay;                   //固定延迟取值(case mod_cfg == 1/3)
}hal_tsp_cfg_t;

enum
{
    HAL_TSP1_DDM_FORBID,                               //DDM forbid
    HAL_TSP1_DDM_ALLOW,                                //DDM allow
    HAL_TSP1_DDM_ALLOW_ASC                             //allow one DDM comprises a sequence of DDBs entry demux, and the first DDB must be DDB0.
};

//+++_s20120723,Jollen,add for private EMM/NDS ECM filtering
typedef enum
{
    HAL_TSP_ECM_DATA,
    HAL_TSP_NONECM_DATA,
    HAL_TSP_NDS_ECM_DATA,
    HAL_TSP_PRIVATE_EMM_DATA,
}hal_tsp_data_t;
//+++_e20120723

//20121114,Jollen,add for primary PID secondary PID merging
typedef enum
{
    HAL_TSP_CC_MERGING,                                 //continue counter merging
    HAL_TSP_CC_SEPARATE,                                //continue counter separate
}hal_cc_mod_t;

//+++_s20130316,Jollen,add for soft filtering Comvenient EMM
typedef struct
{
    unsigned char  m_tid;
    unsigned char  m_match_len;
    unsigned short m_reserved;
    unsigned char  m_match[4];
}hal_comvenient_emmflt_t;
//+++_e20130316

typedef enum
{
    HAL_TSP1 = 0x01ul,
    HAL_TSP2,
}hal_tsp_module_t;

typedef enum
{
    HAL_HOST1 = 1ul,
    HAL_HOST2,
}hal_host_t;

//+++_s20130301,Jollen,add for event filter
typedef enum
{
    HAL_PIDEVT_PACKET_START_CODE_PREFIX             = (0x1UL << (95 - 64)),
    HAL_PIDEVT_PAYLOAD_UNIT_START_INDICATOR         = (0x1UL << (94 - 64)),
    HAL_PIDEVT_TRANSPORT_PRIORITY                   = (0x1UL << (93 - 64)),
    HAL_PIDEVT_TSC                                  = (0x1UL << (92 - 64)),
    HAL_PIDEVT_DISCONTINUITY_INDICATOR              = (0x1UL << (91 - 64)),
    HAL_PIDEVT_RANDOM_ACCESS_INDICATOR              = (0x1UL << (90 - 64)),
    HAL_PIDEVT_ELEMENTARY_STREAM_PRIORITY_INDICATOR = (0x1UL << (89 - 64)),
    HAL_PIDEVT_PCR_FLAG                             = (0x1UL << (88 - 64)),
    HAL_PIDEVT_OPCR_FLAG                            = (0x1UL << (87 - 64)),
    HAL_PIDEVT_SPLICING_POINT_FLAG                  = (0x1UL << (86 - 64)),
    HAL_PIDEVT_TRANSPORT_PRIVATE_DATA_FLAG          = (0x1UL << (85 - 64)),
    HAL_PIDEVT_ADAPTATION_FIELD_EXTENSION_FLAG      = (0x1UL << (84 - 64)),
    HAL_PIDEVT_PIDFLT_PASS                          = (0x1UL << (83 - 64)), //用于指示第13种PID事件，对应于PFC bit43
}hal_pidevt_t;
//+++_e20130301

typedef enum
{
    HAL_OBUF_INT_O2H_FULL            = (0x1ul << 15), //O2H数据快满中断
    HAL_OBUF_INT_O2B_DMA_READABLE    = (0X1ul << 14), //o2b_used >= o2b_dma_rcfg而产生DMA可读中断
    HAL_OBUF_INT_INBUF_FULL          = (0x1ul << 13), //IN Buffer快满中断
    HAL_OBUF_INT_O2H_SHORT_PACKET    = (0x1ul << 12), //O2H中出现有效短包中断
    HAL_OBUF_INT_O2H_LOSE_PACKET     = (0x1ul << 11), //O2H中出现有效丢包中断
    HAL_OBUF_INT_O2H_RESIDUAL_PACKET = (0x1ul << 10), //O2H缓存中概念上还有包未输出中断
    HAL_OBUF_INT_O2B_LOSE_PACKET     = (0x1ul << 9),  //O2B缓存中发生丢包中断
    HAL_OBUF_INT_EVTFLT_ELOG         = (0x1ul << 8),  //Event Filter产生一个Event log中断
    HAL_OBUF_INT_HW_RESPONSE_SW_CFG  = (0x1ul << 7),  //指示硬件响应软件设置的输出时钟分频系数(高有效)
}hal_obuf_int_t;

//O2B buffer 192Bytes结构
typedef struct {
    unsigned long m_header;
    unsigned long m_payload[184/4];
    unsigned long m_time_number;
}hal_obuf_192B_t;

typedef struct {
    unsigned long m_elog_dma_thaf;      //ELog报dma请求水线设置
    unsigned long m_prog_evt_mod;       //可编程事件的触发模式选择，0:M个Elog存储而触发;1:N个70ms计时到而触发
    hal_switch_t  m_first_pkt_log_en;   //首包到来之事件记录使能
    hal_switch_t  m_elog_cnt_en;        //存储elog计数使能
    hal_switch_t  m_70ms_cnt_en;        //70ms时段计数使能
    hal_switch_t  m_pkt_cnt_en;         //已录制的TS包计数使能
    unsigned long m_prog_m_elog;        //已存储elog个数预设节点值
    unsigned long m_prog_n_70ms;        //已计达70ms时间段个数预设节点值
}hal_evtflt_cfg_t;

typedef enum {
    HAL_LSS_ACTIVATION_MOD_SIMPLE = 0ul,
    HAL_LSS_ACTIVATION_MOD_NORMAL,
}hal_lss_activation_mod_t;

//+++_s20130312,Jollen
//TSP module universal APIs declare
void *hal_tsp_get_handle(hal_tsp_module_t i_module);
int hal_tsp_register_callback(void *i_handle, hal_callback_func_t i_func);
int hal_tsp_lowlevel_init(void *i_handle, hal_tsp_cfg_t *i_cfg);
int hal_tsp_init_cbuf(void *i_handle, ha_tsp_cbuf_int_t i_int_bits, unsigned long i_cbuf_thaf);

//general filter APIs declare
int hal_tsp_init_gfilter(void *i_handle, 
                         unsigned long i_tsbuf_size, 
                         unsigned long i_nonecmbuf_size, 
                         unsigned long i_ecmbuf_size);
#ifdef TSP_WATERMARK_OPEN/* WATERMARKING[2013/05/20]增加水印功能 */
int hal_tsp_start_lastpfcflt(void *i_handle, unsigned long i_index, unsigned long i_pid);
int hal_tsp_stop_lastpfcflt(void *i_handle, unsigned long i_index);
#endif

int hal_tsp_set_pidflt(void *i_handle, 
                       unsigned long i_pidflt_index, 
                       hal_pid_type_t i_type, 
                       unsigned long i_pid, 
                       unsigned long i_ctrl);

int hal_tsp_set_secflt(void *i_handle, 
                       unsigned long i_index, 
                       const unsigned char *i_match, 
                       const unsigned char *i_mask, 
                       unsigned long i_len);

int hal_tsp_link_pidflt_secflt(void *i_handle, 
                               unsigned long i_pidflt_index, 
                               const unsigned char *i_list, 
                               unsigned long i_len, 
                               unsigned long i_ctrl);

int hal_tsp_remove_secflts(void *i_handle, 
                           unsigned long i_pidflt_index, 
                           const unsigned char *i_list, 
                           unsigned long i_len);

int hal_tsp_merge_pid(void *i_handle, 
                      unsigned long i_index, 
                      unsigned long i_prim_pid, 
                      unsigned long i_secondary_pid, 
                      hal_cc_mod_t i_cc_mod);
int hal_tsp_unmerge_pid(void *i_handle, unsigned long i_index);

int hal_tsp_start_pidflt(void *i_handle, unsigned long i_pidflt_index);
int hal_tsp_stop_pidflt(void *i_handle, unsigned long i_pidflt_index);
int hal_tsp_remove_pidflt(void *i_handle, unsigned long i_pidflt_index);

int hal_tsp_receive_nonecm(void *i_handle, 
                           unsigned long *o_pid, 
                           unsigned char **o_addr, 
                           unsigned long *o_len);

int hal_tsp_receive_ecm(void *i_handle, 
                        unsigned long *o_pid, 
                        unsigned char **o_addr, 
                        unsigned long *o_len);

int hal_tsp_release_nonecmbuf(void *i_handle);
int hal_tsp_release_ecmbuf(void *i_handle);

int hal_tsp_get_ecmbuf_cnt(void *i_handle);
int hal_tsp_get_nonecmbuf_cnt(void *i_handle);

//private EMM filter APIs declare
int hal_tsp_private_emmflt_register_callback(void *i_handle, hal_callback_func_t i_func);
int hal_tsp_init_private_emmflt(void *i_handle, unsigned long i_emmbuf_cnt);
int hal_tsp_set_private_emmflt(void *i_handle, hal_private_emmflt_t *i_emmflt);
int hal_tsp_start_private_emmflt(void *i_handle);
int hal_tsp_stop_private_emmflt(void *i_handle);
int hal_tsp_receive_private_emm(void *i_handle, unsigned char **io_buf);
int hal_tsp_release_private_emmbuf(void *i_handle, unsigned char *i_emmbuf);
int hal_tsp_cleanup_private_emmbuf(void *i_handle);

//private ECM filter APIs declare
int hal_tsp_init_nds_ecmflt(void *i_handle, unsigned long i_nds_ecmbuf_pairs);
int hal_tsp_receive_nds_ecm(void *i_handle, 
                            unsigned long i_buf_indx, 
                            unsigned char *o_polarity, 
                            unsigned long *o_pid, 
                            unsigned char **o_addr);

int hal_tsp_release_nds_ecmbuf(void *i_handle, 
                               unsigned long i_pid, 
                               unsigned char i_polarity, 
                               unsigned char *i_addr);

int hal_tsp_remove_nds_ecmflt(void *i_handle, unsigned long i_pidflt_index);
int hal_tsp_pidflt_set_kts_row(void *i_handle, unsigned long i_pidflt_index, unsigned long i_cw_index);
int hal_tsp_pidflt_switch_pidflt_pass_evt(void *i_handle, unsigned long i_pidflt_index, 
                                          hal_switch_t i_switch);
int hal_tsp_pidflt_switch_pidevt(void *i_handle, unsigned long i_pidflt_index, 
                                 hal_pidevt_t i_evt_bits, hal_switch_t i_switch);

//descrambler APIs declare
int hal_tsp_init_descrambler(void *i_handle, hal_cw_mod_t i_cw_mod);
int hal_tsp_pidflt_set_descramble_alg(void *i_handle, 
                                      unsigned long i_pidflt_index, 
                                      hal_lsd_alg_t i_lsd_alg, 
                                      hal_esa_alg_t i_esa_alg);
int hal_tsp_pidflt_switch_super_scramble_flg(void *i_handle, 
                                             unsigned long i_pidflt_index, 
                                             hal_switch_t i_switch);
int hal_tsp_link_pidflt_descrambler(void *i_handle, 
                                    unsigned long i_pidflt_index, 
                                    unsigned long i_cw_index);

int hal_tsp_descrambler_set_cw(void *i_handle,
                               hal_kl_module_t i_kl_module,
                               unsigned long i_index, 
                               hal_polarity_t i_polarity, 
                               hal_descrambler_t i_descrambler, 
                               hal_app_cw_mod_t i_mode, 
                               unsigned char *i_cw);

int hal_tsp_lsd_set_iv(void *i_handle, hal_polarity_t i_polarity, unsigned char *i_iv);
int hal_tsp_descrambler_swith(void *i_handle, 
                              unsigned long i_pidflt_index, 
                              hal_descrambler_t i_descrambler, 
                              hal_switch_t i_switch);

//rescrambler APIs declare
int hal_tsp_init_rescrambler(void *i_handle, hal_lss_alg_t i_alg, hal_cck_mod_t i_cck_mod);
int hal_tsp_link_pidflt_rescrambler(void *i_handle, unsigned long i_pidflt_index);
int hal_tsp_unlink_pidflt_rescrambler(void *i_handle, unsigned long i_pidflt_index);
int hal_tsp_rescrambler_set_civ(void *i_handle, hal_polarity_t i_polarity, unsigned char *i_civ);
int hal_tsp_rescrambler_set_cck(void *i_handle,
                                hal_kl_module_t i_kl_module,
                                hal_polarity_t i_polarity, 
                                unsigned char *i_cck, 
                                unsigned char *i_iv);

int hal_tsp_rescrambler_cck_select(void *i_handle, hal_polarity_t i_polarity);
int hal_tsp_rescrambler_set_activation_mode(void *i_handle, hal_lss_activation_mod_t i_mode);
int hal_tsp_rescrambler_get_cippsel(void *i_handle, hal_polarity_t *o_polarity);

int hal_tsp_get_pidflt_index(void *i_handle, unsigned long i_pid, unsigned long *o_index);
int hal_tsp_find_free_pidflt(void *i_handle, unsigned long *o_index);

int hal_tsp_read_pidflt(void *i_handle, 
                        unsigned long i_index, 
                        unsigned long i_pos, 
                        unsigned long *io_val);
int hal_tsp_write_pidflt(void *i_handle, 
                         unsigned long i_index, 
                         unsigned long i_pos, 
                         unsigned long *io_val);
int hal_tsp_set_download_pid(void *i_handle, unsigned long i_pid);
int hal_tsp_set_ddm(void *i_handle, unsigned long i_index, unsigned char i_val);
int hal_tsp_switch_comvenient_emmflt(void *i_handle, unsigned long i_switch);
int hal_tsp_set_comvenient_emmflt(void *i_handle, unsigned long i_index, hal_comvenient_emmflt_t *i_emmflt);
int hal_tsp_get_data_source(hal_tsp_data_t i_type, unsigned char *i_buf_addr);
//+++_e20130312

//+++_s20130319,Jollen added APIs.
int hal_tsp_init_obuf(void *i_handle, hal_obuf_int_t i_int_bits, unsigned long i_dma_rcfg_size);
int hal_tsp_obuf_switch_int(void *i_handle, hal_obuf_int_t i_int_bits, hal_switch_t i_switch);
int hal_tsp_obuf_set_dma_rcfg(void *i_handle, unsigned long i_size);
int hal_tsp_obuf_install_int_proc(void *i_handle, hal_proc_func_t i_proc);
int hal_tsp_obuf_uninstall_int_proc(void *i_handle);
int hal_tsp_obuf_register_callback_func(void *i_handle, hal_callback_func_t i_func);

int hal_tsp_select_source(void *i_handle, hal_tsp_source_t i_source);
int hal_tsp_set_output_mode(void *i_handle, hal_tsp_output_t i_mod);
int hal_tsp_set_output_clk(void *i_handle, unsigned long i_clk);
int hal_tsp_set_fixed_clk_dev(void *i_handle, unsigned long i_clk_dev);
int hal_tsp_set_fixed_delay(void *i_handle, unsigned long i_delay_cnt);
int hal_tsp_set_record_format(void *i_handle, hal_ts_format_t i_format);
int hal_tsp_set_playback_format(void *i_handle, hal_ts_format_t i_format);
int hal_tsp_switch_output(void *i_handle, hal_switch_t i_switch);
int hal_tsp_switch_input(void *i_handle, hal_switch_t i_switch);
int hal_tsp_switch_time_stamp_counter(void *i_handle, hal_switch_t i_switch);
int hal_tsp_init_time_stamp(void *i_handle, unsigned long i_init_value);
int hal_tsp_set_o2h_counter_init_value(void *i_handle, unsigned long i_init_value);
int hal_tsp_set_o2h_counter_node_value(void *i_handle, unsigned long i_node_value);
int hal_switch_ts2host(hal_host_t i_host, hal_switch_t i_switch);
int hal_tsp_set_destination(void *i_handle, hal_host_t i_host);
//+++_s20130319
int hal_tsp_soft_reset(void *i_handle);
int hal_tsp_cfg_pkt_drop_rules(void *i_handle, unsigned long i_rules);

int hal_tsp_init_evtflt(void *i_handle, hal_evtflt_cfg_t *i_cfg);
int hal_tsp_evtflt_get_elog_cnt(void *i_handle);
void hal_tsp_reset_o2b_counter(void *i_handle);

int hal_tsp_get_ca_type(void *i_handle);
int hal_tsp_get_otpcfg_low(void *i_handle);
void hal_tsp_trace_pidflt(void *i_handle, unsigned long i_pidflt_index);
unsigned long hal_tsp_get_o2b_counter(void *i_handle);
int hal_tsp_switch_inner_counter(void *i_handle, hal_switch_t i_switch);

//APIs for TSP monitor
int hal_tsp_create_monitor(void *i_handle);
void hal_tsp_start_alarm(void *i_handle, unsigned long i_tick);
int hal_tsp_switch_monitor(void *i_handle, hal_switch_t i_switch);
int hal_tsp_register_exception_proc(void *i_handle, hal_callback_func_t i_func);
int hal_tsp_unregister_exception_proc(void *i_handle);
unsigned long hal_tsp_get_exception_cnt(void *i_handle);

//+++_s20131218,Jollen
enum keytype {
    HAL_KEY_LSS_CW,
    HAL_KEY_ESA_CW,
    HAL_KEY_LSD_CW,
    HAL_KEY_SWH,
};

int hal_tsp_set_cw_ram(void *i_handle, unsigned char i_row, hal_polarity_t i_polarity,
                     enum keytype i_type, unsigned char *i_key);
//+++_e20131218

#ifdef  __cplusplus
}
#endif

#endif // __HAL_TSP_H

