/*
CQ=>ULive00678427 - STB crash on GUIDE navigation[Stress test] - v1.34 
CQ=>ULive00680531 - Audio is getting mute on Radio service after a playback - v1.35 
CQ=>ULive00752616 - Demux ICAM allocation not freed on failure of Demuxroute v1.42
CQ=>ULive00755827 - Section filter error handling at the demux unroute v1.42
CQ=>ULive00755827 - Section filter error handling at the demux unroute v1.43
CQ=> ULive00758382- DR_HDPVR_#67: Signal outage impacts HD recording, PB stuck v1.53
CQ=>ULive00775699 - Trickmodes does not function in Radio Service Playback content.-Clone of ULive00677921. v1.54
CQ=>ULive00776707 - CLONE of 776397: During 2 SR if the STB is rebooted, the AV is not available after resolving the live tuner conflict-v1.55
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00782570:No video observed while switching from playback to blocked radio service and then back to playback service v1.75
CQ=>ULive00854091 - [Customer] No Audio is heard for few BAT radio services like Number one, Show Radya, Radyo 5. v1.75
CQ=>ULive00863872- (clone of ULive00859158)STB crashed on running the stress scenario on the channel zap v.175
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89
CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95
CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10
CQ=>ULive00998993 - NonTS playback not working v2.34
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (debug prints added)
CQ=>ULive01492515 - Box crashes on 2-SR in specific scenario on Memory FE boxes - CI_293
CQ=>ULive01487465 - removing klocwork warnings CI_300
CQ=>ULive01491540 - issue 19 changes on demux PES injection for nonTS phase-2 CI_377
CQ=> ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387
CQ=>ULive01925091 - Live streaming MS interface updates CI_454
CQ=>ULive02084122 - Fixing the issues found for  tuner and demux caps refactoring CI_469
CQ=>ULive02331417 - Logical device number updation for nSR changes for USB Tuner CI_528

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
#include "xtvtypes.h"
#include "hditype.h"
#include "ucos.h"
#include "demuxcommon.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "shim_dmx_priv.h"
#include "shim_ip.h"
#include "shim_fe_inc.h"
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
#include "shim_terrestrial_fe_inc.h"
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern TYPE_MAP typeMap[ ];
#else
extern SHIM_RF_FRONTEND gTunerInfo[];
#endif

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
#endif /* IP_FRONTEND_SUPPORTED, SHIM_MEMORY_FRONDEND_SUPPORTED*/

#if defined(TERRESTRIAL_FRONTEND_SUPPORTED) 
extern SHIM_TERRESTRIAL_FE_STATUS gTERRFE[];
#endif

extern DEVICE_NO SHIM_GetTypeMapIndex ( PRODUCER_DEV_TYPE prod_type,int prod_device );
extern HDI_STATUS HDI2MSStopItem(XCONNECTION xconnection);

extern HDI_STATUS SHIM_ResetICAMdeviceUserInfo( SHIM_DMX_TSCHANNEL *tschannel, int dmx_group_no );
#ifdef PVR_SUPPORTED
extern HDI_STATUS shim_remux_release(int tschannel_no, int dmx_group_no );
#endif /* PVR_SUPPORTED */

extern XCONNECTION SHIM_GetDummyXconnetion ( PRODUCER_DEV_TYPE devtype,
                                               DEVICE_NO prod_device,
                                               XCONNECTION xconnection );
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern int SHIM_GetRfDeviceNum(DEVICE_NO dev_no,RF_FRONT_ENDS fe_type);                                               
#endif

SHIM_DMX_STATUS dmx_tschannel_open_attach(int           dmx_group_no, 
                                          int           tschannel_no,
                                          XCONNECTION   xconn,
                                          uint32_t    tsMode, /* TS or PES */
                                          DeviceName    *source){
    SHIM_DMX_TSCHANNEL              *tschannel   = NULL;
    OS_EVENT                        *race_sem    = NULL;
    UBYTE                           os_err       = -1;
    char                            ts_path[NDS_MAX_DEV_LENGTH];
    uint32_t                        ts_mode     = tsMode; //DEMUX_TS_MODE_MPEG;
    int                             retval      = 0;
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
  PRODUCER_DEV_TYPE  prod_dev_type;
  PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
	 
    
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "DEVICE_CHAIN dmx_group_no = %d, tschannel_no = %d",
                        dmx_group_no, tschannel_no);
    VALIDATE_DMX_GROUP(dmx_group_no);
    VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);
    if(!shim_vdmx[dmx_group_no].ts_channel){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel structure is empty, check whether initialization failed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
    if(!tschannel){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel memory doesnt exist, check for errors in HDIDemuxInit");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }
    
    /* The parameters passed are correct, proceeding to the actual part */
    race_sem = shim_vdmx[dmx_group_no].ts_sem;
    OSSemPend(race_sem,
               0, &os_err);
    if(os_err != OS_NO_ERR){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    sprintf(ts_path, "%s%d%s%d", DEMUX_DEVICE_NAME, dmx_group_no,
                                 TS_CHANNEL,        tschannel_no);

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "DEVICE_CHAIN Opening the TS channel device at %s", ts_path);
	
    tschannel->fd  = DEMUX_TSCHANNEL_OPEN(ts_path, O_RDWR);
    if (  tschannel->fd < 0  )	 
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "IOCTL DMX_OPEN failed err = %d", errno);
        OSSemPost(race_sem);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");    
        return SHIM_DMX_NOT_OK;      
    }
    tschannel->tschannel_phys_id = tschannel_no;
    
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "Configuring the ts channel with mode %d", ts_mode);
    retval = DEMUX_TSCHANNEL_IOCTL(tschannel->fd, DEMUX_SET_TS_MODE, &ts_mode);
    if(retval == -1)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "IOCTL DEMUX_SET_TS_MODE failed err = %d", errno);
        retval = DEMUX_TSCHANNEL_CLOSE(tschannel->fd);	  
        if(retval == -1)
        {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_TSCHANNEL_CLOSE failed error no %d", errno);
        }
		  
        OSSemPost(race_sem);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
      
	  retval =  COREGetProducerDevInfo(
	   					xconn, 
	   					&prod_dev_type, 
	   					&prod_sub_type);

	     if (OK != retval )
	     {  
		   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR," COREGetProducerDevInfo failed xconnection %d",xconn);	  
	     }
