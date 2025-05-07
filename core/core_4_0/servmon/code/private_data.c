/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Viasat,TC
*  Task/Module Name    : SVM
*  File Name           : private_data.c
*  Author              : RohitB
*  Originated          : March 14 2011 13:15:00
*
*  Description         : Contains the APIs called from SHIM to transfer private
                         data like PMT,ECM etc.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   $$Date: $
*
******************************************************************************/
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"
#include "xt_t048.h"
#include "ucos.h"

#ifdef ENABLE_NWFILE_PLAYBACK
/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hdishim_demux.h"
#include "hdifront.h"
#include "shimip.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apicontext.h"

/* Intermodule includes */
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "database.h"
#include "xconn.h"
#include "sienq.h"
#include "coredbg.h"
#include "coretask.h"
#include "enqutils.h"
#include "private_data.h"
#include "cmi_cmm.h"

/* Intramodule includes */
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "svmevent.h"
#include "servctrl.h"
#include "dvb.h"

#define TABLE_ID_PMT          ( 0x02 )
#define TRANSPORT_PACKET_SIZE (188)
#define INVALID_STREAM_TYPE   (0xFF)

#ifdef ENABLE_IP_ABR_SCRAMBLED

static ECM_DATA g_NWFECMData = {{0},{0},0};
static UBYTE GetFreeECMBuffer(UBYTE** ecm_buffer);
static void MarkECMBufferAsUsed(UBYTE buffer_mask);
void MarkECMBufferAsUnused(UBYTE buffer_mask);

#endif /*ENABLE_IP_ABR_SCRAMBLED*/

/* Function prototype */
static STATUS TransferPmtData(XCONNECTION xconnection, USHORT PvtDataLength, UBYTE *PvtData);
static STATUS CreatePseudoPMT(XCONNECTION xconnection, SHIM_USER_CONTENT_COMPONENTS *p_components, UBYTE *section_data,USHORT *section_length);
static STATUS ProcessUserComponents(XCONNECTION xconnection, SHIM_USER_CONTENT_COMPONENTS *comp_info);
static void IncreaseCompDescLength(USHORT Length,UBYTE * esInfoLength);
static USHORT AddStreamInfoToSection(UBYTE *section, UBYTE stream_type, USHORT stream_id, UBYTE **esInfoLength);
static USHORT AddLanguageDescriptorToSection(UBYTE *section, const char *Language,UBYTE *esInfoLength);
static USHORT AddAC3DescriptorToSection(UBYTE *section, UBYTE stream_type, UBYTE *esInfoLength);
static USHORT AddSubtitleDescriptorToSection(UBYTE *section, SHIM_USER_CONTENT_COMPONENT_DESCRIPTION *components, UBYTE *es_info_length);
UBYTE MappingESDToDVBStreamTypes(SHIM_COMPONENT_TYPE component_type, UBYTE esd_type);


HDI_STATUS CORETransferPrivateData(XCONNECTION xconnection,SHIM_PRIVATE_DATA* p_private_data);
HDI_STATUS CORE_FindPreferredESPids(XCONNECTION xconnection, SHIM_USER_CONTENT_COMPONENTS* p_all_component_info
                                ,SHIM_USER_CONTENT_SELECTED_PIDS* p_selected_pids);

extern void GetPreferedVideoPid(UBYTE *section, USHORT *es_pid,UBYTE *component_tag);
extern void GetPreferedAudioPid(XCONNECTION xconnection, UBYTE *section, USHORT *audio_pid);
extern void GetPreferedSubtitlePid(XCONNECTION xconnection, UBYTE *section, USHORT *subtitle_pid);

#ifdef ENABLE_IP_ABR_SCRAMBLED

/*******************************************************************************
 *
 *  Function Name : GetFreeECMBuffer
 *  Description   : Fetches the ECM buffer that is currently free
 *
 *
 *  Parameters    : ecm_buffer := [OUT]ecm buffer that is available to use to transfer to veri
 *  Changes       :
 *  Returns       : ret_buffer_type :- PRIMARY_ECM_FLAG OR SECONDARY_ECM_FLAG
 *
 ******************************************************************************/
