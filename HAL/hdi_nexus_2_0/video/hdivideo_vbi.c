/****************************************************************************
 *     Copyright (c) 2003-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdivideo_vbi.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3 $
 * $brcm_Date: 12/7/11 10:49p $
 * $brcm_Revision: NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3 $
 * $brcm_Date: 12/7/11 10:49p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/video/hdivideo_vbi.c $
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   12/7/11 10:49p ksk
 * CSP478984: VBI is newly implemented.
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   12/2/11 5:21p ksk
 * CSP478904: Merge field issue fixes from M3 #1. Not to lose any Pes
 * packet.
 *
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   10/10/11 8:18p ksk
 * CSP462945: Redefined BSPCFG_DecoderConfig
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/2   4/23/10 3:52p ksk
 * CSP306783: Completebuffer msgsize should be same to getbuffer msgsize
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   4/21/10 10:43p ksk
 * CSP306783: Remove Start code offse because of no need with 7325 nexus.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/1   6/3/09 5:00a ksk
 * CSP233850: HDI driver CPS/CPC order is not compatible with Core app
 *
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/5   4/29/09 3:58p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/5   4/7/09 12:16a ksk
 * CSP222041: To be more general for TTX paser
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/4   4/5/09 9:03p ksk
 * CSP222041: Complete PES section not to be unbounded
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/3   3/24/09 10:08p ksk
 * CSP218815: TTX filed issue that was fixed by nexus
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/2   1/19/09 10:15p ksk
 * CSP204561: To fix nexus error msg when compelte size is bigger than get
 * msg size
 *
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/1   1/19/09 4:51a ksk
 * CSP204383: To fix TTX position and number of TTX line.
 *
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/1   11/14/08 4:08p cnovak
 * CSP174702: Turn down debug.
 *
 * M3_NDS_HDI4/5   9/23/08 7:11a agadre
 * CSP175308: 1) Stop parsing partial teletext packets
 * 2) Keep track of the number of bytes actually parsed by teletext.
 *
 * M3_NDS_HDI4/4   9/19/08 12:39p agadre
 * CSP175308: Code cleanup.
 *
 * M3_NDS_HDI4/3   9/18/08 3:30p agadre
 * CSP175308: Add macrovision and CGMS support.
 *
 * M3_NDS_HDI4/2   9/15/08 1:20p agadre
 * CSP175308: Move teletext code from the hdivideo.c driver to this file.
 *
 * M3_NDS_HDI4/1   9/12/08 3:08p agadre
 * CSP175308: Source code for VBI dependent things - Teletext, MV etc.
 ***************************************************************************/

#include "bstd.h"           /* standard types */
#include "bkni.h"

#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "ucos.h"           /* OSQPostToCore */

/* HDI includes */
#include "hdivideo.h"        /* HDI includes */

#include "hdidemux_impl.h"
#include "hdisectn_impl.h"
#include "hdivideo_impl.h"


#include "nexus_video_decoder.h"    /* nexus includes */
#include "nexus_display_vbi.h"
#include "priv/nexus_core.h"
#include "bchp.h"


#include "bspcfg.h"         /* Platform specific defines */


BDBG_MODULE(hdivideo_vbi);


/****************************************************************************
    Macros, Defines and Enums
****************************************************************************/
#define TTX_MAX_LINES                         17 /*Nexus's TTX line number is 17*/
#define TTX_START_LINE                        6
#define TTX_END_LINE                        22
#define TTX_MAX_LINESIZE                    42
#define TTX_NABTS_FRAMING_CODE                0xE7
#define TTX_ETS_FRAMING_CODE                0x27
#define TTX_ETS_INVERTED_FRAMING_CODE        0xE4
#define TTX_INVALID_FRAMING_CODE            0xFF
/*TTX Maxium section length is 0x10000. It's from PES spec*/
#define TTX_SECTION_MAXSIZE                    0x10000
/*TTX SECTION RETRY = 2 will be enough if there is no problem from nexus or PI*/
#define TTX_SECTION_RETRY                    0x10
#define TTX_SECTION_MORE_AVAILABLE_RETRY    0x10
#define TTX_PCKT_LEN_MSB_POS              4
#define TTX_PCKT_LEN_LSB_POS             5
#define TTX_PCKT_HDR_LENGTH               6
#define TTX_HEADER_LENGTH                  45
#define TTX_PRIVATE_STREAM              0xBD

