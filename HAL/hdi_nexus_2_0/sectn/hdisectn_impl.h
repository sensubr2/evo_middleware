#ifndef _HDI_SECTION_FILTER_IMPLEMENTATION_
#define _HDI_SECTION_FILTER_IMPLEMENTATION_

#include "type.h"        /* DEVICE_NO */
#include "hditype.h"    /* HDI_STATUS */

#include "hdidemux_impl.h"

#include "nexus_core_utils.h"
#include "nexus_pid_channel.h"
#include "nexus_message.h"

#include "hdisectn.h"
#include "hdievent.h"

#include "diagout.h"

typedef enum
{
        pid_type_psi_data   = 0xFFF0
    ,   pid_type_pes_data   = 0xFFF1    //subt/ttxt

}pid_type;

typedef struct tag_pid_channel
{
    BOOLEAN                 in_use;
    USHORT                  index;
    DEVICE_NO               dmx_no;
    XCONNECTION             xconn;
    USHORT                  pid;
    pid_type                type;               //audio_pid, video_pid, pcr_pid, data_pid, subtpid/section_pid
    NEXUS_PidChannelHandle  pidchannel_h;
    int                     filtr_share_count;  //shall be used if pid associated with section filter

} pidchannel_info;

typedef struct _psi_filter_info
{
    BOOLEAN                 in_use;
    USHORT                  index;

    SECTION_FILTER_PARAMS   SecFiltrParams;

    ACQUISITION_PARAMS      AcqParams;
    SUB_TABLE_PARAMS        SubTableParams;

    TAG                     RequestTag;
    TAG                     acq_tag;
    XCONNECTION             Xconn;
    USHORT                  event_qualifier;
    NEXUS_MessageHandle     hMessage;
    pidchannel_info         *pst_pid_channel;

} psi_filter_info;

typedef struct _psi_filter_data_ready_pl
{
    USHORT          event_qualifier;
    psi_filter_info *pst_psi_filter;

} psi_filter_data_ready_pl;

typedef struct _pes_filter_info
{
    BOOLEAN                 in_use;
    bool                    FilterAllocated;    /* Means that HDIAllocatePesFilterXt was called */
    bool                    FilterUsed;            /* Means that HDIAllocatePesFilterXt was called */
    USHORT                  pes_data_filter_id;
    USHORT                  filter_qualifier;
    XCONNECTION             Xconn;
    NEXUS_MessageHandle     hMessage;

    int                     pes_req_cnt;
    DEVICE_NO               dmx_device_no;
    pidchannel_info         *pst_pid_channel;

} pes_filter_info;

typedef struct _pes_filter_data_ready_pl
{
    int                 pes_req_cnt;
    pes_filter_info     *pst_pes_filter;

} pes_filter_data_ready_pl;

/* Macros and definitions */
#define cMaxMsgSize                 0x1000      /* 04k */
#define cPsiBufferSize              0x4000      /* 16k */
#define cPesBufferSize              0x10000     /* 64k */

#define PES_SECTION_MAXSIZE            0xFFFF

/*TTX SECTION RETRY = 2 will be enough if there is no problem from nexus or PI*/
#define PES_SECTION_RETRY                    0x10
#define PES_SECTION_MORE_AVAILABLE_RETRY    0x10

#define PES_PCKT_LEN_MSB_POS          4
#define PES_PCKT_LEN_LSB_POS          5
#define PES_PCKT_HDR_LENGTH           6
#define PES_PRIVATE_STREAM1          0xBD

#include "blst_list.h"
#include "blst_squeue.h"

typedef enum eMsgErrorType
{
    eMsgErrorType_PsiLength,
    eMsgErrorType_Crc,
    eMsgErrorType_Overflow,
    eMsgErrorType_PesLength,

} eMsgErrorType;

#include "bstd.h"
#include "type.h"
#include "bkni.h"

#include "hdidemux_impl.h"
#include "hdisectn_impl.h"
#include "bcmtaskpriority.h"

#include "nexus_platform.h"
#include "nexus_message.h"
#include "nexus_memory.h"
#include "nexus_parser_band.h"

#include "diagout.h"

typedef struct _filter_context
{
    USHORT              acq_tag;

    uint32_t            acq_call_count;
    uint32_t            acq_success_count;
    uint32_t            rel_call_count;
    uint32_t            rel_success_count;

    Mutex_t             *filter_mutex;
    int                 tot_sec_filtrs;
    psi_filter_info     *pst_section_fltr;

    int                 tot_dat_filtrs;
    pes_filter_info    *pst_data_fltr;

} FILTER_CONTEXT;

HDI_STATUS SECTN_Init(void);

HDI_STATUS AllocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter);

HDI_STATUS DisablePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter);

HDI_STATUS DeallocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter);

HDI_STATUS ConfigurePesFilterXt(DEVICE_NO    device_no,
                                    UBYTE        pes_data_filter_id,
                                    USHORT         filter_qualifier,
                                    USHORT         pid,
                                    void         *callback,
                                    void        *context,
                                    int         param,
                                    BOOLEAN        IsTeletextFilter);

HDI_STATUS AllocateTeltextFilter(DEVICE_NO device_no);

HDI_STATUS ConfigureTeltextFilter(DEVICE_NO                device_no,
                                        USHORT             pid,
                                        DEMUX_Callback     callback,
                                        void            *context,
                                        int                param);

HDI_STATUS DeallocateTeletextFilterXt(DEVICE_NO device_no);

#endif /* !defined( _HDI_SECTION_FILTER_IMPLEMENTATION_ ) */