#endif/*SHIM_IP_HTTP_NONTS_PLAYBACK*/	

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
	if (prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
        && prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
		&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
	 {
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "DEVICE_CHAIN Attaching the ts channel to %s", source->name);
    retval = DEMUX_TSCHANNEL_IOCTL(tschannel->fd, DEMUX_ATTACH_SOURCE, source);
    if(retval == -1){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "IOCTL DEMUX_ATTACH_SOURCE failed err = %d", errno);
        retval = DEMUX_TSCHANNEL_CLOSE(tschannel->fd);	 		  
        if(retval == -1)
        {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_TSCHANNEL_CLOSE failed error no %d", errno);
        }		  
        OSSemPost(race_sem);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }    
	}
/*Moved to Demuxroute beginning*/
/*    tschannel->xconn = xconn; */
    tschannel->ts_mode = ts_mode;
    tschannel->isRouted = TRUE;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning OK");
    OSSemPost(race_sem);
    return SHIM_DMX_OK;
}

SHIM_DMX_STATUS dmx_tschannel_close(  int virtual_dmx_no,XCONNECTION xconn){
    int                             dmx_group_no=0; 
    int                             tschannel_no=0;
    SHIM_DMX_TSCHANNEL  *tschannel   = NULL;
    UBYTE                         os_err       = -1;
    int                              retval;
    uint8_t                       tpidfilter_id = 0;
    int device_num;
    DEVICE_NO  device_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
	 
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "DEVICE_CHAIN virtual_demux_no= %d", virtual_dmx_no);


    
    VALIDATE_DMX_TSCHANNEL_NO(virtual_dmx_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(virtual_dmx_no, tschannel_no, dmx_group_no);

    VALIDATE_DMX_GROUP(dmx_group_no);
    VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);
    if(!shim_vdmx[dmx_group_no].ts_channel){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel structure is empty, check whether initialization failed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    if(!shim_vdmx[dmx_group_no].ts_channel){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "Returning PARAMETER_ERROR");
        return SHIM_DMX_NOT_OK;
    }
    /* The parameters passed are correct, proceeding to the actual part */

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem,
               0, &os_err);

    if(os_err != OS_NO_ERR){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }
	 
   tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
    if(!tschannel || !tschannel->isRouted){        
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel is not routed, check whether HDIDemuxRouteXt passed");

        os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        if(os_err != OS_NO_ERR)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");		
        }            

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }


    retval = COREResolveXconnectionXt(xconn, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u\n", retval);                     
        retval = NOT_OK;
    } 				

      device_num = SHIM_GetTypeMapIndex(tschannel  ->prod_type, tschannel  ->prod_device);

      if ( -1 != device_num )
      {
         BOOLEAN bStopPump = FALSE;
         
         /*As of now there is no sub type available from CORE to handle this so using the pluggable to different usb tuner*/  
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
         if (  typeMap[device_num].bIsPluggable )     
#else
        if(gTunerInfo[device_num].isPluggable)
#endif
         {         
            XCONNECTION xconnection;
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            switch (typeMap[device_num].active_frontend_type)
#else
             switch (gTunerInfo[device_num].active_fe_type)
#endif
            {
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
               case SHIM_TERRESTRIAL_FE:
               {
                     if (gTERRFE[tschannel->prod_device].num_shares <= 1 )
                     {
                        bStopPump = TRUE;
                     }
                     else
                     {
                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_WARN,"Plugagble Front end is shared with other xconn so cannot stop MS pump");                                          
                     }
               }
                  break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
                default:
                {
                     DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"FrontEnd type not supported for pluggable tuner");                  
                }
            }
               
            if ( TRUE == bStopPump )
            {
                if ( SHIM_NULL_XCONNECTION_VALUE == xconn )  
                {
                  /*For non demux sharing acse use the xconn from the tschannel directly*/
                  xconn = tschannel ->xconn;
                }
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
		  device_no=SHIM_GetRfDeviceNum(device_num,TERRESTRIAL);
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/				
                /*siva: may need to revisit for Demux sharing when done for DTT*/    
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
              xconnection =  SHIM_GetDummyXconnetion(tschannel  ->prod_type, tschannel ->prod_device, xconn);
#else
            xconnection =  SHIM_GetDummyXconnetion(tschannel  ->prod_type, device_no, xconn);
#endif              
              retval = HDI2MSStopItem(xconnection);

              if ( OK != retval )
              {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"HDI2MSStopItem faield");                  
              }
            } 
         }
      }

      /*MS may have closed the chunkinput device by this time*/
    if ( -1 != tschannel->chunk_input_hw_id )  
    {

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"Resetting the chunk_input_hw_id and Isused status ");      

        shim_vdmx[dmx_group_no].chunk_input_device[tschannel->chunk_input_hw_id].Isused = FALSE;
        tschannel->chunk_input_hw_id = -1;
    } 

     retval = SHIM_ResetICAMdeviceUserInfo( tschannel, dmx_group_no );
     if ( OK != retval )		
     {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"SHIM_ResetICAMdeviceUserInfo failed tschannel:0x%x  dmx group no:%d",tschannel,dmx_group_no);		  
     }