#define TTX_LINE_NUMBER_MASK               0x1F  /* line number mask */
#define TTX_ODD_FIELD_FLAG               0x20  /* on line number byte */
#define TTX_DATA_UNIT_ID_EBU_DATA          0x02 /* EBU Teletext non-subtitle data */
#define TTX_DATA_UNIT_ID_EBU_SUBTITLE     0x03 /* EBU Teletext subtitle data */

/*WSS defines*/
#define SET_WSS_ACR_BITS(_a,_b)         ((_a& (~0xF)) |(_b&0xF))
#define SET_WSS_FILM_BITS(_a,_b)         ((_a& (~(0x1<<4))) |((_b&0x1)<<4))
#define SET_WSS_COLOR_BITS(_a,_b)         ((_a& (~(0x1<<5))) |((_b&0x1)<<5))
#define SET_WSS_HELPER_BITS(_a,_b)         ((_a& (~(0x1<<6))) |((_b&0x1)<<6))
#define SET_WSS_SUTINTTX_BITS(_a,_b)     ((_a& (~(0x1<<8))) |((_b&0x1)<<8))
#define SET_WSS_SUTMODE_BITS(_a,_b)     ((_a& (~(0x3<<9))) |((_b&0x3)<<9))
#define SET_WSS_SOUNDMODE_BITS(_a,_b)     ((_a& (~(0x1<<11))) |((_b&0x1)<<11))
#define SET_WSS_COPY_BITS(_a,_b)         ((_a& (~(0x3<<12))) |((_b&0x3)<<12))

/*CGMS defines*/
#define SET_CGMS_ARC_BITS(_a, _b)        ((_a& (~0x3)) |(_b&0x3))
#define SET_CGMS_FORMAT_BITS(_a, _b)    ((_a& (~(0xF<<2))) |((_b&0xf)<<2))
#define SET_CGMS_COPY1_BITS(_a, _b)        ((_a& (~(0x3<<6))) |((_b&0x3)<<6))
#define SET_CGMS_COPY2_BITS(_a, _b)        ((_a& (~(0x3<<8))) |((_b&0x3)<<8))



/* From file bvdc_macrovision.h */
#define MV_MAX_CPC_COUNT    33


/****************************************************************************
    STRUCTURE DEFINITIONS
****************************************************************************/

typedef struct tVbiParameters
{
    bool        WssEnabled;
    bool        WssCgmsEnabled;
    uint16_t    WssData;
    bool        CgmsEnabled;
    uint32_t    CgmsData;

    NEXUS_DisplayMacrovisionType    macrovisionType;
    NEXUS_DisplayMacrovisionTables    macrovisionTables;
} tVbiParameters;

typedef struct TeletextLines_Cnxt
{
    NEXUS_TeletextLine     TopLines[TTX_MAX_LINES];
    bool                                IsTop_used;
    uint8_t                            Topline_number;

    NEXUS_TeletextLine     BottomLines[TTX_MAX_LINES];
    bool                                IsBottom_used;
    uint8_t                            Bottomline_number;
}TeletextLines_Cnxt;


/****************************************************************************
    Global Variables
****************************************************************************/
/* Teletext stuff */
static TeletextLines_Cnxt    TeletextLines;
static uint8_t                TeletextPesBuffer[TTX_SECTION_MAXSIZE];

static tVbiParameters gVbiParameters;

/****************************************************************************
    Static Function Prototypes
****************************************************************************/

static void BCMVIDEO_P_ProcessTeletextBuffer(uint8_t* data_ptr, uint32_t data_len,
                                             pes_filter_info *pPesFilter);
static void BCMVIDEO_P_ParsePesPacket(uint8_t* data_ptr, uint32_t data_len);


