/*
CQ=>ULive00652912 - Sometimes Review buffer doesnot split at all , when we pause the Live channel. v1.38
CQ=>ULive00758287 - Removal of warnings from SHIM2.0 - v1.44
CQ=>ULive00757901 - [GET IP PVR]Image is getting killed on bootup at 2 SR - v1.52
CQ=>ULive00785566 - [SHIM 2.0] Increase the maximum size for PES buffer and validate CRC required in section filter v1.60
CQ=>ULive00789682 - [Clone of 782733] - STB rebooted on running continues DCA stress overnight - ~2000 DCA actions - v1.62
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian v.175
CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian - v1.76
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00882638=>Box crashes on continuous channel zap. v1.86
CQ=>ULive00882888-SHIM needs to gracefully handle the zero length sections (clone of 797159) v1.87
CQ=>ULive00998462 - SHIM changes for NSK2.0 support - v2.38
CQ=>ULive01274174 - Extending the Section request API so that the section filters could be configured better (HDIRequestSectionAcquisitionXtEx) v2.80.1
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive02224691 - CDI Issue21 changes for Demux and Surface  CI_506,CI_518
CQ=>ULive02350009 - Adding support for EIT Canning in all components  CI_548
*/
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include "type.h"
#include "hditype.h"
#include "hdievent.h"
#include "ucos.h"
#include "hdishim_demux.h"
#ifdef SHIM_CONFIG_WRITE_EIT_SECTIONS_FOR_CANNING
#include "apitype.h"
#include "shim_eit_canning.h"
#endif


#include "demuxcommon.h"
#include "demuxsectionfilter.h"
#include "shim_dmx_priv.h"


/*************************/
/*  FUNCTION PROTOTYPES  */
/*************************/
extern DEMUX_GROUP_CAPABILITIES  *demux_group_caps;

extern void shim_dmx_write_section_fifo(void);

static UBYTE    section_discarded[DMX_SECTION_BUFFER_SIZE];

static int IsCRCRequired(UBYTE tableId)
{
    UBYTE crcEnabled=FALSE;
    
    switch(tableId)
    {
        case 0x70: /*TDT*/
        case 0x71: /*RST*/
        case 0x72: /*ST*/
        case 0x7E: /*DST*/
            crcEnabled= FALSE;
            break;
        case 0x73: /*TOT*/
#ifdef SHIM_CONFIG_ENABLE_CRC_FOR_TOT
            crcEnabled= TRUE;
#else
            crcEnabled= FALSE;
#endif
            break;
        default:
            crcEnabled= TRUE;
            break;
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "crcEnabled : %d",crcEnabled);
    return crcEnabled;
}


static int IsVersionAvailable(UBYTE tableId)
{
    UBYTE versionEnabled=TRUE;
    switch(tableId)
    {
        case 0x70: /*TDT*/
        case 0x71: /*RST*/
        case 0x72: /*ST*/
        case 0x73: /*TOT*/
        case 0x7E: /*DST*/
            versionEnabled= FALSE;
            break;
        default:
            versionEnabled= TRUE;
            break;
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "Version applicable : %d",versionEnabled);
    return versionEnabled;
}