#ifdef PVR_SUPPORTED	
    if (x_cons_type == CDT_FILE
        || x_cons_type == CDT_DRM_TO_NETWORK)
    {   
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "RECORDING: Resetting record device userinfo for virtual dmxNo[%d] dmx_groupno[%d] cons_type[%d] prod_type[%d]\n", 
                virtual_dmx_no,dmx_group_no,x_cons_type,x_prod_type);
        
        retval = shim_remux_release(tschannel_no, dmx_group_no);
        
        if ( OK != retval)		
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"RECORDING: shim_reset_record_device_userinfo failed tschannel:0x%x  dmx group no:%d",
                tschannel,dmx_group_no);          
        }
    }
    else
    {
        if ((x_prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			||(x_prod_type == PDT_MEMORYFRONTEND ) 
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
        )
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "PLAYBACK: Resetting record device userinfo for virtual dmxNo[%d] dmx_groupno[%d] cons_type[%d] prod_type[%d]\n", 
                virtual_dmx_no,dmx_group_no,x_cons_type,x_prod_type);
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "Resetting record device userinfo for virtual dmxNo[%d] dmx_groupno[%d] cons_type[%d] prod_type[%d]\n", 
                virtual_dmx_no,dmx_group_no,x_cons_type,x_prod_type);                
        }
    }
#endif /* PVR_SUPPORTED */

    if(tschannel->tpid_list_sect){
        SHIM_DMX_TPID_FILTER_LIST *list = tschannel->tpid_list_sect;
        SHIM_DMX_SECTION_FILTER_LIST *sect_list;

        /* Close the tpid list*/

        while(list)
        {
            tpidfilter_id = list->_tpid_id;
            sect_list =  (shim_vdmx[dmx_group_no].tpid_data + tpidfilter_id)->sect_filter;

            if(sect_list)
            {
            /* Close the section list */
                while(sect_list)
                {
                    int tag = 0;
                    tag = list->_tpid_id | sect_list->list_id<<8;
                    dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_SECTION_FILTER, SHIM_DMX_FILTER_CONSUMER_MW_CORE, tag);

                    sect_list = (shim_vdmx[dmx_group_no].tpid_data + tpidfilter_id)->sect_filter;
                }
                list=tschannel->tpid_list_sect;
            }
            else
            {
                /* Yet to find the root cause for sect_list as NULL [CSCve64258] */
                /*Below code is for the cases where tplist is present and section list is not present, by moving tplist to next will avoid the infinite loop*/
                list=tschannel->tpid_list_sect->next;
            }
        }
        if(tschannel->tpid_list_sect)
        {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "TS channel close went WRONG for section filters.. FIX IT");
        }
    }

    OSSemPend(tschannel->es_sem, 0, &os_err); 
    if(tschannel->tpid_list_es_clock){
        SHIM_DMX_TPID_FILTER_LIST *list = tschannel->tpid_list_es_clock;
        SHIM_DMX_TPID_FILTER *tpidfilter;
       
        while(list){
            tpidfilter = shim_vdmx[dmx_group_no].tpid_data + list->_tpid_id;
            retval = dmx_tschannel_remove_tpid(tschannel, list->_tpid_id, SHIM_DMX_FILTER_TYPE_ES_FILTER | SHIM_DMX_FILTER_TYPE_CLOCK_FILTER);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tschannel_remove_tpid FAILED");
            }
            retval = dmx_tpid_close(tpidfilter);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tpid_close FAILED");
            }
            list = tschannel->tpid_list_es_clock;
        }
        if(tschannel->tpid_list_es_clock)
        {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "TS channel close went WRONG for es/clock filters.. FIX IT");
        }
    }