/****************************************************************************
    Process a teletext message.
****************************************************************************/
static void BCMVIDEO_P_ProcessTeletextBuffer(uint8_t* data_ptr, uint32_t data_len, pes_filter_info *pPesFilter)
{
    size_t         NumLinesWritten;

    /*BDBG_MSG(("BCMVIDEO_P_ProcessTeletextBuffer : Pid = %d Len = %d",
      pPesFilter->Pid, data_len));*/

    /* parse the packet. This will copy the teletext data into TeletextLines structure */
    BCMVIDEO_P_ParsePesPacket(data_ptr, data_len);

    /*Top field*/
    if((TeletextLines.IsTop_used == true) && (BCMVIDEO_IsTeletextEnabled()))
    {
        NEXUS_Display_WriteTeletext(g_BspCfgHandles.hSdDisplay,
                                                                TeletextLines.TopLines, (size_t) TeletextLines.Topline_number, &NumLinesWritten);
    }

    /*Bottom field*/
    if((TeletextLines.IsBottom_used == true) && (BCMVIDEO_IsTeletextEnabled()))
    {
        NEXUS_Display_WriteTeletext(g_BspCfgHandles.hSdDisplay,
                                                                TeletextLines.BottomLines, (size_t) TeletextLines.Bottomline_number, &NumLinesWritten);
    }

}

/****************************************************************************
        Copy the teletext data into local buffer.
****************************************************************************/

static void BCMVIDEO_P_CopyTTData(unsigned char *data, int index, bool oddField)
{
    if(oddField == true)
    {
        BKNI_Memcpy(TeletextLines.TopLines[index].data, data, TTX_MAX_LINESIZE);
        TeletextLines.TopLines[index].framingCode = TTX_ETS_INVERTED_FRAMING_CODE;
        TeletextLines.IsTop_used = true;
        /*Last valid index will be the number of TTXLine*/
        TeletextLines.Topline_number = index + 1;
    }
    else if(oddField == false)
    {
        BKNI_Memcpy(TeletextLines.BottomLines[index].data, data, TTX_MAX_LINESIZE);
        TeletextLines.BottomLines[index].framingCode = TTX_ETS_INVERTED_FRAMING_CODE;
        TeletextLines.IsBottom_used = true;
        /*Last valid index will be the number of TTXLine*/
        TeletextLines.Bottomline_number = index + 1;
    }
}


/****************************************************************************
        Parse a PES packet that contains one or more teletext packets.
****************************************************************************/
static void BCMVIDEO_P_ParsePesPacket(uint8_t* data_ptr, uint32_t data_len)
{
    uint16_t i;
    uint8_t *ptr;



  uint8_t PES_data_identifier;  /* 8-bits field: 0x10 to 0x1F for EBU data */
  uint8_t PES_data_unit_id;  /* 8-bits field: 0x02 for EBU ttxt non-subtitle data / 0x03 for subtitle data */
  uint8_t PES_data_unit_length; /* 8-bits field: always 0x2C for ttxt */
  uint8_t field_parity;    /* 1-bit field: first or second field of a frame */
  uint8_t line_offset;    /* 5-bits field: from 0x07 to 0x16, or 0x00 (undefined) */
  uint8_t framing_code;   /* 8-bits field: framing code 0xE4/0x27 */


    BKNI_Memset(&TeletextLines, 0x0, sizeof(TeletextLines));

    for (i =0; i < TTX_MAX_LINES; i++)
    {
        TeletextLines.TopLines[i].framingCode = TTX_INVALID_FRAMING_CODE;
        TeletextLines.BottomLines[i].framingCode = TTX_INVALID_FRAMING_CODE;

        /*array[0] must be lineNumber 1 and then increase*/
        TeletextLines.TopLines[i].lineNumber = i + 1;
        TeletextLines.BottomLines[i].lineNumber = i + 1;

        TeletextLines.TopLines[i].topField = true;
        TeletextLines.BottomLines[i].topField = false;
    }

    ptr = data_ptr + TTX_HEADER_LENGTH;

    /* check data_identifier */
    PES_data_identifier = *ptr;
    ptr++;

    while (ptr < (data_ptr + data_len))
    {
        /* data_unit_id */
        PES_data_unit_id = *ptr;
        ptr ++;

        /* data_unit_length */
        PES_data_unit_length = *ptr;
        ptr ++;

        /* reserved_for_future_use + field_parity + line_offset */
        field_parity = *ptr;
        line_offset = field_parity & TTX_LINE_NUMBER_MASK;
        field_parity = (field_parity & TTX_ODD_FIELD_FLAG) != 0 ? 1 : 0;
        ptr++;

        /* framing_code */
        framing_code = *ptr;
        ptr++;
        /*BDBG_MSG(("Line # = %d field_parity = %d framing_code = 0x%x", line_offset, field_parity,
          framing_code));*/

        /* magazine_and_packet_address */
        if ((PES_data_unit_id == TTX_DATA_UNIT_ID_EBU_DATA) ||
            (PES_data_unit_id == TTX_DATA_UNIT_ID_EBU_SUBTITLE))
        {
            if (framing_code == TTX_ETS_INVERTED_FRAMING_CODE)
            {
                if ((ptr+TTX_MAX_LINESIZE) <= (data_ptr+data_len))
                {
                    /*TTX is valid in line number NO_OF_STARTLINE-NO_OF_ENDLINE*/
                    if((line_offset >= TTX_START_LINE) && (line_offset  <= TTX_END_LINE))
                    {
                        BCMVIDEO_P_CopyTTData(ptr, line_offset - TTX_START_LINE, field_parity);
                    }
                }
                else
                {
                    /* We got a correct PES_DataField but the PES packet is incomplete
                    * so could be a wrap around not handled or a wrong packet size */
                    BDBG_MSG(("KTE--> PES packet imcomplet wrap-around:%d", data_len));
                }
            }
            else
            {
                BDBG_MSG(("Wrong Framing code 0x%02x Line:%d Filed:%d", framing_code,
                    line_offset, field_parity));
            }
        }
        ptr += 42;
    }

}