HDI_STATUS dmx_section_filter_open_buffAlloc(int dmx_group_no, SHIM_DMX_SECTION_FILTER **sect_filter, uint8_t section_bank_id)
{
   char    section_filter_path[NDS_MAX_DEV_LENGTH];
   int     retval=OK;
   HDI_STATUS  status = OK;
   SHIM_DMX_SECTION_FILTER *filter=NULL;
   
   DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY, "dmx_group_no          = %d",dmx_group_no);
    
   DMX_SECTION_FIND_FREE_SECTION_FILTER(dmx_group_no, filter);
   if (NULL == filter) 
   {
      DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Failed to find free section filter");
      return NOT_OK;
   }
   sprintf(section_filter_path, "%s%d%s", DEMUX_DEVICE_NAME, dmx_group_no, SECT_FILTER);
       
   DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "Opening a Section FILTER device at %s", section_filter_path);
   filter->fd = DEMUX_SF_OPEN(section_filter_path, O_RDWR);
   if (filter->fd < 0)
   {
     DMX_SECTION_CLOSE_SECTION_FILTER(filter);
     DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Failed to close section filter %s. errno = %d",section_filter_path,errno);
     return NOT_OK;
   }
   else if(shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE)
   {

        if(section_bank_id != SHIM_INVALID_SECTION_BANK_ID)
        {
	   
             retval = DEMUX_SF_IOCTL(filter->fd, DEMUX_SECTIONFILTER_SELECT_BANK, &section_bank_id);     
             if(retval == -1)
             {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "IOCTL DEMUX_SECTIONFILTER_SELECT_BANK failed err = %d, section filters in use = %d", errno,shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse);
                    DEMUX_SF_CLOSE(filter->fd);
                    DMX_SECTION_CLOSE_SECTION_FILTER(filter);
                    status = NOT_OK;
             }
             else
             {
                     DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "IOCTL DEMUX_SECTIONFILTER_SELECT_BANK success");             
                     filter->bank_id = section_bank_id;
             }
        }
	 else
	 {

	       DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "No Section filters available ");
	       return NO_SECTION_FILTER;

	   }
   }
   else
   {
       
	   DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "Section Filter Banks Not supported");

   }
   filter->state = SHIM_DMX_FILTER_OPENED;

   //handle open error scenarios
       
   DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "Section filter move to opened state, fd = %d path : %s", filter->fd,section_filter_path);

   filter->buffer_size = MAX_SECTION_BUFFER_SIZE;
   retval = DEMUX_SF_IOCTL(filter->fd, DEMUX_SET_BUFFER_SIZE, &filter->buffer_size);     
   if(retval == -1)
   {
      DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "IOCTL DEMUX_SET_BUFFER_SIZE failed err = %d", errno);
	  
      DEMUX_SF_CLOSE(filter->fd);
      DMX_SECTION_CLOSE_SECTION_FILTER(filter);
      status = NOT_OK;
   }
   else
   {
      DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "Section filter moved to buffer allocated state, buffersize = %d", filter->buffer_size);
      filter->section_offset = 0;
      memset(filter->section_buffer,0,sizeof(filter->section_buffer));
      filter->state = SHIM_DMX_FILTER_BUFFER_ALLOCATED;  
      *sect_filter = filter; //bring this outside ..for error scenarios
         shim_vdmx[dmx_group_no].AllocatedsectfilterBuffPoolsize += MAX_SECTION_BUFFER_SIZE;         
   }
   DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "All success, returning OK, section filter state %d", filter->state);
   return status;
}


HDI_STATUS dmx_section_filter_attach_tpid(SHIM_DMX_SECTION_FILTER *filter, uint8_t tpid_id)
{
   HDI_STATUS retval=OK;
   int rv;

   DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY,"device with fd %d tpid_id %d", filter->fd, tpid_id);
   //check for filter null
   
   rv = DEMUX_SF_IOCTL(filter->fd, DEMUX_ATTACH_TPIDFILTER,&tpid_id);
   if(rv == -1)
   {
      DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "IOCTL DEMUX_ATTACH_TPIDFILTER failed err = %d", errno);
      DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK\n");
      retval = NOT_OK;
   }
   else
   {
      filter->state = SHIM_DMX_FILTER_ATTACHED;
      DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "Section filter move to attached state");
   }
   DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT,"retval %d", retval);
   return retval;
}


HDI_STATUS dmx_section_filter_setfilter_start_ex(SHIM_DMX_SECTION_FILTER *filter, 
                                                SECTION_FILTER_PARAMS *filter_params_p, 
                                                USHORT event_qualifier, 
                                                TAG request_tag)
{
    DemuxSectionfilter      demux_section_filter;
    int retval;
    HDI_STATUS status = OK;
    unsigned char error;
    
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY, " about to set the section filter and start");

    memset(&demux_section_filter, 0,sizeof(DemuxSectionfilter));

    if(filter_params_p->control_word & DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED)
    {
        
        demux_section_filter.control = DEMUX_SECTIONFILTER_CONTROL_CHECK_CRC;
    }
    
    if(filter_params_p->control_word & DEMUX_SECT_FILTER_CW_ONE_SHOT)
    {
        /* demux_section_filter is already memset to 0, so there can't be a junk value */
        demux_section_filter.control |= DEMUX_SECTIONFILTER_CONTROL_ONE_SHOT;
    }
    
    memcpy (&demux_section_filter.value[0],&filter_params_p->value[0],DEMUX_SECTIONFILTER_LENGTH);
    memcpy (&demux_section_filter.mask[0],&filter_params_p->mask[0],DEMUX_SECTIONFILTER_LENGTH);
    memcpy (&demux_section_filter.mode[0],&filter_params_p->mode[0],DEMUX_SECTIONFILTER_MODE_LENGTH);

    /* BEGIN_IRIS_DATA_SEC_NEGATIVE_FILTER */
    /* PURPOSE: To support splice negative filter  */