static UBYTE GetFreeECMBuffer(UBYTE** ecm_buffer)
{
	UBYTE ret_buffer_mask = 0xFF;
	
	if((g_NWFECMData.ecm_used_mask & PRIMARY_ECM_FLAG) == 0)
	{
		/*if the primary buffer is available, use the primary ECM buffer*/
		*ecm_buffer = g_NWFECMData.primary;
		ret_buffer_mask = PRIMARY_ECM_FLAG;
	}
	else if((g_NWFECMData.ecm_used_mask & SECONDARY_ECM_FLAG) == 0)
	{
		/*if secondary buffer is available, use the secondary ECM buffer*/
		*ecm_buffer = g_NWFECMData.secondary;
		ret_buffer_mask = SECONDARY_ECM_FLAG;
	}
	else
	{
		XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetFreeECMBuffer",
			"no buffer is available"));
	}

	return ret_buffer_mask;
}
/*******************************************************************************
 *
 *  Function Name : MarkECMBufferAsUsed
 *  Description   : Mark the primary or secondary buffer or both ECM buffers as used
 *
 *
 *  Parameters    : UBYTE mask :- PRIMARY_ECM_FLAG or SECONDARY_ECM_FLAG
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void MarkECMBufferAsUsed(UBYTE buffer_mask)
{
	g_NWFECMData.ecm_used_mask |= buffer_mask; 	
}
/*******************************************************************************
 *
 *  Function Name : MarkECMBufferAsUnused
 *  Description   : Mark the primary or secondary buffer or both ECM buffers as unused
 *
 *
 *  Parameters    : UBYTE mask :- PRIMARY_ECM_FLAG or SECONDARY_ECM_FLAG
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void MarkECMBufferAsUnused(UBYTE buffer_mask)
{
	if((buffer_mask == PRIMARY_ECM_FLAG) || (buffer_mask == SECONDARY_ECM_FLAG))
	{
		g_NWFECMData.ecm_used_mask &= (~buffer_mask); 	
	}
}

#endif /*ENABLE_IP_ABR_SCRAMBLED*/