/****************************************************************************
    Callback when PES data for a teletext filter is received.
****************************************************************************/
void
BCMVIDEO_TeletextData_Callback(void *context, int param)
{
    pes_filter_info     *pPesFilter;
    size_t                MsgSize;
    NEXUS_Error            ErrorCode;
    uint8_t                *pBuffer;
    uint16_t            TtxPesLenght = 0;
    uint16_t            TtxPesCopiedSize = 0;
    uint8_t                retry = 0, moreAvailableRetry = 0;

       BSTD_UNUSED(param);

    //BDBG_MSG(("BCMVIDEO_TeletextData_Callback"));

    pPesFilter = (pes_filter_info *) context;

#define READ_16( BUF)                 (uint32_t)(((BUF)[0] << 8) | (BUF)[1])
#define TTX_CHECK_START_CODE(BUF)    (((BUF)[0] == 0x00) && ((BUF)[1] ==  0x00) && ((BUF)[2] == 0x01) && ((BUF)[3] == 0xBD))
#define TTX_GET_SECTION_LENGTH(BUF)    (uint32_t)((READ_16( &(BUF)[4] )) & 0xFFFF)
#define TTX_MESSAGE_PAD(message_length) \
                                        (((message_length) % 4) ? ((message_length) + 4 - ((message_length) % 4)) : (message_length))

    while(retry < TTX_SECTION_RETRY && moreAvailableRetry < TTX_SECTION_MORE_AVAILABLE_RETRY)
    {
        if (pPesFilter->FilterUsed == false) {
            BDBG_ERR(("PES Filter already closed."));
            break;
        }

        retry++;
        ErrorCode = NEXUS_Message_GetBuffer(pPesFilter->hMessage, (const void **) &pBuffer, &MsgSize);
        if (ErrorCode != NEXUS_SUCCESS)
        {
            BDBG_ERR(("Unable to get message buffer."));
            return;
        }

        if(MsgSize == 0){
            continue;
        }

            /*Wait until to extract PES size*/
        if((MsgSize + TtxPesCopiedSize) < TTX_PCKT_HDR_LENGTH){
            BKNI_Memcpy(TeletextPesBuffer + TtxPesCopiedSize, pBuffer, MsgSize);
            NEXUS_Message_ReadComplete(pPesFilter->hMessage, MsgSize);
            TtxPesCopiedSize += MsgSize;
            continue;
        }

                    /*Copy 6 bytes to check Star_code and to extract PES length*/
        if(TtxPesCopiedSize < TTX_PCKT_HDR_LENGTH){
            BKNI_Memcpy(TeletextPesBuffer + TtxPesCopiedSize, pBuffer, TTX_PCKT_HDR_LENGTH - TtxPesCopiedSize);
        }

        if (!TTX_CHECK_START_CODE(TeletextPesBuffer)){
            NEXUS_Message_ReadComplete(pPesFilter->hMessage, MsgSize);
            BDBG_ERR(("Cannot Find a Start Code."));
            break;
        }

                /*Extract PES Length*/
        TtxPesLenght = TTX_GET_SECTION_LENGTH(TeletextPesBuffer) + TTX_PCKT_HDR_LENGTH;

                /* Assembling is completed*/
        if(MsgSize >=  (TtxPesLenght - TtxPesCopiedSize)){
            BKNI_Memcpy(TeletextPesBuffer + TtxPesCopiedSize, pBuffer, (TtxPesLenght - TtxPesCopiedSize));
            NEXUS_Message_ReadComplete(pPesFilter->hMessage, TTX_MESSAGE_PAD(TtxPesLenght - TtxPesCopiedSize));

            /*Show Fixtures of Unbounded PES section*/
            if(TtxPesCopiedSize > 0)
            {
                BDBG_MSG(("TtxPesLenght = %d, TtxPesCopiedSize = %d, MsgSize = %d\n",
                                    TtxPesLenght, TtxPesCopiedSize,MsgSize));
            }

            /*Do Process TTX*/
            if(BCMVIDEO_IsTeletextEnabled()){
                BCMVIDEO_P_ProcessTeletextBuffer((UBYTE *) TeletextPesBuffer, TtxPesLenght, pPesFilter);
            }
            /*More Available*/
            if(TTX_CHECK_START_CODE(TeletextPesBuffer +  TTX_MESSAGE_PAD(TtxPesLenght - TtxPesCopiedSize))){
                TtxPesCopiedSize = 0;
                retry = 0;
                moreAvailableRetry++;
                continue;
            }
            break;
        }        else{
            /*PES is unbounded*/
            BKNI_Memcpy(TeletextPesBuffer + TtxPesCopiedSize, pBuffer, MsgSize);
            NEXUS_Message_ReadComplete(pPesFilter->hMessage, MsgSize);
            TtxPesCopiedSize += MsgSize;
            continue;
        }
    }

}