#if defined (SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT) || defined(IRIS_DATA_SEC_NEGATIVE_FILTER)
    filter->filter_mode = SECTION_FILTER_MODE_HARDWARE;
    shim_dmx_check_for_software_negative_filter(&demux_section_filter, filter,filter_params_p);
#endif /*SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT || IRIS_DATA_SEC_NEGATIVE_FILTER */
    /* END_IRIS_DATA_SEC_NEGATIVE_FILTER */

    SHIM_DMX_SECT_FILTER_SEMPEND(filter,error);
    if (error != OS_NO_ERR) 
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,SHIM_LOG_FATAL, "Failed to acquire section filter sem error :0x%x",error);
        return SHIM_DMX_NOT_OK;
    } 
    do
    {
       /* We should configure the filter only when the filter is in the attached state*/
        if(filter->state != SHIM_DMX_FILTER_ATTACHED)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "The Section filter is in a wrong state, state = %d",
                                                    filter->state );
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK");
            status =  SHIM_DMX_NOT_OK;
            break;
        }
        


        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "Setting a new filter for the section filter and moving it to stopped state");
        retval = DEMUX_SF_IOCTL(filter->fd, DEMUX_SECTIONFILTER_SET_FILTER, 
                   &demux_section_filter);
        if(retval == -1)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "IOCTL DEMUX_SECTIONFILTER_SET_FILTER failed err = %d", errno);
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK");
            status = SHIM_DMX_NOT_OK;
            break;
        }
       
        filter->state = SHIM_DMX_FILTER_STOPPED;

        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "Starting the filter");
        retval = DEMUX_SF_IOCTL(filter->fd, DEMUX_START,NULL);
        if(retval == -1)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "IOCTL DEMUX_START failed err = %d", errno);
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK");
            status = SHIM_DMX_NOT_OK;
            break;
        }
          

		filter->acquisition_mask  = ACQUIRE_SUB_TABLE;
        filter->sub_table_id_mask = EXTENSIONS_NONE;
        filter->version           = (demux_section_filter.value[3] & 0x3E) >> 1;
        filter->table_id          = demux_section_filter.value[0];
        filter->event_qualifier   = event_qualifier;
        filter->request_tag       = request_tag;
        filter->isversion_applicable = IsVersionAvailable(filter->table_id); /* Version comparison can't be done with the new interface */
        filter->control_word      = filter_params_p->control_word;

        /* BEGIN_IRIS_DATA_SEC_NEGATIVE_FILTER */
        /* PURPOSE: To support splice sw negative filter  */
#if defined (SHIM_DBG_SECT_FILTER_PARAMS) || defined (SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT) || defined(IRIS_DATA_SEC_NEGATIVE_FILTER)
        memcpy (&filter->value[0],&filter_params_p->value[0],DEMUX_SECTIONFILTER_LENGTH);
        memcpy (&filter->mode[0],&filter_params_p->mode[0],DEMUX_SECTIONFILTER_LENGTH);
        memcpy (&filter->mask[0],&filter_params_p->mask[0],DEMUX_SECTIONFILTER_LENGTH);
#endif
        /* END_IRIS_DATA_SEC_NEGATIVE_FILTER */

        /* Since, updating state variable adds the request to section poll, updating all other variables before */
        /* Refer CQ ULive00782733 RCA for Use case details */
        filter->state             = SHIM_DMX_FILTER_RUNNING;
    }while (FALSE);
    SHIM_DMX_SECT_FILTER_SEMPOST(filter);
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning OK");
    return status;
}