#ifdef DEMUX_PES_INJECTION_SUPPORT
    if(tschannel->es_list){
        SHIM_DMX_ES_FILTER_LIST *list = tschannel->es_list;
        SHIM_DMX_ESFILTER *esFilter;
       
        while(list){
            esFilter = shim_vdmx[dmx_group_no].es_filter_data + list->esFilterId;
            retval = dmx_tschannel_remove_esFilter(tschannel, list->esFilterId );
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tschannel_remove_esFilter FAILED");
            }
            retval = dmx_es_filter_close(esFilter, esFilter->consumer_type);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_es_filter_close FAILED");
            }
            list = tschannel->es_list;
        }
        if(tschannel->es_list)
        {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "TS channel close went WRONG for es filters.. FIX IT");
        }
    }
#endif /* DEMUX_PES_INJECTION_SUPPORT */

    OSSemPost(tschannel->es_sem);
    
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "Closing the TS channel device fd:%d",tschannel->fd);
    retval = DEMUX_TSCHANNEL_CLOSE(tschannel->fd);  
    /*xconnection of the tschannel is resetted*/
    tschannel ->xconn = 0;
    tschannel->isRouted = FALSE;	 
    if(retval == -1)
    {
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_TSCHANNEL_CLOSE failed error no %d", errno);
    }	 

   os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
   if(os_err != OS_NO_ERR)
   {
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");		
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT OK");		
      return SHIM_DMX_NOT_OK;
   }    	
	
    
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning OK");
    return SHIM_DMX_OK;
}

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
SHIM_DMX_STATUS dmx_tschannel_close_reserved_for_live_swtsp(  int virtual_dmx_no,XCONNECTION xconn)
{
    int                             dmx_group_no=0;
    int                             tschannel_no=0;
    SHIM_DMX_TSCHANNEL  *tschannel   = NULL;
    UBYTE                         os_err       = -1;
    int                              retval;
    uint8_t                       tpidfilter_id = 0;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "DEVICE_CHAIN virtual_demux_no= %d", virtual_dmx_no);

    VALIDATE_DMX_TSCHANNEL_NO(virtual_dmx_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(virtual_dmx_no, tschannel_no, dmx_group_no);

    VALIDATE_DMX_GROUP(dmx_group_no);
    VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);
    if(!shim_vdmx[dmx_group_no].ts_channel){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel structure is empty, check whether initialization failed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    if(!shim_vdmx[dmx_group_no].ts_channel){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "Returning PARAMETER_ERROR");
        return SHIM_DMX_NOT_OK;
    }
    /* The parameters passed are correct, proceeding to the actual part */

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem,
               0, &os_err);

    if(os_err != OS_NO_ERR){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }


   tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
    if(!tschannel || !tschannel->isRouted){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel is not routed, check whether HDIDemuxRouteXt passed");

        os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        if(os_err != OS_NO_ERR)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");
        }

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    if (-1 != tschannel->chunk_input_hw_id)
    {
        shim_vdmx[dmx_group_no].chunk_input_device[tschannel->chunk_input_hw_id].Isused = FALSE;
        tschannel->chunk_input_hw_id = -1;

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "Resetting the chunk_input_hw_id and Isused status");
    }

    if(tschannel->tpid_list_sect){
        SHIM_DMX_TPID_FILTER_LIST *list = tschannel->tpid_list_sect;
        SHIM_DMX_SECTION_FILTER_LIST *sect_list;

        /* Close the tpid list*/

        while(list)
        {
            tpidfilter_id = list->_tpid_id;
            sect_list =  (shim_vdmx[dmx_group_no].tpid_data + tpidfilter_id)->sect_filter;

            if(sect_list)
            {
            /* Close the section list */
                while(sect_list)
                {
                    int tag = 0;
                    tag = list->_tpid_id | sect_list->list_id<<8;
                    dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_SECTION_FILTER, SHIM_DMX_FILTER_CONSUMER_MW_CORE, tag);

                    sect_list = (shim_vdmx[dmx_group_no].tpid_data + tpidfilter_id)->sect_filter;
                }
                list=tschannel->tpid_list_sect;
            }
            else
            {
                /* Yet to find the root cause for sect_list as NULL [CSCve64258] */
                /*Below code is for the cases where tplist is present and section list is not present, by moving tplist to next will avoid the infinite loop*/
                list=tschannel->tpid_list_sect->next;
            }
        }
        if(tschannel->tpid_list_sect)
        {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "TS channel close went WRONG for section filters.. FIX IT");
        }
    }

    OSSemPend(tschannel->es_sem, 0, &os_err);
    if(tschannel->tpid_list_es_clock){
        SHIM_DMX_TPID_FILTER_LIST *list = tschannel->tpid_list_es_clock;
        SHIM_DMX_TPID_FILTER *tpidfilter;

        while(list){
            tpidfilter = shim_vdmx[dmx_group_no].tpid_data + list->_tpid_id;
            retval = dmx_tschannel_remove_tpid(tschannel, list->_tpid_id, SHIM_DMX_FILTER_TYPE_ES_FILTER | SHIM_DMX_FILTER_TYPE_CLOCK_FILTER);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tschannel_remove_tpid FAILED");
            }
            retval = dmx_tpid_close(tpidfilter);
            if(retval != OK)
            {
               DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tpid_close FAILED");
            }
            list = tschannel->tpid_list_es_clock;
        }
        if(tschannel->tpid_list_es_clock)
        {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "TS channel close went WRONG for es/clock filters.. FIX IT");
        }
    }

    OSSemPost(tschannel->es_sem);

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "Closing the TS channel device fd:%d",tschannel->fd);
    retval = DEMUX_TSCHANNEL_CLOSE(tschannel->fd);

    /*xconnection of the tschannel is resetted*/
    tschannel ->xconn = 0;
    tschannel->isRouted = FALSE;
    tschannel->fd = -1;

    if(retval == -1)
    {
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_TSCHANNEL_CLOSE failed error no %d", errno);
    }

   os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
   if(os_err != OS_NO_ERR)
   {
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT OK");
      return SHIM_DMX_NOT_OK;
   }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning OK");
    return SHIM_DMX_OK;
}
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