/*******************************************************************************
 *
 *  Function Name : CORE_FindPreferredESPids
 *  Description   : Get user preferred ES pids from core, function called from SHIM. 
 *
 *  Parameters    : XCONNECTION xconnection
 *                : _in_ SHIM_USER_CONTENT_COMPONENTS *component info
 *                : _out_ SHIM_USER_CONTENT_SELECTED_PIDS selected pids.
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

HDI_STATUS CORE_FindPreferredESPids(XCONNECTION xconnection, SHIM_USER_CONTENT_COMPONENTS* p_all_component_info
                                ,SHIM_USER_CONTENT_SELECTED_PIDS* p_selected_pids)
{
    HDI_STATUS  status = ERROR;
    USHORT      section_length = 0;
    UBYTE       component_tag;
    UBYTE       section_data[TRANSPORT_PACKET_SIZE - 4] = {0}; /*  4-byte header */

    if(p_all_component_info != NULL && p_selected_pids != NULL)
    {
        status = CreatePseudoPMT(xconnection, p_all_component_info, section_data, &section_length);
        if(status == OK)
        {
            GetPreferedVideoPid(section_data, &(p_selected_pids->video_pid), &component_tag);
            GetPreferedAudioPid(xconnection,section_data, &(p_selected_pids->audio_pid));
            GetPreferedSubtitlePid(xconnection,section_data, &(p_selected_pids->subtitle_pid));
        }
        else
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORETransferPrivateData",
                "Failed to create pseudo pmt, xconnection = %u, status = %d ",xconnection ,status));
        }
    }
    else
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORETransferPrivateData",
        "Null arguments passed , xconnection=%u",xconnection));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CORETransferPrivateDataEx
 *  Description   : Callback function called from SHIM, notifying CORE, pmt and
 *                  ecm arrived, used in ABR live streaming, also passes the section
 *                  data
 *
 *  Parameters    : XCONNECTION xconnection
 *                : UBYTE *pmt_data
 *                : USHORT pmt_data_length
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS CORETransferPrivateData(XCONNECTION xconnection, SHIM_PRIVATE_DATA* p_private_data )
{
    DBM_PL_PVT_SECTION_DATA payload;
    HDI_STATUS status = ERROR;
#ifdef ENABLE_IP_ABR_SCRAMBLED
   UBYTE buffer_mask = 0xFF;
#endif /*ENABLE_IP_ABR_SCRAMBLED*/				

    /* check the pmt_data pointer */
    if(p_private_data != NULL)
    {
    	 XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CORETransferPrivateData",
                       		"xconnection %u p_private_data type = %d", xconnection ,p_private_data->data_type));

        if(p_private_data->data_type == SHIM_PRIVATE_DATA_TYPE_ECM)
        {
#ifdef ENABLE_IP_ABR_SCRAMBLED
       
			UBYTE* ecm_buffer = NULL;

			/*fetch the ECM buffer which is free currently*/
			buffer_mask = GetFreeECMBuffer(&ecm_buffer);

			if((buffer_mask == PRIMARY_ECM_FLAG) || (buffer_mask == SECONDARY_ECM_FLAG))
			{
				MarkECMBufferAsUsed(buffer_mask);
				
				/*initialize the ECM buffer used*/
				memset(ecm_buffer,0x0,MAX_ECM_TABLE_SIZE);

		                if(ecm_buffer != NULL)
		                {
		                     memcpy(ecm_buffer,p_private_data->payload.ecm_info.ecm_block,p_private_data->payload.ecm_info.actual_ecm_size); 					
				  }
				
		                payload.private_data_length = (USHORT)p_private_data->payload.ecm_info.actual_ecm_size;		
		                payload.private_data_type = PRIVATE_DATA_TYPE_ECM;
		                payload.private_data = ecm_buffer;
				  payload.buffer_mask = buffer_mask;
				  payload.free_ecm_data = MarkECMBufferAsUnused;
		                status = OK;
            		}
			else
			{
				XCONN_LEVEL3_DBG(( CORE_SEVERITY_CRITICAL, 
								   INS_FILE_LINE, 
								   "CORETransferPrivateData",
								   "no ECM buffer available"
								   ));			
			}
#endif /*ENABLE_IP_ABR_SCRAMBLED*/				
        }
        else if(p_private_data->data_type == SHIM_PRIVATE_DATA_TYPE_PMT)
        {
            payload.private_data_length = (USHORT)p_private_data->payload.pmt_info.actual_pmt_size;
            payload.private_data = (UBYTE *)&(p_private_data->payload.pmt_info.pmt);
            payload.private_data_type = PRIVATE_DATA_TYPE_PMT;

            status = TransferPmtData(xconnection, payload.private_data_length, payload.private_data);
        }
		/* CQ 1104554 - Changes for Non TS streaming  */
        else if(p_private_data->data_type == SHIM_PRIVATE_DATA_TYPE_USER_CONTENT)
        {
             status = ProcessUserComponents(xconnection, &p_private_data->payload.comp_info);
             payload.private_data_type = PRIVATE_DATA_TYPE_USER_CONTENT;
        }

        /* post DBM_EV_HANDLE_PRV_SECTION_DATA to dbman */
        if(status == OK)
        {
            payload.xconnection = xconnection;

            status = OSQEasyPost(&payload, sizeof(DBM_PL_PVT_SECTION_DATA), DBM_EV_QUEUE, SVM_TASK, DBM_TASK,
                				 DBM_EV_HANDLE_PRV_SECTION_DATA);

#ifdef ENABLE_IP_ABR_SCRAMBLED
			if(status != OK)
			{
				 XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, 
				 					INS_FILE_LINE, 
				 					"CORETransferPrivateData",
                      				"post to dbman failed with reason  = %d for xconn = %d type = %d",status,xconnection,p_private_data->data_type));
				 
				 if(p_private_data->data_type == SHIM_PRIVATE_DATA_TYPE_ECM)
				 {				 
				 	MarkECMBufferAsUnused(buffer_mask);	
				 }
			}	