HDI_STATUS dmx_section_filter_setfilter_start(SHIM_DMX_SECTION_FILTER *filter, SUB_TABLE_PARAMS *sub_table_filter_params_p, ACQUISITION_PARAMS *acquisition_filter_params_p, USHORT event_qualifier, TAG request_tag)
{
    DemuxSectionfilter      demux_section_filter;
    UBYTE MSB_BYTE, LSB_BYTE;
    int retval;
    HDI_STATUS status = OK;
    unsigned char error;
    
    
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY, " about to set the section filter and start");

    memset(&demux_section_filter, 0,sizeof(DemuxSectionfilter));
    filter->control_word  = 0;
    
    if(IsCRCRequired(sub_table_filter_params_p->table_id))
    {
        filter->control_word  = DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED;
        demux_section_filter.control= DEMUX_SECTIONFILTER_CONTROL_CHECK_CRC;
    }
#ifdef CRC_CHECK_REQUIRED
    filter->control_word  |= DEMUX_SECT_FILTER_CW_IS_CRC_FAILURE_NOTIFY_REQUIRED;
#endif
    
   /* Only in case of Section acquisition we should set the first section number. */
    if((acquisition_filter_params_p->acquisition_mask == ACQUIRE_SECTIONS) ||
       (acquisition_filter_params_p->acquisition_mask == ACQUIRE_SECTIONS_VERSION)){
        demux_section_filter.mask[4]    = 0xFF;
        demux_section_filter.value[4]   = acquisition_filter_params_p->first_section_number;
    }
#ifdef NEGATIVE_FILTERING_SUPPORTED  
    if(acquisition_filter_params_p->acquisition_mask==ACQUIRE_SUB_TABLE_VERSION_NEGATIVE)
    {
        demux_section_filter.mask[3]=0x3e;
        demux_section_filter.mode[3]=0x3e;
        demux_section_filter.value[3]=acquisition_filter_params_p->version_number;
        /*version number is 3rd to 7th bit of 3rd byte*/
        demux_section_filter.value[3]= demux_section_filter.value[3] <<1;
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "version no=%d",(demux_section_filter.value[3] & 0x3e )>>1);
    }
      #endif     
    switch (sub_table_filter_params_p->sub_table_id_mask)
    {
        case EXTENSIONS_123:
            demux_section_filter.mask[8] = 0xFF;
            demux_section_filter.mask[9] = 0xFF;
            MSB_BYTE=sub_table_filter_params_p->table_id_extension_3>>8;
            LSB_BYTE=sub_table_filter_params_p->table_id_extension_3 & 0x00FF;
            memcpy(&(demux_section_filter.value[8]),&MSB_BYTE,1);
            memcpy(&(demux_section_filter.value[9]),&LSB_BYTE,1);
            /* No break here */
        case EXTENSIONS_12:
            demux_section_filter.mask[6] = 0xFF;
            demux_section_filter.mask[7] = 0xFF;
            MSB_BYTE=sub_table_filter_params_p->table_id_extension_2>>8;
            LSB_BYTE=sub_table_filter_params_p->table_id_extension_2 & 0x00FF;
            memcpy(&(demux_section_filter.value[6]),&MSB_BYTE,1);
            memcpy(&(demux_section_filter.value[7]),&LSB_BYTE,1);
            /* No break here */
        case EXTENSIONS_1:
            MSB_BYTE=sub_table_filter_params_p->table_id_extension_1>>8;
            LSB_BYTE=sub_table_filter_params_p->table_id_extension_1 & 0x00FF;
            memcpy(&(demux_section_filter.value[1]),&MSB_BYTE,1);
            memcpy(&(demux_section_filter.value[2]),&LSB_BYTE,1);
            demux_section_filter.mask[1] = 0xFF;
            demux_section_filter.mask[2] = 0xFF;
            /* No break here */
        case EXTENSIONS_NONE:
            demux_section_filter.value[0]  = sub_table_filter_params_p->table_id;
            demux_section_filter.mask[0] = 0xFF;
            break;
        default:
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG, "Invalid subtable mask");
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "Returning PARAMETER_ERROR");
            return PARAMETER_ERROR;
    }

    SHIM_DMX_SECT_FILTER_SEMPEND(filter,error);
    if (error != OS_NO_ERR) 
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,SHIM_LOG_FATAL, "Failed to acquire section filter sem error :0x%x",error);
        return SHIM_DMX_NOT_OK;
    } 
    do
    {
       /* We should configure the filter only when the filter is in the attached state*/
        if(filter->state != SHIM_DMX_FILTER_ATTACHED)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "The Section filter is in a wrong state, state = %d",
                          filter->state );
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK");
            status =  SHIM_DMX_NOT_OK;
            break;
        }
       
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "Setting a new filter for the section filter and moving it to stopped state");
        retval = DEMUX_SF_IOCTL(filter->fd, DEMUX_SECTIONFILTER_SET_FILTER, 
                   &demux_section_filter);
        if(retval == -1)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "IOCTL DEMUX_SECTIONFILTER_SET_FILTER failed err = %d", errno);
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK");
            status = SHIM_DMX_NOT_OK;
            break;
        }
       
        filter->state = SHIM_DMX_FILTER_STOPPED;

        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "Starting the filter");
        retval = DEMUX_SF_IOCTL(filter->fd, DEMUX_START,NULL);
        if(retval == -1)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "IOCTL DEMUX_START failed err = %d", errno);
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning NOT_OK");
            status = SHIM_DMX_NOT_OK;
            break;
        }
          
        filter->acquisition_mask  = acquisition_filter_params_p->acquisition_mask;
        filter->sub_table_id_mask = sub_table_filter_params_p->sub_table_id_mask;
        filter->version           = acquisition_filter_params_p->version_number;
        filter->table_id          = sub_table_filter_params_p->table_id;
        filter->event_qualifier   = event_qualifier;
        filter->request_tag       = request_tag;
        filter->isversion_applicable = IsVersionAvailable (sub_table_filter_params_p->table_id);


        /* BEGIN_IRIS_DATA_SEC_NEGATIVE_FILTER */
        /* PURPOSE: To support splice sw negative filter  */