HDI_STATUS dmx_tschannel_find_tpid(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_TYPE filter_type, int pid, SHIM_DMX_TPID_FILTER **tpidfilter)
{
   SHIM_DMX_TPID_FILTER_LIST *filter_list=NULL, *search_list=NULL;
   
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, " pid %d, filter_type= %d",pid, filter_type);
   
   switch(filter_type)
   {
      case SHIM_DMX_FILTER_TYPE_SECTION_FILTER:
            search_list=tschannel->tpid_list_sect;
            break;
      case SHIM_DMX_FILTER_TYPE_ES_FILTER:
      case SHIM_DMX_FILTER_TYPE_CLOCK_FILTER:
            search_list=tschannel->tpid_list_es_clock;
            break;
      default: 
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"filter type %d is INVALID", filter_type);
   }
   
   DMX_TPID_FIND_TPID_FILTER(search_list, pid, filter_list);
   if(filter_list == NULL)
   {
      *tpidfilter=NULL;
   }
   else
   {
      *tpidfilter+=filter_list->_tpid_id;
   }
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"returning OK");
   return OK;
}

 HDI_STATUS dmx_tschannel_add_tpid_to_list(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_TYPE filter_type, uint8_t tpid_id, int tpid_pid, SHIM_DMX_FILTER_STATE tpid_state)
{
   SHIM_DMX_TPID_FILTER_LIST *new_node, *last_node, **list_head=NULL;  
   
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY,"filter_type %d, pid value %d", filter_type, tpid_pid);
   switch(filter_type)
   {
      case SHIM_DMX_FILTER_TYPE_SECTION_FILTER:
            list_head = &tschannel->tpid_list_sect;
            break;
      case SHIM_DMX_FILTER_TYPE_ES_FILTER: 
      case SHIM_DMX_FILTER_TYPE_CLOCK_FILTER:
            list_head = &tschannel->tpid_list_es_clock;
            break;
      default: 
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"filter type %d is INVALID", filter_type);
         return NOT_OK;
   }
   new_node=DMX_CALLOC(1, sizeof(SHIM_DMX_TPID_FILTER_LIST));
   new_node->next=new_node->prev=NULL;
   new_node->state = tpid_state;
   new_node->_pid = tpid_pid;
   new_node->_tpid_id = tpid_id;
   
   if(*list_head == NULL)
   {
      *list_head = new_node;
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"This is the fist node in the list");
   }
   else
   {
        for(last_node=*list_head; last_node->next != NULL; last_node = last_node->next);

        new_node->prev=last_node;
        last_node->next=new_node;
   }
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"returning OK");
   return OK; 
}

HDI_STATUS dmx_tschannel_get_instance(int dmx_group_no, int tschannel_no, SHIM_DMX_TSCHANNEL  **tschannel)
{
   int retval=OK;
     DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "demux group no = %d   tschannel_no = %d",dmx_group_no,tschannel_no);
     
    *tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
    
    if(!(*tschannel)->isRouted){
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not routed for %d tschannel", dmx_group_no, tschannel_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "Returning NO_XCONNECTION");        
        retval=NO_XCONNECTION;
    }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"returning retval %d",retval);
    return retval;
}

HDI_STATUS dmx_tschannel_get_xconn(SHIM_DMX_TSCHANNEL *tschannel, int *xconn)
{
   int retval = OK;

   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "tschannel->xconn          = %d",tschannel->xconn);
   if(tschannel)
   {
      *xconn = tschannel->xconn;
   }
   else
   {
      retval=NOT_OK;
   }
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"returning retval %d",retval);
   return retval;
}
HDI_STATUS dmx_tschannel_get_ts_mode(SHIM_DMX_TSCHANNEL *tschannel, int *ts_mode)
{
   int retval = OK;

   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "tschannel->ts_mode          = %d",tschannel->ts_mode);
   if(tschannel)
   {
      *ts_mode = tschannel->ts_mode;
   }
   else
   {
      retval=NOT_OK;
   }
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"returning retval %d",retval);
   return retval;
}