/****************************************************************************
    Initialize VBI stuff
****************************************************************************/
void BCMVIDEO_Vbi_Init()
{
    const BSPCFG_VideoConfig *pVideoConfig;
    ANTI_TAPING_PARAMS anti_taping_p;
    NEXUS_DisplayVbiSettings vbiSettings;
    NEXUS_DisplaySettings displaySettings;
    bool bIsChipSupportMv;

    BDBG_MSG(("BCMVIDEO_Vbi_Init"));
    #ifdef BDBG_DEBUG_BUILD
    //BDBG_SetModuleLevel("hdivideo_vbi", BDBG_eMsg);
    #endif

    BKNI_Memset(&gVbiParameters, 0x0, sizeof(gVbiParameters));
    BKNI_Memset(&TeletextLines, 0x0, sizeof(TeletextLines));

    BSPCFG_GetVideoConfig(&pVideoConfig);

    /*All turn off VBI*/
    NEXUS_Display_GetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);
    vbiSettings.macrovisionEnabled = false;
    vbiSettings.teletextEnabled = false;
    vbiSettings.teletextRouting = false;
    vbiSettings.wssEnabled = false;
    vbiSettings.wssRouting = false;
    vbiSettings.cgmsEnabled = false;
    vbiSettings.cgmsRouting = false;
    NEXUS_Display_SetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);

    if(pVideoConfig->vbi.bMVSupported && pVideoConfig->vbi.bTtxSupported){
        BDBG_WRN(("There will VBI confliction because TTX and Mv is using same VBI lines"));
    }

    /*Mv*/
    if(pVideoConfig->vbi.bMVSupported){
        /*Check if the CHIP support macrovion by default*/
        BCHP_GetFeature(g_pCoreHandles->chp, BCHP_Feature_eMacrovisionCapable, &bIsChipSupportMv);
        if (bIsChipSupportMv) {
            BDBG_ERR(("Chip supports Macrovision"));
        } else {
             BDBG_ERR(("Chip doesn't support Macrovison"));
        }
        if(bIsChipSupportMv){
            /*Default is AgcOnly*/
            anti_taping_p.anti_taping_id = PRESET_PSP_ONLY;
            BCMVIDEO_Vbi_SetAntiTapingParams(&anti_taping_p);
            BCMVIDEO_Vbi_PreventTaping(true);
        }
    }

    NEXUS_Display_GetSettings(g_BspCfgHandles.hSdDisplay, &displaySettings);
    /*WSS*/
    if(pVideoConfig->vbi.bWssSupported){
        /*0x8 is 4x3 and full*/
        BCMVIDEO_Vbi_WssEnable(WssBitMaskMode_Arc, true);
        BCMVIDEO_Vbi_SetWssData(WssBitMaskMode_Arc, 0x8);
    }
    /*CGMS-A Copy protection*/
    if(pVideoConfig->vbi.bCgmsSupported && BCMVIDEO_Vbi_IsCgmsWithWss(displaySettings.format)){
        /*Copy free: 0x0*/
        BCMVIDEO_Vbi_WssEnable(WssBitMaskMode_Copy, true);
        BCMVIDEO_Vbi_SetWssData(WssBitMaskMode_Copy, 0x0);
    }else if(pVideoConfig->vbi.bCgmsSupported && !BCMVIDEO_Vbi_IsCgmsWithWss(displaySettings.format)){
        /*Copy free: 0x0*/
        BCMVIDEO_Vbi_CgmsEnable(true);
        BCMVIDEO_Vbi_SetCgmsData(CgmsBitMaskMode_Copy1, 0x0);
    }
    /*CGMS-A ASP*/
    if(pVideoConfig->vbi.bApsSupported){
        BCMVIDEO_Vbi_CgmsEnable(true);
        if(pVideoConfig->vbi.bMVSupported){
            /*AgcOnly: 0x1*/
            BCMVIDEO_Vbi_SetCgmsData(CgmsBitMaskMode_Copy2, 0x1);
        }else{
            /*No Mv: 0x0*/
            BCMVIDEO_Vbi_SetCgmsData(CgmsBitMaskMode_Copy2, 0x0);
        }
    }


}