#if defined (SHIM_DBG_SECT_FILTER_PARAMS) || defined (SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT) || defined(IRIS_DATA_SEC_NEGATIVE_FILTER)
        memset (&filter->value[0],0,DEMUX_SECTIONFILTER_LENGTH);
        memset (&filter->mask[0],0,DEMUX_SECTIONFILTER_LENGTH);
        memset (&filter->mode[0],0,DEMUX_SECTIONFILTER_LENGTH);
#endif
        /* END_IRIS_DATA_SEC_NEGATIVE_FILTER */

        /* Since, updating state variable adds the request to section poll, updating all other variables before */
        /* Refer CQ ULive00782733 RCA for Use case details */
        filter->state             = SHIM_DMX_FILTER_RUNNING;
    }while (FALSE);
    SHIM_DMX_SECT_FILTER_SEMPOST(filter);
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "returning OK");
    return status;
}

HDI_STATUS dmx_section_filter_set_xconnection(SHIM_DMX_SECTION_FILTER *filter, int xconnection)
{
   int retval=OK;
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_NTRY,"about to set xconnection");
   if(filter == NULL)
   {
      retval = NOT_OK;
   }
   else
   {
      filter->xconnection = xconnection;
   }
   DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_XIT, "returning %d", retval);
   return retval;
}

HDI_STATUS dmx_section_filter_close(SHIM_DMX_SECTION_FILTER *filter)
{
    int retval=OK;  
    unsigned char error;

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_NTRY,"about to close section filter");  
    if(filter)
    {
        SHIM_DMX_SECT_FILTER_SEMPEND(filter,error);
        if (error != OS_NO_ERR) 
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,SHIM_LOG_FATAL, "Failed to acquire section filter sem error :0x%x",error);
            return NOT_OK;
        } 
        if(filter->state != SHIM_DMX_FILTER_STOPPED)
        {
            retval = DEMUX_SF_IOCTL(filter->fd, DEMUX_STOP,NULL);
            if(retval < 0)
            {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "DEMUX_STOP FAILED with error %d",errno);
            retval = NOT_OK;
            }
            else
            {
            filter->state = SHIM_DMX_FILTER_STOPPED;
            retval = OK;
            }
        }
        SHIM_DMX_SECT_FILTER_SEMPOST(filter);
        if( OK == retval)
        {
            shim_dmx_write_section_fifo();
        }
        SHIM_DMX_SECT_FILTER_SEMPEND(filter,error);
        if (error != OS_NO_ERR) 
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,SHIM_LOG_FATAL, "Failed to acquire section filter sem error :0x%x",error);
            return NOT_OK;
        } 
        retval = DEMUX_SF_CLOSE(filter->fd);
        if(retval == -1)
        {
          DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "error no %d", errno);
        }

        DMX_SECTION_CLOSE_SECTION_FILTER(filter);
        filter->bank_id = SHIM_INVALID_SECTION_BANK_ID;

        /* BEGIN_IRIS_DATA_SEC_NEGATIVE_FILTER */
        /* PURPOSE: To support splice sw negative filter  */