#endif /*ENABLE_IP_ABR_SCRAMBLED*/							
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name :  ProcessUserComponents
 *  Description       : Forms PMT with the user components and makes call to Transfer the PMT data 
 *                           obtained from driver to CORE buffer
 *  Parameters       : XCONNECTION xconnection
 *                         : SHIM_USER_CONTENT_COMPONENTS *comp_info
 *  Changes           :
 *  Returns            : status
 *
 ******************************************************************************/

static STATUS ProcessUserComponents(XCONNECTION xconnection, SHIM_USER_CONTENT_COMPONENTS *comp_info)
{
   PMT_NWF_PLBK_CTRL    *pmt_nwf_plbk_ctrl = NULL;
   UBYTE                new_version = INVALID_PMT_VERSION;
   UBYTE                old_version = INVALID_PMT_VERSION;
   UBYTE                *section_pointer = NULL;
   UBYTE                section_data[TRANSPORT_PACKET_SIZE - 4]; /*  4-byte header */
   USHORT               section_length = 0;
   STATUS               status = NOT_OK;

   status = CreatePseudoPMT(xconnection, comp_info, section_data, &section_length);

   if(OK == status)
   {
       if((pmt_nwf_plbk_ctrl = FindNwfPlbkCtrl(xconnection)) != NULL)
       {
           old_version = pmt_nwf_plbk_ctrl->pmt_version;
           section_pointer = &(section_data[0]);
           new_version = GET_VERSION_NUMBER(section_pointer);

           if (old_version != INVALID_PMT_VERSION && old_version != new_version)
           {
               pmt_nwf_plbk_ctrl->is_pmt_updated = TRUE;
           }
       }
       status = TransferPmtData(xconnection, section_length, section_data);
   }
   return status;
}

/*******************************************************************************
 *
 *  Function Name :  IncreaseCompDescLength
 *  Description       : Increases the descriptor length of the current component for the length provided
 *  Parameters       :
 *                         :
 *  Changes           :
 *  Returns            : None
 *
 ******************************************************************************/

static void IncreaseCompDescLength(USHORT length,UBYTE * es_info_length)
{
  if (es_info_length) {
     length += ((*es_info_length & 0x0F) << 8) | *(es_info_length + 1);
     *es_info_length = 0xF0 | MSB_ONLY(length);
     *(es_info_length + 1) = LSB_ONLY(length);
     }
}

/*******************************************************************************
 *
 *  Function Name :  AddStreamInfoToSection
 *  Description       :  Adds Stream Info to the pmt section being formed
 *                           
 *  Parameters       : 
 *                         : 
 *  Changes           :
 *  Returns            : USHORT
 *
 ******************************************************************************/

static USHORT AddStreamInfoToSection(UBYTE *section, UBYTE stream_type, USHORT stream_id, UBYTE **es_info_length)
{
  USHORT i = 0;
  
  section[i++] = stream_type; /* stream type */
  section[i++] = 0xE0 | MSB_ONLY(stream_id);  /* reserved (3), pid higher bytes (5) */
  section[i++] = LSB_ONLY(stream_id);; /* pid lower bytes */
  *es_info_length = &section[i];
  section[i++] = 0xF0; /* reserved (4), component desc length higher bytes */
  section[i++] = 0x00; /* component desc length lower bytes */
  return i;
}

/*******************************************************************************
 *
 *  Function Name :  AddLanguageDescriptorToSection
 *  Description       :  adds language descriptor for the audio component to the pmt section being formed
 *                           
 *  Parameters       : 
 *                         : 
 *  Changes           :
 *  Returns            : USHORT
 *
 ******************************************************************************/

static USHORT AddLanguageDescriptorToSection(UBYTE *section, const char *language,UBYTE *es_info_length)
{
  USHORT i = 0;
  section[i++] = (UBYTE)DT_ISO_639_LANGUAGE;
  section[i++] = 0x04; /* length */
  section[i++] = *language++;
  section[i++] = *language++;
  section[i++] = *language++;
  section[i++] = 0x01; /* audio type */
  IncreaseCompDescLength(i, es_info_length);
  return i;
}