/****************************************************************************
    Enable/disable the anti-taping mechanism
****************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_PreventTaping(BOOLEAN taping_prevented)
{
       HDI_STATUS hdiStatus = OK;
    NEXUS_Error nerr;
     NEXUS_DisplayVbiSettings   vbiSettings;

    BDBG_MSG(("BCMVIDEO_Vbi_PreventTaping, %d", taping_prevented));

    if (taping_prevented != TRUE && taping_prevented != FALSE) {
        return PARAMETER_ERROR;
    }

    /* Set macrovsion type */
    BDBG_MSG(("macrovisionType = %d", gVbiParameters.macrovisionType));

    /* we enable macrovision */
       NEXUS_Display_GetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);
    vbiSettings.macrovisionEnabled = taping_prevented;
       NEXUS_Display_SetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);


    if (taping_prevented){
        nerr = NEXUS_Display_SetMacrovision(g_BspCfgHandles.hSdDisplay, gVbiParameters.macrovisionType, &gVbiParameters.macrovisionTables);
        if(nerr){return BERR_TRACE(NOT_OK);}
    }
    else{
        nerr = NEXUS_Display_SetMacrovision(g_BspCfgHandles.hSdDisplay, NEXUS_DisplayMacrovisionType_eNone, &gVbiParameters.macrovisionTables);
        if(nerr){return BERR_TRACE(NOT_OK);}
    }

    return hdiStatus;
}