#if defined (SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT) || defined(IRIS_DATA_SEC_NEGATIVE_FILTER)
        filter->filter_mode = SECTION_FILTER_MODE_NONE;
        memset (&filter->value[0],0,DEMUX_SECTIONFILTER_LENGTH);
        memset (&filter->mask[0],0,DEMUX_SECTIONFILTER_LENGTH);
        memset (&filter->mode[0],0,DEMUX_SECTIONFILTER_LENGTH);
#endif
        /* END_IRIS_DATA_SEC_NEGATIVE_FILTER */

        SHIM_DMX_SECT_FILTER_SEMPOST(filter);
    }
    else
    {
        retval = NOT_OK;
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_XIT, "returning %d", retval);
    return retval;
}

/* Assumption : This API is invoked with atleast 3 bytes of data so that the section length is known.
If the number of bytes read is less than the minimum of 6 bytes or section length then wait till the 
same minimum required is read  */

void HandleValidSection(SHIM_DMX_SECTION_FILTER *psection_filter)
{
    HDI_PL_SECTION_ACQUIRED_XT          section_acquired_pl;
    HDI_PL_SECTION_VERSION_UNCHANGED_XT section_version_same;
    HDI_PL_NO_SECTION_BUFFER_XT         no_section_buffer;
    UBYTE                               version_number=0xFF;
    UBYTE                               table_id;
    USHORT                              section_length = 0;
    UBYTE                               *buffer_data_p = NULL;
    TAG                                 buffer_id      = NULL;
    OS_STATUS                           os_err;

#ifdef SHIM_CONFIG_WRITE_EIT_SECTIONS_FOR_CANNING	
	FILE 								* fd_section;
	char								section_filename[64];
	USHORT								serv_id = 0;
	char extension[6] = ".txt";
#endif


    unsigned int read_bytes =0;


    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY, "Subtable mask : %d, Acquistion Mask : %d, Version : %d",
                                    psection_filter->sub_table_id_mask, psection_filter->acquisition_mask, psection_filter->version);

    /*

    
    table_id                           8   uimsbf        Byte 0
    
    section_syntax_indicator 1   bslbf
    reserved_future_use       1   bslbf
    reserved                         2   bslbf
    section_length                12 uimsbf         Byte 1,2

    service_id                       16 uimsbf         Byte 3, 4
    
    reserved                         2   bslbf 
    version_number              5   uimsbf
    current_next_indicator    1   bslbf            Byte 5
    */

    /* Extract the table id */
    table_id       = psection_filter->section_buffer[0];

    /*extract the section length*/
    section_length = ((psection_filter->section_buffer[1] & 0x0F) << 8) + psection_filter->section_buffer[2];
    section_length=section_length+SHIM_MIN_SECTION_HEADER_LENGTH;  /*include the header length*/

#if defined SHIM_SECTION_FILTER_DEBUG
    if (section_length > MAX_SECTION_LENGTH)
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"Incorrect section length %u for table id  0x%x. Maynot recover properly\n",section_length,table_id);
        /* assert (TRUE) */
    }