/*******************************************************************************
 *
 *  Function Name :  AddAC3DescriptorToSection
 *  Description       : Adds ac3 descriptor for the audio component to the pmt section being formed
 *                           
 *  Parameters       : 
 *                         : 
 *  Changes           :
 *  Returns            : USHORT
 *
 ******************************************************************************/

static USHORT AddAC3DescriptorToSection(UBYTE *section, UBYTE stream_type, UBYTE *es_info_length)
{
  USHORT i = 0;
  
  if(ESD_AUDIO_AC3 == stream_type)
  {
    section[i++] = (UBYTE)DT_AC3_DVB_AUDIO_STREAM;
  }
  else
  {
    section[i++] = (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM;
  }
  section[i++] = 0x01; /* length */
  section[i++] = 0x00;
  IncreaseCompDescLength(i, es_info_length);
  return i;
}

/*******************************************************************************
 *
 *  Function Name :  AddSubtitleDescriptorToSection
 *  Description       : Adds TTML descriptor for the subtitle component to the pmt section being formed
 *                           
 *  Parameters       : 
 *                         : 
 *  Changes           :
 *  Returns            : USHORT
 *
 ******************************************************************************/

static USHORT AddSubtitleDescriptorToSection(UBYTE *section, SHIM_USER_CONTENT_COMPONENT_DESCRIPTION *components, UBYTE *es_info_length)
{
  USHORT i = 0;
  const char *language = components->language;

  section[i++] = (UBYTE)DT_EXTENSION_DESCRIPTOR;  //TTML

  section[i++] = 0x05; /* length */  
  	
  section[i++] = DT_SUBTITLE_TTML_EXT; /* desc tag ext   refer from dvb ttml docs*/

  section[i++] =*language++;
  section[i++] =*language++;
  section[i++] =*language++;  

  section[i++] = TTML_SUBTITLE_NORMAL_1; /* as of now hard coded subtitle_purpose and TTS.   For reference document DVB TTML Subtitling systems A174 July 2017 */

  IncreaseCompDescLength(i, es_info_length);
  return i;
}

 
 /*******************************************************************************
  *
  *  Function Name :  MappingESDToDVBStreamTypes
  *  Description	   : 
  * 				     
  *  Parameters 	  : 
  * 						
  *  Changes		   :
  *  Returns			: UBYTE stream_type
  *
  ******************************************************************************/
UBYTE MappingESDToDVBStreamTypes(SHIM_COMPONENT_TYPE component_type, UBYTE esd_type)
{
    UBYTE  stream_type = INVALID_STREAM_TYPE;

    if(SHIM_COMPONENT_AUDIO == component_type)
    {
        switch (esd_type)
        {
    /* Audio */
            case ESD_AUDIO_AC3:
                stream_type = STREAM_ATSC_AC3;/* STREAM_PRIVATE_DATA */
                break;
            case ESD_AUDIO_DOLBY_PLUS:        /* CQ1506405 */
                stream_type = STREAM_ATSC_AC3_PLUS;
                break;
            case ESD_AUDIO_MPEG4:
                stream_type = MPEG_4_AUDIO;
                break;
            case ESD_AUDIO_MPEG4_HE_AAC:
                stream_type = MPEG_4_AAC_AUDIO;
                break;
            case ESD_AUDIO_MPEG2_AAC:
                stream_type = MPEG_2_AAC_AUDIO;
                break;
            case ESD_AUDIO:
                stream_type = MPEG_2_AUDIO; /* MPEG_1_AUDIO */
                break;
            default:
                stream_type = MPEG_2_AUDIO;
                XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "MappingESDToDVBStreamTypes", "Invalid ESD type 0x%x",esd_type));          
                break;
        }
    }