HDI_STATUS  dmx_tschannel_get_sem(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_TYPE filter_type, OS_EVENT **filter_sem)
{
   int retval=OK;
   if(tschannel)
   {
      switch(filter_type)
      {
         case SHIM_DMX_FILTER_TYPE_SECTION_FILTER:
               *filter_sem=tschannel->sect_sem;
               break;
         case SHIM_DMX_FILTER_TYPE_ES_FILTER:
         case SHIM_DMX_FILTER_TYPE_CLOCK_FILTER:
               *filter_sem=tschannel->es_sem;
               break;
         default: 
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"filter type %d is INVALID", filter_type);
      }
   }
   else
   {
      retval=NOT_OK;
   }
   return retval;
}

HDI_STATUS  dmx_tschannel_remove_tpid(SHIM_DMX_TSCHANNEL *tschannel, uint8_t tpid_id, int filter_type)
{
   SHIM_DMX_TPID_FILTER_LIST  *tpid_list=NULL, **list_head=NULL;
   int retval = OK;
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY," filter_type %d tpid_id %d",filter_type,tpid_id);
   
   switch(filter_type)
   {
      case SHIM_DMX_FILTER_TYPE_SECTION_FILTER:
                  list_head = &tschannel->tpid_list_sect;
                  break;
      case SHIM_DMX_FILTER_TYPE_ES_FILTER:
      case SHIM_DMX_FILTER_TYPE_CLOCK_FILTER:
      case SHIM_DMX_FILTER_TYPE_CLOCK_FILTER | SHIM_DMX_FILTER_TYPE_ES_FILTER:
                  list_head = &tschannel->tpid_list_es_clock;
                  break;
      default: 
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"filter type %d is INVALID", filter_type);
         return NOT_OK;
    }
     
   DMX_TPID_FIND_TPID_FILTER(*list_head, tpid_id, tpid_list);

   if(tpid_list)
   {
      if(tpid_list->prev == NULL)
      {
         if(tpid_list->next == NULL)
         {
            *list_head = NULL;
         }
         else
         {
           *list_head = tpid_list->next;
           (*list_head)->prev = NULL;
         }
      }
      else
      {
         if(tpid_list->next == NULL)
         {
            tpid_list->prev->next=NULL;
         }
         else
         {
            tpid_list->prev->next = tpid_list->next;
            tpid_list->next->prev = tpid_list->prev;
         }
      }
      free(tpid_list);
   }
   else
   {
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,"ERROR.. returning not ok");
       retval = NOT_OK;
   }
 
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
   return retval;
}

#ifdef DEMUX_PES_INJECTION_SUPPORT
HDI_STATUS dmx_tschannel_add_esFilter(SHIM_DMX_TSCHANNEL *tschannel, uint8_t esFilterId, USHORT streamId)
{
   SHIM_DMX_ES_FILTER_LIST *new_node, *last_node, **list_head=NULL;  
   
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY,"esFilterId:%d",esFilterId);
   list_head = &tschannel->es_list;
   new_node=DMX_CALLOC(1, sizeof(SHIM_DMX_ES_FILTER_LIST));
   new_node->next=new_node->prev=NULL;
   new_node->esFilterId = esFilterId;
   new_node->streamId = streamId;
   
   if(*list_head == NULL)
   {
      *list_head = new_node;
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"This is the fist node in the list");
   }
   else
   {
        for(last_node=*list_head; last_node->next != NULL; last_node = last_node->next);

        new_node->prev=last_node;
        last_node->next=new_node;
   }
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"returning OK");
   return OK; 
}

HDI_STATUS dmx_tschannel_remove_esFilter(SHIM_DMX_TSCHANNEL *tschannel, uint8_t esFilterId)
{
   SHIM_DMX_ES_FILTER_LIST  *esFilter_list=NULL, **list_head=NULL;
   int retval = OK;
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY,"esFilterId %d",esFilterId);
   
   list_head = &tschannel->es_list;
     
   DMX_ESF_FIND_ES_FILTER(*list_head, esFilterId, esFilter_list);

   if(esFilter_list)
   {
      if(esFilter_list->prev == NULL)
      {
         if(esFilter_list->next == NULL)
         {
            *list_head = NULL;
         }
         else
         {
           *list_head = esFilter_list->next;
           (*list_head)->prev = NULL;
         }
      }
      else
      {
         if(esFilter_list->next == NULL)
         {
            esFilter_list->prev->next=NULL;
         }
         else
         {
            esFilter_list->prev->next = esFilter_list->next;
            esFilter_list->next->prev = esFilter_list->prev;
         }
      }
      free(esFilter_list);
   }
   else
   {
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,"ERROR.. returning not ok");
       retval = NOT_OK;
   }
 
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
   return retval;
}