/****************************************************************************
    Allow the CORE to modify parameters used by anti-taping mechanism
****************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_SetAntiTapingParams(ANTI_TAPING_PARAMS * anti_taping_p)
{
    HDI_STATUS hdiStatus = OK;

    if (anti_taping_p == NULL) {
       return BERR_TRACE(PARAMETER_ERROR);
    }

    BDBG_MSG(("BCMVIDEO_Vbi_SetAntiTapingParams : Type = %d", anti_taping_p->anti_taping_id ));

    switch(anti_taping_p->anti_taping_id){
        case MACROVISION_V6:
            return BERR_TRACE(HARDWARE_RESTRICTION);
        break;
        case MACROVISION_V7:
        {
            int    appIndex;
            int driverIndex;
            gVbiParameters.macrovisionType = NEXUS_DisplayMacrovisionType_eCustom;

            /*Cpc*/
            gVbiParameters.macrovisionTables.cpcTable[0] =
                anti_taping_p->parameters.macrovision_data_version_7[MACROVISION_V7_SIZE-1] & 0xf;
            gVbiParameters.macrovisionTables.cpcTable[1] =
                ((anti_taping_p->parameters.macrovision_data_version_7[MACROVISION_V7_SIZE-1] & 0xf0)>>4) & 0xf;

            for ( appIndex= 0; appIndex < MACROVISION_V7_SIZE - 1; appIndex++)
            {
                driverIndex = (MACROVISION_V7_SIZE - 2 -appIndex)*2;
                gVbiParameters.macrovisionTables.cpsTable[driverIndex] = anti_taping_p->parameters.macrovision_data_version_7[appIndex] & 0xf;
                /* Prevent array overflow. BVDC_CPS_COUNT == 33) */
                if((driverIndex+1) < MV_MAX_CPC_COUNT) {
                    gVbiParameters.macrovisionTables.cpsTable[driverIndex+1] =
                        ((anti_taping_p->parameters.macrovision_data_version_7[appIndex] & 0xf0)>>4) & 0xf;
                }
            }
        }
        break;
        case PRESET_PSP_ONLY:
            gVbiParameters.macrovisionType = NEXUS_DisplayMacrovisionType_eAgcOnly;
        break;
        case PRESET_PSP_2_LINE_CB:
            gVbiParameters.macrovisionType = NEXUS_DisplayMacrovisionType_eAgc2Lines;
        break;
        case PRESET_PSP_4_LINE_CB:
            gVbiParameters.macrovisionType = NEXUS_DisplayMacrovisionType_eAgc4Lines;
        break;
        default:
            return BERR_TRACE(PARAMETER_ERROR);
        break;
    }


    return hdiStatus;
}


/******************************************************************************

******************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_SetWssData(WssBitMaskMode mode, uint8_t data)
{
    HDI_STATUS hdiStatus = OK;
    NEXUS_Error nerr;

    if((mode == WssBitMaskMode_Copy) && (gVbiParameters.WssCgmsEnabled == false)){
        goto Done;
    }else if((mode != WssBitMaskMode_Copy) && (gVbiParameters.WssEnabled == false)){
        goto Done;
    }

    switch(mode)
    {
        case WssBitMaskMode_Arc:/*ARC*/
            gVbiParameters.WssData = SET_WSS_ACR_BITS(gVbiParameters.WssData,data);
        break;
        case WssBitMaskMode_Film:
            gVbiParameters.WssData = SET_WSS_FILM_BITS(gVbiParameters.WssData,data);
        break;
        case WssBitMaskMode_Color:
            gVbiParameters.WssData = SET_WSS_COLOR_BITS(gVbiParameters.WssData,data);
        break;
        case WssBitMaskMode_Helper:
            gVbiParameters.WssData = SET_WSS_HELPER_BITS(gVbiParameters.WssData,data);
        break;
        case WssBitMaskMode_Sutintx:
            gVbiParameters.WssData = SET_WSS_SUTINTTX_BITS(gVbiParameters.WssData,data);
        break;
        case WssBitMaskMode_SutMode:
            gVbiParameters.WssData = SET_WSS_SUTMODE_BITS(gVbiParameters.WssData,data);
        break;
        case WssBitMaskMode_SoundMode:
            gVbiParameters.WssData = SET_WSS_SOUNDMODE_BITS(gVbiParameters.WssData,data);
        break;
        case WssBitMaskMode_Copy:/*CGMS*/
            gVbiParameters.WssData = SET_WSS_COPY_BITS(gVbiParameters.WssData,data);
        break;
        default:
            return BERR_TRACE(PARAMETER_ERROR);
        break;
    }
    BDBG_MSG(("WssData %x\n", gVbiParameters.WssData));
    nerr = NEXUS_Display_SetWss(g_BspCfgHandles.hSdDisplay, gVbiParameters.WssData);
    if(nerr){return BERR_TRACE(NOT_OK);}

Done:
    return hdiStatus;
}

