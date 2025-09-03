/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  ioctl_destringify.c
*  Author              :  Babu Shanmugam
*  Originated          :  16/02/2009
*
*  Description         :  Debug module for open, close & ioctls
*
******************************************************************************/
/*CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59 */
#ifdef STBS
#include <stdio.h>				/* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */
#endif

#ifdef FDDBG_ENABLED

#include <stdio.h>
#include <asm/ioctl.h>

#define CDI_IOCTL_DEFINITIONS "ioctl_magic.h"
#define CDI_DVBCI_ID   (1)
#define EMODULEREMOVED (1)
#define CDI_BSKYB_ID   (1)
#define CDI_SVP_ID     (1)

#include "macro.h"

#define GET_OFFSET(x)  g_aroff_##x
#define SIZE_GMACRO(x) (sizeof(x)/sizeof(IOCTL_INFO))

char *browse_ioctl_list(IOCTL_INFO *info, int offset, int size, int num);

char *destringify_ioctl(int request){
    char type = _IOC_TYPE(request);
    int num   = _IOC_NR(request);
    IOCTL_INFO *info = NULL;
    int offset = 0;
    int size   = 0;

    switch(type){
        case 'A':
            info = gmacro_A;
            size = SIZE_GMACRO(gmacro_A);
            break;
        case 'B':
            info = gmacro_B;
            size = SIZE_GMACRO(gmacro_B);
            
            if(num >= CDI_DEV_TUNER_BSKYB_BASE)
                offset = GET_OFFSET(CDI_DEV_TUNER_BSKYB_BASE);
            else if(num >= CDI_DEV_IPDGR_BASE)
                offset = GET_OFFSET(CDI_DEV_IPDGR_BASE);
            else if (num >= CDI_DEV_IPFE_BASE)
                offset = GET_OFFSET(CDI_DEV_IPFE_BASE);
            else if(num >= CDI_DEV_MPGENC_BASE)
                offset = GET_OFFSET(CDI_DEV_MPGENC_BASE);
            else if(num >= CDI_DEV_DIGIT_BASE)
                offset = GET_OFFSET(CDI_DEV_DIGIT_BASE);
            else 
                offset = GET_OFFSET(CDI_DEV_TUNER_BASE);
            break;
        case 'C':
            info = gmacro_C;
            size = SIZE_GMACRO(gmacro_C);

            if(num >= CDI_DEV_DMXICAMDESC_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXICAMDESC_BASE);
            else if (num >= CDI_DEV_DMXCHINP_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXCHINP_BASE);
            else if (num >= CDI_DEV_DMXRASPIDX_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXRASPIDX_BASE);
            else if (num >= CDI_DEV_DMXRASPCTL_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXRASPCTL_BASE);
            else if (num >= CDI_DEV_DMXECMCRPT_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXECMCRPT_BASE);
            else if (num >= CDI_DEV_DMXICAMECM_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXICAMECM_BASE);
            else if (num >= CDI_DEV_DMXICAMEMM_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXICAMEMM_BASE);
            else if (num >= CDI_DEV_DMXICAMCTRL_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXICAMCTRL_BASE);
            else if (num >= CDI_DEV_DMXRASP_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXRASP_BASE);
            else if (num >= CDI_DEV_DMXOUTP_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXOUTP_BASE);
            else if (num >= CDI_DEV_DMXINP_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXINP_BASE);
            else if (num >= CDI_DEV_DMXRMX_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXRMX_BASE);
            else if (num >= CDI_DEV_DMXCLFLT_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXCLFLT_BASE);
            else if (num >= CDI_DEV_DMXSEFLT_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXSEFLT_BASE);
            else if (num >= CDI_DEV_DMXELFLT_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXELFLT_BASE);
            else if (num >= CDI_DEV_VGDMXDESC_BASE)
                offset = GET_OFFSET(CDI_DEV_VGDMXDESC_BASE);
            else if (num >= CDI_DEV_DMXDESC_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXDESC_BASE);
            else if (num >= CDI_DEV_DMXTPFLT_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXTPFLT_BASE);
            else if (num >= CDI_DEV_DMXTSCH_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXTSCH_BASE);
            else if (num >= CDI_DEV_VGDMXCTRL_BASE)
                offset = GET_OFFSET(CDI_DEV_VGDMXCTRL_BASE);
            else if (num >= CDI_DEV_DMXCTRL_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXCTRL_BASE);
            else if (num >= CDI_DEV_DMXCOM_BASE)
                offset = GET_OFFSET(CDI_DEV_DMXCOM_BASE);
            
            break;
        case 'D':
            info = gmacro_D;
            size = SIZE_GMACRO(gmacro_D);
            
            if(num >= CDI_DEV_SSCHAN_BASE)
                offset = GET_OFFSET(CDI_DEV_SSCHAN_BASE);
            else if (num >= CDI_DEV_SSCTRL_BASE)
                offset = GET_OFFSET(CDI_DEV_SSCTRL_BASE);
            
            break;
        case 'E':
            info = gmacro_E;
            size = SIZE_GMACRO(gmacro_E);

            if(num >= CDI_DEV_IFMDEC_BASE)
                offset = GET_OFFSET(CDI_DEV_IFMDEC_BASE);
            else if(num >= CDI_DEV_VIDDEC_BASE)
                offset = GET_OFFSET(CDI_DEV_VIDDEC_BASE);
            else if(num >= CDI_DEV_AUDDEC_BASE);
                offset = GET_OFFSET(CDI_DEV_AUDDEC_BASE);
                
            break;
        case 'F':
            info = gmacro_F;
            size = SIZE_GMACRO(gmacro_F);

            if(num >= CDI_DEV_PCMPLY_BASE)
                offset = GET_OFFSET(CDI_DEV_PCMPLY_BASE);
            else if (num >= CDI_DEV_AUDPOPR_BASE)
                offset = GET_OFFSET(CDI_DEV_AUDPOPR_BASE);
            else if (num >= CDI_DEV_AUDMIX_BASE)
                offset = GET_OFFSET(CDI_DEV_AUDMIX_BASE);
            
            break;
        case 'G':
            info = gmacro_G;
            size = SIZE_GMACRO(gmacro_G);
            
            break;
        case 'H':
            info = gmacro_H;
            size = SIZE_GMACRO(gmacro_H);
            
            if (num >= CDI_DEV_VGSCRDR_BASE)
                offset = GET_OFFSET(CDI_DEV_VGSCRDR_BASE);
            else if (num >= CDI_DEV_SCREAD_BASE)
                offset = GET_OFFSET(CDI_DEV_SCREAD_BASE);
            
            break;
        case 'I':
            info = gmacro_I;
            size = SIZE_GMACRO(gmacro_I);

            if(num >= CDI_DEV_VIEWPORT_BASE)
                offset = GET_OFFSET(CDI_DEV_VIEWPORT_BASE);
            else if (num >= CDI_DEV_BLENDER_BASE)
                offset = GET_OFFSET(CDI_DEV_BLENDER_BASE);
            else if (num >= CDI_DEV_BLITTER_BASE)
                offset = GET_OFFSET(CDI_DEV_BLITTER_BASE);
            else if (num >= CDI_DEV_SURFACE_BASE)
                offset = GET_OFFSET(CDI_DEV_SURFACE_BASE);
            
            break;
        case 'J':
            info = gmacro_J;
            size = SIZE_GMACRO(gmacro_J);

            if (num >= CDI_DEV_VBI_BASE)
                offset = GET_OFFSET(CDI_DEV_VBI_BASE);
            else if (num >= CDI_DEV_AVOUT_BASE)
                offset = GET_OFFSET(CDI_DEV_AVOUT_BASE);
            else if (num >= CDI_DEV_REMOD_BASE)
                offset = GET_OFFSET(CDI_DEV_REMOD_BASE);
            else if (num >= CDI_DEV_SCART_BASE)
                offset = GET_OFFSET(CDI_DEV_SCART_BASE);
            else if (num >= CDI_DEV_AVMIX_BASE)
                offset = GET_OFFSET(CDI_DEV_AVMIX_BASE);
            else if (num >= CDI_DEV_AUDOUT_BASE)
                offset = GET_OFFSET(CDI_DEV_AUDOUT_BASE);
            else if (num >= CDI_DEV_HDDAC_BASE)
                offset = GET_OFFSET(CDI_DEV_HDDAC_BASE);
            else if (num >= CDI_DEV_DENC_BASE)
                offset = GET_OFFSET(CDI_DEV_DENC_BASE);

            break;
        case 'K':
            info = gmacro_K;
            size = SIZE_GMACRO(gmacro_K);

            if (num >= CDI_DEV_GPDCHAN_BASE)
                offset = GET_OFFSET(CDI_DEV_GPDCHAN_BASE);
            else if (num >= CDI_DEV_CONMEM_BASE )
                offset = GET_OFFSET(CDI_DEV_CONMEM_BASE);
            
            break;
        case 'L':
            info = gmacro_L;
            size = SIZE_GMACRO(gmacro_L);

            if (num >= CDI_DEV_SWITCH_BASE)
                offset = GET_OFFSET(CDI_DEV_SWITCH_BASE);
            else if (num >= CDI_DEV_USRINP_BASE)
                offset = GET_OFFSET(CDI_DEV_USRINP_BASE);

            break;
        case 'M':
            info = gmacro_M;
            size = SIZE_GMACRO(gmacro_M);

            if (num >= CDI_DEV_IRBLAST_BASE)
                offset = GET_OFFSET(CDI_DEV_IRBLAST_BASE);
            else if (num >= CDI_DEV_FPSEG_BASE)
                offset = GET_OFFSET(CDI_DEV_FPSEG_BASE);
            else if (num >= CDI_DEV_FPIND_BASE)
                offset = GET_OFFSET(CDI_DEV_FPIND_BASE);
            
            break;
        case 'N':
            info = gmacro_N;
            size = SIZE_GMACRO(gmacro_N);
            
            if (num >= CDI_DEV_VI_BASE)
                offset = GET_OFFSET(CDI_DEV_VI_BASE);
            else if (num >= CDI_DEV_POWER_BASE)
                offset = GET_OFFSET(CDI_DEV_POWER_BASE);
            else if (num >= CDI_DEV_RTC_BASE)
                offset = GET_OFFSET(CDI_DEV_RTC_BASE);
            else if (num >= CDI_DEV_RESET_BASE)
                offset = GET_OFFSET(CDI_DEV_RESET_BASE);
            else if (num >= CDI_DEV_RELAYS_BASE)
                offset = GET_OFFSET(CDI_DEV_RELAYS_BASE);
            else if (num >= CDI_DEV_TEMPSEN_BASE)
                offset = GET_OFFSET(CDI_DEV_TEMPSEN_BASE);

            break;
        case 'O':
            info = gmacro_O;
            size = SIZE_GMACRO(gmacro_O);
            
            break;
        case 'P':
            info = gmacro_P;
            size = SIZE_GMACRO(gmacro_P);

            if (num >= CDI_DEV_HDMI_BASE)
                offset = GET_OFFSET(CDI_DEV_HDMI_BASE);
            else if (num >= CDI_DEV_DIGIOUT_BASE)
                offset = GET_OFFSET(CDI_DEV_DIGIOUT_BASE);
            else if (num >= CDI_DEV_1394_BASE)
                offset = GET_OFFSET(CDI_DEV_1394_BASE);
            else if (num >= CDI_DEV_SPDIF_BASE)
                offset = GET_OFFSET(CDI_DEV_SPDIF_BASE);
            else if (num >= CDI_DEV_DVIHDMI_BASE)
                offset = GET_OFFSET(CDI_DEV_DVIHDMI_BASE);

            break;
        default:
            return NULL;
    }
    /*printf("%c : of %d : nr %x, sz = %d\n", type, offset, num, size);*/
    return browse_ioctl_list(info, offset, size, num);
}

char *browse_ioctl_list(IOCTL_INFO *info, int offset, int size, int num){
    int loop_var         = offset;
    int loop_limit       = size;
    IOCTL_INFO *tmp_info = (info + offset);

    while(loop_var < loop_limit){
        if(info[loop_var].num == num){
            return info[loop_var].name;
        }
        loop_var++;
    }
    return NULL;
}

#endif