/* Video */ 
    if(SHIM_COMPONENT_VIDEO == component_type)
    {
        switch (esd_type)
        {
            case ESD_VIDEO_MPEG4:
                stream_type = MPEG_4_VIDEO;
                break;
            case ESD_VIDEO:
                stream_type = MPEG_2_VIDEO; /* MPEG_1_VIDEO */
                break;
            case ESD_VIDEO_MPEG4_P2:
                stream_type = MPEG_4_PART2_VIDEO;
                break;
                
            case ESD_VIDEO_HEVC:
                 stream_type = HEVC_VIDEO;
                 break;

            default:
                stream_type = MPEG_2_VIDEO; /* MPEG_1_VIDEO */              
                XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "MappingESDToDVBStreamTypes", "Invalid ESD type 0x%x",esd_type));                      
                break;
        }
    }
/* Subtitle */ 
    if(SHIM_COMPONENT_SUBTITLES == component_type)
    {
        switch (esd_type)
        {
            case ESD_SUBTITLE_TTML:
                stream_type = STREAM_PRIVATE_DATA;	
                break;
            default:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "MappingESDToDVBStreamTypes", "Invalid ESD type 0x%x",esd_type));                      
                break;
        }
    }
    return stream_type;
}

/*******************************************************************************
 *
 *  Function Name : CreatePseudoPMT
 *  Description       : Creates PMT from the input component details 
 *
 *  Parameters      : XCONNECTION xconnection
 *                         : USER_CONTENT_COMPONENTS *p_components
 *                         : UBYTE *section_data
 *                         : USHORT *section_length
 *  Changes           :
 *  Returns            : status
 *
 ******************************************************************************/

static STATUS CreatePseudoPMT(XCONNECTION xconnection, SHIM_USER_CONTENT_COMPONENTS *p_components, UBYTE *section_data, USHORT *section_length)
{
    static UBYTE pmt_version_number = 0;
    USHORT program_info_length = 0;
    USHORT i = 0;
    USHORT j = 0;
    UBYTE *es_info_length = NULL;
    CORE_CONNECTION *pcc = NULL;
    USHORT service_id = 0; /* 0 is INVALID_SERVICE */
    UBYTE stream_type;
    USHORT sl = 0;


      memset(section_data, 0xFF, (TRANSPORT_PACKET_SIZE -4) /*sizeof(section_data)*/); /* Fill in the rest of the packet with padding bytes */

    /* check for wrap of version number */
        if(pmt_version_number == MAX_VERSION_NUMBER)
        {
            pmt_version_number = 1;
        }
        else
        {
            pmt_version_number++;
        }

        /* table id & section length */
        section_data[i++] = TABLE_ID_PMT;

        *section_length = i;
      
        section_data[i++] = 0xB0; /* section syntax indicator (1), dummy (3), section length higher bytes (4) - (filled in later) */
        section_data[i++] = 0x00; /* section length lower bytes (filled in later) */
     
        if(XCGetCoreConnection(xconnection, &pcc) == OK)
        {
            GetCurrentServiceId(pcc, &service_id);
        }
        /* service_id */
        section_data[i++] = MSB_ONLY(service_id); /* program_no */
        section_data[i++] = LSB_ONLY(service_id); /* program_no */
        
        /* version number & current_next indicator */
        section_data[i++] = (UBYTE)(0xC0 |
                                    (pmt_version_number << 1) |
                                    0x01);
        
        /* section number */
        section_data[i++] = 0; /* section_number always 0 */
        /* last section number */
        section_data[i++] = 0; /*last_section_number always 0 */

		/* Since pcr pid is not there */
        section_data[i++] = 0xE0 | 0x1F; /* reserved (3 bit ) & PCR pid , assuming pcr pid = 0x1FFF */
        section_data[i++] = 0xFF; /* PCR pid is 13 bits */ 

        section_data[i++] = 0xF0 | MSB_ONLY(program_info_length) ; /* Program Info length = 0  */

        section_data[i++] = LSB_ONLY(program_info_length);

        /**************************/
		/* Not needed to create Program_descriptor as program_info_length is 0 for pseudo PMT */
        /**************************/


        /**************************/
        /* STREAM TYPES below */
        /**************************/


       for(j = 0; j < p_components->num_components; j++)
        {
          es_info_length = NULL;
          stream_type = MappingESDToDVBStreamTypes(p_components->components[j].component_type, p_components->components[j].encoding);

          i += AddStreamInfoToSection(section_data + i, stream_type, p_components->components[j].stream_id, &es_info_length);

          if(p_components->components[j].component_type == SHIM_COMPONENT_AUDIO)
          {
             /* CQ1506405 */
             if((p_components->components[j].encoding == ESD_AUDIO_AC3)
                || (p_components->components[j].encoding == ESD_AUDIO_DOLBY_PLUS))
             {
                 i += AddAC3DescriptorToSection(section_data + i, p_components->components[j].encoding, es_info_length);
             }

             if(p_components->components[j].language[0] != '\0')
             {
                  i += AddLanguageDescriptorToSection(section_data + i, p_components->components[j].language, es_info_length);
             }
          }
          else if(p_components->components[j].component_type == SHIM_COMPONENT_SUBTITLES)
          {
	     if(p_components->components[j].encoding == ESD_SUBTITLE_TTML)	
	     {
                 i += AddSubtitleDescriptorToSection(section_data + i, &(p_components->components[j]), es_info_length);
	     }

          }
        }

     sl = i - *section_length - 2 + 4; /* -2 = SectionLength storage, +4 = length of CRC */
     section_data[*section_length] |= MSB_ONLY(sl) & 0x0F; 
     section_data[(*section_length) + 1] = LSB_ONLY(sl);

    /* CRC - this is not checked CRC_LENGTH = 4 */
    section_data[i++] = 0;
    section_data[i++] = 0;
    section_data[i++] = 0;
    section_data[i++] = 0;

    return (OK);
}