/******************************************************************************

******************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_WssEnable(WssBitMaskMode mode, bool enable)
{
    HDI_STATUS hdiStatus = OK;
    NEXUS_Error nerr;
    NEXUS_DisplayVbiSettings   vbiSettings;

    switch(mode)
    {
        case WssBitMaskMode_Arc:/*ARC*/
        case WssBitMaskMode_Film:
        case WssBitMaskMode_Color:
        case WssBitMaskMode_Helper:
        case WssBitMaskMode_Sutintx:
        case WssBitMaskMode_SutMode:
        case WssBitMaskMode_SoundMode:
            gVbiParameters.WssEnabled = enable;
        break;
        case WssBitMaskMode_Copy:/*CGMS*/
            gVbiParameters.WssCgmsEnabled = enable;
        break;
        default:
            return BERR_TRACE(PARAMETER_ERROR);
        break;
    }


    NEXUS_Display_GetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);
    if(gVbiParameters.WssEnabled == false && gVbiParameters.WssCgmsEnabled == false){
        vbiSettings.wssEnabled = false;
    }else{
        vbiSettings.wssEnabled = true;
    }
    nerr = NEXUS_Display_SetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);
    if(nerr){return BERR_TRACE(NOT_OK);}

    return hdiStatus;
}


/****************************************************************************
    Set the CGMS data based on the CGMS type
****************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_SetCgmsData(CgmsBitMaskMode mode, uint8_t data)
{
    HDI_STATUS hdiStatus = OK;
    NEXUS_Error nerr;

    if(gVbiParameters.CgmsEnabled == false){
        /*Nothing to do*/
        goto Done;
    }

    switch(mode)
    {
        case CgmsBitMaskMode_Arc:
            gVbiParameters.CgmsData = SET_CGMS_ARC_BITS(gVbiParameters.CgmsData, data);
        break;

        case CgmsBitMaskMode_Format:
            gVbiParameters.CgmsData = SET_CGMS_FORMAT_BITS(gVbiParameters.CgmsData, data);
        break;

        case CgmsBitMaskMode_Copy1:
            gVbiParameters.CgmsData = SET_CGMS_COPY1_BITS(gVbiParameters.CgmsData, data);
        break;

        case CgmsBitMaskMode_Copy2:
            gVbiParameters.CgmsData = SET_CGMS_COPY2_BITS(gVbiParameters.CgmsData, data);
        break;
        default:
            return BERR_TRACE(PARAMETER_ERROR);
        break;
    }

    BDBG_MSG(("CgmsData %x\n", gVbiParameters.CgmsData));
    nerr = NEXUS_Display_SetCgms(g_BspCfgHandles.hSdDisplay, gVbiParameters.CgmsData);
    if(nerr){return BERR_TRACE(NOT_OK);}
Done:
    return hdiStatus;
}

/******************************************************************************

******************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_CgmsEnable(bool enable)
{
    HDI_STATUS hdiStatus = OK;
    NEXUS_Error nerr;

    NEXUS_DisplayVbiSettings   vbiSettings;

    gVbiParameters.CgmsEnabled = enable;

    NEXUS_Display_GetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);
    vbiSettings.cgmsEnabled = enable;
    nerr = NEXUS_Display_SetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);
    if(nerr){return BERR_TRACE(NOT_OK);}
    return hdiStatus;
}


/****************************************************************************
    Get the CGMS type supported based on the display NTSC/PAL
****************************************************************************/
bool
BCMVIDEO_Vbi_IsCgmsWithWss(NEXUS_VideoFormat format)
{
    bool bIsCgmsAtWss;
    switch(format)
    {
        case NEXUS_VideoFormat_ePalM:
        case NEXUS_VideoFormat_ePalN:
        case NEXUS_VideoFormat_ePalNc:
        case NEXUS_VideoFormat_ePalB:
        case NEXUS_VideoFormat_ePalB1:
        case NEXUS_VideoFormat_ePalD:
        case NEXUS_VideoFormat_ePalD1:
        case NEXUS_VideoFormat_ePalG:
        case NEXUS_VideoFormat_ePalH:
        case NEXUS_VideoFormat_ePalK:
        case NEXUS_VideoFormat_ePalI:
        case NEXUS_VideoFormat_eSecamL:
            bIsCgmsAtWss = true;
        break;
        case NEXUS_VideoFormat_eNtsc:
        case NEXUS_VideoFormat_e480p:
        case NEXUS_VideoFormat_e720p:
        case NEXUS_VideoFormat_e1080i:
        default:
            bIsCgmsAtWss = false;
        break;
    }

    return bIsCgmsAtWss;
}