#endif

    /* Check if the complete section header with section length is available i.e 6 bytes of data is read */
    if (section_length >= SHIM_MINIMUM_SECTION_LENGTH && psection_filter->section_offset == SHIM_MINIMUM_SECTION_LENGTH)
    {
        psection_filter->section_offset = 0;
        if((psection_filter->acquisition_mask== ACQUIRE_SUB_TABLE)  ||
            (!psection_filter->isversion_applicable) ||
            (psection_filter->version!= (version_number = (psection_filter->section_buffer[5] & 0x3E)>>1) ) ||
            (psection_filter->acquisition_mask == ACQUIRE_SECTIONS))
        {

            if(COREGetSectionBuffer(section_length, &buffer_data_p, &buffer_id)==OK)
            {

                memcpy(buffer_data_p,psection_filter->section_buffer,SHIM_MINIMUM_SECTION_LENGTH);
                read_bytes = read(psection_filter->fd,(buffer_data_p+SHIM_MINIMUM_SECTION_LENGTH),section_length-SHIM_MINIMUM_SECTION_LENGTH);
                if(read_bytes != section_length-SHIM_MINIMUM_SECTION_LENGTH)
                {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"read bytes != section_length.. readbytes = %d",read_bytes);
                }

                /* BEGIN_IRIS_DATA_SEC_NEGATIVE_FILTER */
                /* PURPOSE: To support splice sw negative filter  */
#if defined (SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT) || defined(IRIS_DATA_SEC_NEGATIVE_FILTER)
               if(psection_filter->filter_mode == SECTION_FILTER_MODE_SOFTWARE )
               {
                   if(shim_dmx_do_software_negative_filtering(psection_filter,buffer_data_p,DEMUX_SECTIONFILTER_MODE_LENGTH,section_length) == 0){
                        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG,"Negative filters applied from software");
                        COREFreeSectionBuffer(buffer_id);
                        return;
                    }
               }
#endif /* SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT || IRIS_DATA_SEC_NEGATIVE_FILTER */
               /* END_IRIS_DATA_SEC_NEGATIVE_FILTER */

#ifdef SHIM_CONFIG_WRITE_EIT_SECTIONS_FOR_CANNING
					/*Write all EITSC, TDT , TOT sections in text files and store it . This is a one time activity 
						Keep appending sections as and when it comes. Continue writing untill all EIT is populated in Guide*/
					if((table_id >= TABLEID_EITSC_FIRST) && (table_id <= TABLEID_EITSC_LAST))
					{
						serv_id = ((buffer_data_p[3] ) << 8) + buffer_data_p[4] ;	
						snprintf( section_filename, sizeof( section_filename ), "%s%d%s%x%s","EIT_serv_",serv_id,"_TID_",table_id & 0x0F, extension );
						fd_section = fopen (section_filename, "a"); 						
						fwrite(buffer_data_p , section_length  , 1, fd_section );					
						fclose(fd_section); 	
					} 
					if(table_id == TABLEID_TDT)
					{
						fd_section = fopen ("TDT_Sections.txt", "a");
						fwrite(buffer_data_p , section_length,1  , fd_section );					
						fclose(fd_section);						
					}
					if(table_id == TABLEID_TOT)
					{
						fd_section = fopen ("TOT_Sections.txt", "a");
						fwrite(buffer_data_p , section_length ,1 , fd_section );					
						fclose(fd_section);						
					}							
#endif

                DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "SectionTask requested version=%d acquisition_mask=%d",
                    psection_filter->version,psection_filter->acquisition_mask);
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "SectionTask isversionapplicable : %d available version=%d",psection_filter->isversion_applicable,version_number);
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "section aquireded table_id=%x  length=%d  xonnection=%d",

                table_id,section_length,psection_filter->xconnection);
                section_acquired_pl.section_buffer_id = buffer_id;
                section_acquired_pl.xconnection = psection_filter->xconnection;
                section_acquired_pl.request_tag = psection_filter->request_tag;
                section_acquired_pl.event_qualifier = psection_filter->event_qualifier;
                if((os_err = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT, &section_acquired_pl, 
                                  sizeof(section_acquired_pl))) != OS_NO_ERR)
                {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Posting HDI_EV_SECTION_ACQUIRED_XT message to core failed error = %d", os_err);
                    COREFreeSectionBuffer(buffer_id);
                    OSTimeDly(2);
                }
                else 
                {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG, "Posting HDI_EV_SECTION_ACQUIRED_XT message successfull, Xcon : %lu  request tag : 0x%x",psection_filter->xconnection,psection_filter->request_tag);
                }
            }
            else
            {
                read_bytes = read(psection_filter->fd,section_discarded,section_length-SHIM_MINIMUM_SECTION_LENGTH);
                if(read_bytes != section_length-SHIM_MINIMUM_SECTION_LENGTH)
                {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "read bytes != section_length.. readbytes = %d", read_bytes);
                }
                no_section_buffer.event_qualifier=psection_filter->event_qualifier;
                no_section_buffer.request_tag=psection_filter->request_tag;
                no_section_buffer.xconnection=psection_filter->xconnection;
                os_err=OSQPostToCore(HDI_EV_NO_SECTION_BUFFER_XT, &no_section_buffer, sizeof(no_section_buffer));
                if(os_err!=OS_NO_ERR)
                {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Posting HDI_EV_NO_SECTION_BUFFER_XT failed!! Error=%d",os_err);
                    OSTimeDly(2);
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG, "Posting HDI_EV_NO_SECTION_BUFFER_XT message successfull, Xcon : %lu  request tag : 0x%x",psection_filter->xconnection,psection_filter->request_tag);
                }

            }

        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "SectionTask:: same version");
            read_bytes = read(psection_filter->fd,section_discarded,section_length-SHIM_MINIMUM_SECTION_LENGTH);
            if(read_bytes != section_length-SHIM_MINIMUM_SECTION_LENGTH)
            {
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "read bytes != section_length.. readbytes = %d", read_bytes);
            }
            section_version_same.xconnection = psection_filter->xconnection;
            section_version_same.request_tag = psection_filter->request_tag;
            section_version_same.event_qualifier = psection_filter->event_qualifier;
            os_err=OSQPostToCore(HDI_EV_SECTION_VERSION_UNCHANGED_XT, &section_version_same, sizeof(section_version_same));
            if(os_err!=OS_NO_ERR)
            {
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Posting HDI_EV_SECTION_VERSION_UNCHANGED_XT failed!!! Error=%d", os_err);
                OSTimeDly(2);
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG, "Posting HDI_EV_SECTION_VERSION_UNCHANGED_XT message successfull, Xcon : %lu  request tag : 0x%x",psection_filter->xconnection,psection_filter->request_tag);
            }
        }

    }
    else if (section_length < SHIM_MINIMUM_SECTION_LENGTH)
    {
        /* if the section length is less than 6 .... ie between 3 bytes to 5 bytes */

        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"Received section length %d for table id 0x%x, bytes read : %d\n",section_length,table_id, psection_filter->section_offset);
        /* if the read section data forms the complete section, then drop the section */
        if (section_length == psection_filter->section_offset)
        {
            psection_filter->section_offset = 0x0;
            return;
        }
        else if (section_length < psection_filter->section_offset)
        {
            /* if the read data (6 bytes) is having more than one complete section, 
              then copy the start of the next section to the front of the static section_buffer and update the section_offset */
            if ((section_length == SHIM_MIN_SECTION_HEADER_LENGTH) &&  
                (psection_filter->section_offset == SHIM_MINIMUM_SECTION_LENGTH) && 
                ((((psection_filter->section_buffer[section_length+1] & 0x0F) << 8) + psection_filter->section_buffer[section_length+2] ) == 0)
                )
            {
                /* if the read 6 bytes of data has 2 sections of 0 bytes section length then drop both the sections */
                psection_filter->section_offset = 0;
            }
            else
            {
                 /* If one complete section and another partial section is seen, then move the partial section to the front of section_buffer */
                memmove(psection_filter->section_buffer,psection_filter->section_buffer + section_length,psection_filter->section_offset-section_length);
                psection_filter->section_offset -= section_length; 
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"Moving section data, section length %d for table id 0x%x read bytes : %d\n",section_length,table_id,psection_filter->section_offset);
            }
                
        }
        else
        {
        /* The number of bytes read is less than the section length and the minimum header. this scenario is not according to the CDI spec
        and needs to be fixed in drivers */

            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"Complete section buffer is unavailable for SHIM, thereby drivers are overriding the CDI spec\n");
            return;
        }
    }
    else
    {
        /* The number of bytes read is less than the section length and the minimum header. this scenario is not according to the CDI spec
        and needs to be fixed in drivers. However SHIM is providing a workaround solution for the same */
        /* Its also possible to reach here if the number of bytes read is beyond SHIM_MINIMUM_SECTION_LENGTH  */

        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"Partial/Extra data received %u bytes for table id  0x%x. section length : %u\n",psection_filter->section_offset,table_id,section_length);
        return;
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "");
    return;
}