HDI_STATUS dmx_tschannel_find_esFilter(SHIM_DMX_TSCHANNEL *tschannel, USHORT streamId, SHIM_DMX_ESFILTER **esFilter)
{
   SHIM_DMX_ES_FILTER_LIST *filter_list=NULL, *search_list=NULL;
   
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, " streamId %d, ",streamId);
   
   search_list=tschannel->es_list;   
   DMX_ESF_FIND_ES_FILTER(search_list, streamId, filter_list);
   if(filter_list == NULL)
   {
      *esFilter=NULL;
   }
   else
   {
      *esFilter+=filter_list->esFilterId;
   }
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"returning OK");
   return OK;
}
#endif /* DEMUX_PES_INJECTION_SUPPORT */


HDI_STATUS dmx_tschannel_get_tpid_of_consumer_filter(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type, int pes_data_filter_id, SHIM_DMX_TPID_FILTER **tpidfilter)
{
  SHIM_DMX_TPID_FILTER_LIST *tpid_list;
  int retval=OK;
  int found = 0;
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY," SHIM_DMX_FILTER_CONSUMER_TYPE=%d,pes_data_filter_id=%d",filter_cons_type,pes_data_filter_id);
  
  for(tpid_list=tschannel->tpid_list_es_clock; tpid_list != NULL; tpid_list=tpid_list->next)
  {
       retval = dmx_tpid_match_consumer_filter(*tpidfilter+tpid_list->_tpid_id, filter_cons_type, pes_data_filter_id, &found);
       if(retval != OK)
       {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tpid_match_consumer_filter() FAILED");
       }
       if(found)
       {
         *tpidfilter = *tpidfilter+tpid_list->_tpid_id;
         break;
       }
  }
  if(tpid_list == NULL)
  {
      *tpidfilter = NULL;
  }
  DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
  return retval;
}
HDI_STATUS dmx_tschannel_set_cons_type_cons_no(SHIM_DMX_TSCHANNEL *tschannel, CONSUMER_DEV_TYPE cons_type, int cons_dev_no)
{
   int retval=OK;
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY," SHIM_DMX_FILTER_CONSUMER_TYPE=%d,cons_dev_no=%d",cons_type,cons_dev_no);

   if(!tschannel)
   {
      retval = NOT_OK;
   }
   else
   {  
      tschannel->cons_type = cons_type;
      tschannel->cons_device = cons_dev_no;     
   }
     DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
   return retval;
}

HDI_STATUS dmx_tschannel_get_cons_type_cons_no(SHIM_DMX_TSCHANNEL *tschannel, CONSUMER_DEV_TYPE *cons_type, int *cons_dev_no)
{
   int retval=OK;
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY," ");
   if(!tschannel)
   {
      retval = NOT_OK;
   }
   else
   {
      if(cons_type)
      {
         *cons_type = tschannel->cons_type;
      }
      if(cons_dev_no)
      {
         *cons_dev_no = tschannel->cons_device;
      }
   }

    if((cons_dev_no) && (cons_type))
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "*cons_type: %d, *cons_dev_no: %d, returning %d", *cons_type, *cons_dev_no, retval);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
    }

   return retval;
}

HDI_STATUS dmx_tschannel_set_prod_type_prod_no(SHIM_DMX_TSCHANNEL *tschannel, PRODUCER_DEV_TYPE prod_type, int prod_dev_no)
{
   int retval=OK;
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY," SHIM_DMX_FILTER_CONSUMER_TYPE=%d prod_dev_no=%d ",prod_type,prod_dev_no);

   if(!tschannel)
   {
      retval = NOT_OK;
   }
   else
   {
     tschannel->prod_type = prod_type;
     tschannel->prod_device = prod_dev_no;    
   }
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
   return retval;
}

 HDI_STATUS dmx_tschannel_get_prod_type_prod_no(SHIM_DMX_TSCHANNEL *tschannel, PRODUCER_DEV_TYPE *prod_type, int *prod_dev_no)
{
   int retval=OK;
 DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY,"");
   if(!tschannel)
   {
      retval = NOT_OK;
   }
   else
   {
      if(prod_type)
      {
         *prod_type = tschannel->prod_type;
      }
      if(prod_dev_no)
      {
         *prod_dev_no = tschannel->prod_device;
      }
   }

    if((prod_type) && (prod_dev_no))
    {
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "*prod_type: %d, *prod_dev_no: %d, returning %d", *prod_type, *prod_dev_no, retval);
    }
    else
    {
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
    }

   return retval;
}
HDI_STATUS dmx_tschannel_set_icam_group_id(SHIM_DMX_TSCHANNEL *tschannel, int icam_group_id)
{
   int retval=OK;
   
 DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY,"icam_group_id=%d",icam_group_id);
   if(tschannel)
   {
     tschannel->icam_device_group_id = icam_group_id;
                }
   else
   {
      retval = NOT_OK;
   }
DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
   return retval;
}
HDI_STATUS dmx_tschannel_check_capability(SHIM_DMX_TSCHANNEL *tschannel, unsigned int capability)
{
   int retval=OK;
 DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY,"capability=%d",capability);

   if(tschannel)
   {

     if(!(tschannel->hdi_caps_mask & capability))
     {
         retval =  HARDWARE_RESTRICTION;
     }
   }
   else
   {
      retval = NOT_OK;
   }
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);

   return retval;
}
HDI_STATUS dmx_tschannel_check_filters_availability(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_TYPE filter_type, int *status)
{
   int retval=OK;
 DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY,"SHIM_DMX_FILTER_TYPE=%d",filter_type);

   if(tschannel)
   {

     switch(filter_type)
     {
        case SHIM_DMX_FILTER_TYPE_SECTION_FILTER:
         if(tschannel->tpid_list_sect == NULL)
         {
            *status = 0;
         }
         else
         {
            *status = 1;
         }
         break;
         case SHIM_DMX_FILTER_TYPE_ES_FILTER:
         case SHIM_DMX_FILTER_TYPE_CLOCK_FILTER:
         if(tschannel->tpid_list_es_clock == NULL)
         {
           *status = 0;
         }
         else
         {
           *status = 1;
         }
         break;
         default:
         break;
     }
   }
   else
   {
      retval = NOT_OK;
   }
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
   return retval;
}

/******************************************************************************
 * Function:      dmx_tschannel_find_consumer_type()
 * Inputs:        tschannel	        :	Pointer to the tschannel
 *                filter_cons_type	:	Filter consumer type
 *                tpidfilter		:	pointer to tpidfilter 
 *                found             :   identifies whether clock filter or a desired filter 
 *                                      consumer type is already available in the tschannel
 * Outputs:        found 
 * Returns:       HDI_STATUS
 * Description:   This function finds whether clock filter or a desired filter 
                  consumer type is already available in the tschannel
 ******************************************************************************/
HDI_STATUS dmx_tschannel_find_consumer_type(SHIM_DMX_TSCHANNEL *tschannel,
                                                    SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type,
                                                    SHIM_DMX_TPID_FILTER **tpidfilter,
                                                    int *found)
{
    SHIM_DMX_TPID_FILTER_LIST *tpid_list;
    SHIM_DMX_TPID_FILTER *currtpidfilter;
    int retval=OK;
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY," SHIM_DMX_FILTER_CONSUMER_TYPE=%d",filter_cons_type);

    *found = FALSE;

    for(tpid_list=tschannel->tpid_list_es_clock; tpid_list != NULL; tpid_list=tpid_list->next)
    {
        currtpidfilter = *tpidfilter+tpid_list->_tpid_id;
        if ((SHIM_DMX_FILTER_CONSUMER_CLOCK == filter_cons_type)  && 
        (SHIM_DMX_FILTER_TYPE_CLOCK_FILTER & currtpidfilter->filter_type))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG,"Filter Consumer tye : %d",SHIM_DMX_FILTER_CONSUMER_CLOCK);
            *found = TRUE;
            break;
        }
        else if(currtpidfilter->es_filter && currtpidfilter->es_filter->consumer_type== filter_cons_type)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG,"Filter Consumer type : %d",currtpidfilter->es_filter->consumer_type);
            *found = TRUE;
            break;
        }
        else if(currtpidfilter->es_filter)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG,"Filter Consumer type : %d",currtpidfilter->es_filter->consumer_type);
        }
        else
        {
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,"dmx_tschannel_find_consumer_type and ES filter is NULL");
        }
    }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
    return retval;
}

#ifdef FEATURE_DAI_SDK
/******************************************************************************
 * Function:      dmx_tschannel_find_tpid_by_esfilter_fd()
 *
 * Inputs:        p_demux_group     : point to the demux group instance
 *                p_tschannel       : pointer to the tschannel instance
 *                esfilter_posix_fd : posix fd of elementaryfilter instance
 *
 * Outputs:       pp_tpidfilter     : pointer to tpidfilter instance
 *
 * Returns:       OK if tpidfilter instance found
 *                NOT_OK if not found
 *
 * Description:   This function finds the tpidfilter instance which is attached
 *                the elementaryfilter instance with the given posix fd.
 ******************************************************************************/
HDI_STATUS dmx_tschannel_find_tpid_by_esfilter_fd(SHIM_DMX_GROUP* p_demux_group,
                                                  SHIM_DMX_TSCHANNEL* p_tschannel,
                                                  int esfilter_posix_fd,
                                                  SHIM_DMX_TPID_FILTER** pp_tpidfilter)
{
    HDI_STATUS retval = NOT_OK;

    if (p_tschannel->tpid_list_es_clock)
    {
        SHIM_DMX_TPID_FILTER_LIST *list = p_tschannel->tpid_list_es_clock;
        SHIM_DMX_TPID_FILTER *p_tpidfilter;

        for(list = p_tschannel->tpid_list_es_clock; list != NULL; list = list->next)
        {
            p_tpidfilter = p_demux_group->tpid_data + list->_tpid_id;

            if ((p_tpidfilter->filter_type == SHIM_DMX_FILTER_TYPE_ES_FILTER) &&
                (p_tpidfilter->es_filter->fd == esfilter_posix_fd))
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "found esfilter with given fd");
                *pp_tpidfilter = p_tpidfilter;
                retval = OK;
                break;
            }
        }
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "tschannel has no attached esfilter");
        retval = NOT_OK;
    }

    return retval;
}
#endif /* FEATURE_DAI_SDK */