/*******************************************************************************
 *
 *  Function Name : TransferPmtData
 *  Description       : Transfers the PMT data obtained from driver to CORE buffer
 *
 *  Parameters      : XCONNECTION xconnection
 *                           : UBYTE *pmt_data
 *                           : USHORT pmt_data_length
 *  Changes           :
 *  Returns            : status
 *
 ******************************************************************************/
static STATUS TransferPmtData(XCONNECTION xconnection, USHORT PvtDataLength, UBYTE *PvtData)
{
    PMT_NWF_PLBK_CTRL *pmt_nwf_plbk_ctrl;
    USHORT parsed_length = 0;
    UBYTE version = 0;
    UBYTE table_id = 0x00;
    USHORT section_length = 0;
    UBYTE *section_pointer = NULL;
    STATUS status = NOT_OK;

    /* locate the instance of playback control for this xconnection */
    if((pmt_nwf_plbk_ctrl = FindNwfPlbkCtrl(xconnection)) != NULL)
    {
        while ( parsed_length < PvtDataLength )
        {
            table_id = PvtData[parsed_length];
            section_pointer = &(PvtData[parsed_length]);
            section_length = GET_SECTION_LENGTH( section_pointer );
            section_length += 3; /* to account for table id & section length */
            version = GET_VERSION_NUMBER( section_pointer );

            if ( table_id == TABLE_ID_PMT )
            {
                /* Process new PMT only if there is a version change */
                if (pmt_nwf_plbk_ctrl->pmt_version != version)
                {
                    /* Store last PMT version processed on this X connection */
                    pmt_nwf_plbk_ctrl->pmt_version = version;

                    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"TransferPmtData",
                                          "Process PMT, Version - %u, X - %u", version, xconnection));

                    if(pmt_nwf_plbk_ctrl->locked == 0)
                    {
                        /* primary_pmt_tag is not being used, so we can
                        copy the new PMT straight to the primary tag */
                        status = CopyCorePmtBuffer(&pmt_nwf_plbk_ctrl->primary_pmt_tag,
                                                       section_pointer,
                                                       section_length);
                    }
                    else
                    {
                        /* we must copy the new PMT to the secondary_pmt_tag
                        as the first is being used */
                        status = CopyCorePmtBuffer(&pmt_nwf_plbk_ctrl->secondary_pmt_tag,
                                                       section_pointer,
                                                       section_length);
                    }

                    break;
                }
            }

            parsed_length += section_length;
        }
    }

    return(status);
}

#endif /* ENABLE_NWFILE_PLAYBACK */
