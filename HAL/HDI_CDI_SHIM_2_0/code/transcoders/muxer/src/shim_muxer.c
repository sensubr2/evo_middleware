/*****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd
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
 *  File Name           :  shim_muxer.c
 *  Author               :
 *  Originated          :  06/Mar/2013
 *
 *  Description         :  Implementation of Video encoder module
 *
 ******************************************************************************
 *  Modification History  (Ref. Clearcase for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:Sivakumar Arumugam                             $$Date:        $
 *******************************************************************************/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373*/
/*CQ=>ULive01506568 - Transcoding support in SHIM CI_397*/
/*CQ=>ULive02220309 - Setting the muxer params with devicename initialized CI_489*/

 
#include "type.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "shim_muxer.h"
#include "swconfig.h"
#include "shim_debug.h"
#include "cdi_proxy.h"
#include "drvinit.h"
#include <fcntl.h>
#include "errno.h"
#include "shim_videoencoder.h"
#include "shim_audioencoder.h"
#include "stdio.h"
#include "stdlib.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(MUXER_SHIM)
XDEBUG_DEFINE_FILE("shim_muxer.c", MUXER_SHIM)
static const char *shim_ver = "MUXER_SHIM 2.0";
SHIM_XDebugLog(muxer,MUXER_SHIM)
#endif

#ifdef SHIM_TRANSCODING_FEATURE
SHIM_MUXER gMuxer[MAX_NO_MUXER];
extern SHIM_TRANSCODER_INFO   gTransCodeInfo[MAX_NUM_OF_TRANSCODERS];
extern SHIM_VIDEO_ENCODER   gVideoEncoder[MAX_NO_VIDEO_ENCODER];
extern SHIM_AUDIO_ENCODER   gAudioEncoder[MAX_NO_AUDIO_ENCODER];

HDI_STATUS SHIM_SetMuxerState( int Muxer, MUXER_STATES muxerState );
HDI_STATUS SHIM_GetMuxerPortToAttach( int Muxer, char* source,uint8_t *port );
HDI_STATUS SHIMInitMuxerDataStructures(void);
HDI_STATUS SHIMSetupMuxer(int muxer);
HDI_STATUS SHIM_ConfigureMuxer(int muxer,MUXER_CONFIG *config);
HDI_STATUS SHIM_MuxerAttachSource(int transcoder,char*sourcename,TRANSCODER_STREAM_COMPS comptype);

extern int  SHIM_GetTranscoderNumber(XCONNECTION xconn);

/******************************************************************************
 * Function:      SHIMInitAudioEncoderDataStructures()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will initialize the video encoder data structures
 ******************************************************************************/
HDI_STATUS SHIMInitMuxerDataStructures(void)
{
   int count;
       MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Init Muxer data structures");

  for (count=0;count<MAX_NO_MUXER;++count)
   {      
         memset(&gMuxer[count].containertypecaps,0x0,sizeof(MuxerContainerTypeCaps));
         gMuxer[count].state  = MUXER_CLOSED;
         memset(gMuxer[count].devName,0x0,NDS_MAX_DEV_LENGTH);
         memset(&gMuxer[count].muxercaps,0x0,sizeof(MuxerCapsEx));
         gMuxer[count].shimportcaps = NULL;
         gMuxer[count].versions = 0;
         memset(&gMuxer[count].containertypecaps,0x0,sizeof(MuxerContainerTypeCaps));
         gMuxer[count].transcodernumber = -1;
   }      
       
       MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");

       return OK;
}

/******************************************************************************
 * Function:      SHIMSetupMuxer()
 * Inputs:         muxer - Identifies the muxer
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the muxer and get the caps and stores in the muxer gloabal structure.
 ******************************************************************************/
HDI_STATUS SHIMSetupMuxer(int muxer)
{   
   int rval = -1,count;
   HDI_STATUS result = OK;

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"muxer %d",muxer);

   do
   {
       /* Open the video encoder device */
       sprintf(gMuxer[muxer].devName, "%s%u", MUXER_DEVICE_X , muxer);

      if((gMuxer[muxer].fd = MUXER_OPEN(gMuxer[muxer].devName,O_RDWR)) == -1)
      {
         MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"failed to open the muxer device:%s",gMuxer[muxer].devName);
         result = NOT_OK;
      }
      else
      {
         MUXER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"open the muxer device:%s successfully",gMuxer[muxer].devName);      
         gMuxer[muxer].state = MUXER_OPENED;
         if((rval = MUXER_IOCTL(gMuxer[muxer].fd,MUXER_GET_CAPS_EX_VERSIONS,&gMuxer[muxer].versions)) == -1)
         {
            MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"failed to get the caps version for muxer device:%s",gMuxer[muxer].devName);
         }
         else
         {
            switch(gMuxer[muxer].versions)
            {
               case MUXER_CAP_V0:
                {
                     MuxerCapsEx muxercaps;
                     MuxerCapsV0 muxercapv0;
                     uint32_t            containertypes = 0,mask = 0;
                     MuxerContainerTypeCaps  containercaps;

                        
                     muxercaps.version = MUXER_CAP_V0;
                     muxercaps.capability = &muxercapv0;
                     muxercaps.capabilitySize = sizeof(MuxerCapsV0);
                     
                     if((rval = MUXER_IOCTL(gMuxer[muxer].fd,MUXER_GET_CAPS_EX,&muxercaps)) == -1)
                     {
                        MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"failed to get the caps for muxer device:%s",gMuxer[muxer].devName);
                        result = NOT_OK;
                     }
                     else
                     {    
                       int lcount,stream_count;

                       /*Initializing the muxer port of streams to Invalid*/ 
                       for (stream_count = 0;stream_count <MAX_NUM_OF_TRANSCODE_COMPONENTS; ++stream_count)
                      {
                        gMuxer[muxer].portconfig.streams[stream_count].muxer_port_num = -1;
                      }

                         gMuxer[muxer].muxercaps.containerTypes = muxercapv0.containerTypes;
                         gMuxer[muxer].muxercaps.features            = muxercapv0.features;
                         gMuxer[muxer].muxercaps.numElementaryFiltersMax = muxercapv0.numElementaryFiltersMax;
                         gMuxer[muxer].muxercaps.numPorts            =  muxercapv0.numPorts;

                         MUXER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"muxer :%d  containerTypes:%d features:%d numElementaryFiltersMax:%d numPorts:%d"
                                                                                                               ,muxer,muxercapv0.containerTypes,
                                                                                                               muxercapv0.features,
                                                                                                               muxercapv0.numElementaryFiltersMax,
                                                                                                               muxercapv0.numPorts );    

                         
                         gMuxer[muxer].shimportcaps = malloc(muxercapv0.numPorts * sizeof(SHIM_PORT_CAPS));
                         for (count=0;count<muxercapv0.numPorts;++count)
                         {
                           gMuxer[muxer].shimportcaps[count].portcaps.port = count;
                           if((rval = MUXER_IOCTL(gMuxer[muxer].fd,MUXER_GET_PORT_CAPS,&gMuxer[muxer].shimportcaps[count].portcaps)) == -1)
                           {
                              MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"failed to MUXER_GET_PORT_CAPS for portnumber :%d",count);    
                              result = NOT_OK;
                           }
                           else
                           {
                              MuxerConnectionName  muxconnecname;
                              
                               MUXER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"muxer port number:%d num of source:%d",count,gMuxer[muxer].shimportcaps[count].portcaps.numSourceConnections);
                               gMuxer[muxer].shimportcaps[count].sourcenames = malloc(gMuxer[muxer].shimportcaps[count].portcaps.numSourceConnections * sizeof(char*));
                               gMuxer[muxer].shimportcaps[count].IsUsed = FALSE;

                                 muxconnecname.port = count;
                                 for (lcount=0;lcount<gMuxer[muxer].shimportcaps[count].portcaps.numSourceConnections;++lcount)
                                 {
                                    muxconnecname.connection.connectionIndex = lcount;
                                    muxconnecname.connection.device.name = gMuxer[muxer].shimportcaps[count].sourcenames[lcount] = malloc(NDS_MAX_DEV_LENGTH);
									muxconnecname.connection.device.length = NDS_MAX_DEV_LENGTH;
                                    
                                    if (-1 == MUXER_IOCTL(gMuxer[muxer].fd,MUXER_GET_PORT_CONNECTION_NAME,&muxconnecname))
                                    {
                                       MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"failed to MUXER_GET_PORT_CONNECTION_NAME for muxer:%d lcount :%d",muxer,lcount);
                                       result = NOT_OK;
                                    }
                                }
                           }
                         }                        

                           containertypes = muxercapv0.containerTypes;
                           mask = 1;

                           do
                          {
                             switch(containertypes & mask) 
                             {
                                 case  MUXER_CONTAINER_TYPE_MPEG2TS:
                                 {
                                      containertypes = containertypes & (~MUXER_CONTAINER_TYPE_MPEG2TS);
                                      containercaps .containerType = MUXER_CONTAINER_TYPE_MPEG2TS;                                    

                                      if( (rval = MUXER_IOCTL(gMuxer[muxer].fd,MUXER_GET_CONTAINER_TYPE_CAPS,&containercaps)) == -1 )
                                      {
                                         MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get the caps for container type :%d",containercaps .containerType);                              
                                         result = NOT_OK;
                                      }
                                      else
                                      {
                                         MUXER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"container type :%d features:%d packetSizes:%d rateControls:%d"
                                                                                                   ,containercaps .containerType
                                                                                                   ,containercaps.u.mpeg2ts.features
                                                                                                   ,containercaps.u.mpeg2ts.packetSizes
                                                                                                   ,containercaps.u.mpeg2ts.rateControls);
                                         
                                          gMuxer[muxer].containertypecaps.u.mpeg2ts.features = containercaps.u.mpeg2ts.features;
                                          gMuxer[muxer].containertypecaps.u.mpeg2ts.packetSizes = containercaps.u.mpeg2ts.packetSizes;
                                          gMuxer[muxer].containertypecaps.u.mpeg2ts.rateControls = containercaps.u.mpeg2ts.rateControls;
                                      }
                                 }
                                    break;
                                  default:
                                  {
                                       MUXER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Invalid container type:%d ",muxercapv0.containerTypes);
                                  }
                             }
                             mask <<=1;
                          }while(containertypes);                           

                     }                  
                }
                  break;
                default:
                {
                  MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"version for muxer device:%s is invalid:%u",gMuxer[muxer].devName,gMuxer[muxer].versions);                     
                }
            }            
         }
      }
   }while(0);

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"muxer %d",muxer);

   return result; 
}


/******************************************************************************
 * Function:      SHIM_ConfigureMuxer()
 * Inputs:         muxer - Identifies the muxer
 *                    MUXER_CONFIG *config
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the muxer and get the caps and stores in the muxer gloabal structure.
 ******************************************************************************/
HDI_STATUS SHIM_ConfigureMuxer(int muxer,MUXER_CONFIG *config)
{
   HDI_STATUS result = OK;
   MuxerConfigure muxerconfig = { 0 };

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"muxer %d",muxer);

   muxerconfig.containerType                 = config ->container_type;
   if ( config->container_type & MUXER_CONTAINER_TYPE_MPEG2_TS )
   {
      muxerconfig.u.mpeg2ts.packetSize      = config ->container.mpeg2_ts.packet_size;
      muxerconfig.u.mpeg2ts.rateControl     = config ->container.mpeg2_ts .rate_control;
      muxerconfig.u.mpeg2ts.cbrBitRate       = config ->container.mpeg2_ts .ceiling_bit_rate;
      muxerconfig.u.mpeg2ts.transportStreamId = config ->container.mpeg2_ts .transport_stream_id; 
      muxerconfig.u.mpeg2ts.programNumber    = config ->container.mpeg2_ts .program_number;
      muxerconfig.u.mpeg2ts.pmtTpid                = config ->container.mpeg2_ts .pmt_pid;
      muxerconfig.u.mpeg2ts.pcrTpid                 = config ->container.mpeg2_ts .pcr_pid;
      muxerconfig.u.mpeg2ts.psiControl             = config ->container.mpeg2_ts .psi_control;
      muxerconfig.u.mpeg2ts.ditControl              = config->container.mpeg2_ts .dit_control;
#ifdef DEFAULT_ENCODER_CONFIG       
      printf("SHIM_ConfigureMuxer: %d %d %d %d %d %d %d %d %d \n",muxerconfig.u.mpeg2ts.packetSize,
      															  muxerconfig.u.mpeg2ts.rateControl,
      															  muxerconfig.u.mpeg2ts.cbrBitRate,
      															  muxerconfig.u.mpeg2ts.transportStreamId,
      															  muxerconfig.u.mpeg2ts.programNumber,
      															  muxerconfig.u.mpeg2ts.pmtTpid,
      															  muxerconfig.u.mpeg2ts.pcrTpid,
      															  muxerconfig.u.mpeg2ts.psiControl,
      															  muxerconfig.u.mpeg2ts.ditControl );

      muxerconfig.containerType                 = MUXER_CONTAINER_TYPE_MPEG2_TS;
       muxerconfig.u.mpeg2ts.packetSize  = MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE_188;
      	muxerconfig.u.mpeg2ts.rateControl     = BIT_RATE_VARIABLE;
	muxerconfig.u.mpeg2ts.cbrBitRate       = 1;
	muxerconfig.u.mpeg2ts.transportStreamId = 0;
	muxerconfig.u.mpeg2ts.programNumber    = 1;
	muxerconfig.u.mpeg2ts.pmtTpid                = 85;
	muxerconfig.u.mpeg2ts.pcrTpid                 = 89;
	muxerconfig.u.mpeg2ts.psiControl             = 1;
      muxerconfig.u.mpeg2ts.ditControl              = 1;
#endif/*DEFAULT_ENCODER_CONFIG*/
       
      if (-1 == MUXER_IOCTL(gMuxer[muxer].fd,MUXER_CONFIGURE,&muxerconfig) )
      {
            MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to configure muxer:%d",muxer);
            result = NOT_OK;
      }      
      else
      {
         gMuxer[muxer].state = MUXER_CONFIGURED;
         memcpy(&gMuxer[muxer].muxerconfig, &muxerconfig,sizeof(MuxerConfigure));

         if ( config->container.mpeg2_ts.num_streams < MAX_NUM_OF_TRANSCODE_COMPONENTS)
         {
            memcpy(gMuxer[muxer].portconfig.streams,config->container.mpeg2_ts.streams,config->container.mpeg2_ts.num_streams * sizeof(MUXER_MPEG2_STREAM));
            gMuxer[muxer].portconfig.num_streams = config->container.mpeg2_ts.num_streams;

#ifdef DEFAULT_ENCODER_CONFIG
            printf("SHIM_ConfigureMuxer: num_streams : %d %d %d %d %d %d %d %d %d \n",gMuxer[muxer].portconfig.num_streams,gMuxer[muxer].portconfig.streams[0].es_pid,gMuxer[muxer].portconfig.streams[0].stream_id,gMuxer[muxer].portconfig.streams[0].stream_type,gMuxer[muxer].portconfig.streams[0].comp,gMuxer[muxer].portconfig.streams[1].es_pid,gMuxer[muxer].portconfig.streams[1].stream_id,gMuxer[muxer].portconfig.streams[1].stream_type,gMuxer[muxer].portconfig.streams[1].comp);

            gMuxer[muxer].portconfig.streams[0].es_pid = 256;
            gMuxer[muxer].portconfig.streams[0].stream_id = 0xE0;
            gMuxer[muxer].portconfig.streams[0].stream_type = 0x1B;
            gMuxer[muxer].portconfig.streams[0].comp = VIDEO_STREAM;

            gMuxer[muxer].portconfig.streams[1].es_pid = 259;
			gMuxer[muxer].portconfig.streams[1].stream_id = 0xC0;
			gMuxer[muxer].portconfig.streams[1].stream_type = 0xF;
            gMuxer[muxer].portconfig.streams[1].comp = AUDIO_STREAM;

            gMuxer[muxer].portconfig.num_streams = 2;
#endif/*DEFAULT_ENCODER_CONFIG*/
         }
         else
         {
            MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Number of streams configured for muxer is crossing the limit:%d",config->container.mpeg2_ts.num_streams);         
            result = NOT_OK;
         }
      }
   }
   else
   {
         MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid container type for muxer configuration");         
         result = NOT_OK;         
   }

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"muxer %d",muxer);

   return result;    
}


HDI_STATUS SHIM_MuxerAttachSource(int transcoder,char*sourcename,TRANSCODER_STREAM_COMPS comptype)
{
   MuxerAttachment arg = { 0 };
   int muxer,count;
   HDI_STATUS hdistatus = OK;

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"transcoder %d muxer:%d sourcename:%s comptype:%d",transcoder,gTransCodeInfo[transcoder].muxer,sourcename,comptype);

   muxer = gTransCodeInfo[transcoder].muxer;
   
   /*For Multiple audio streams configuration in muxer changes are required */
   switch(comptype)
   {
      case VIDEO_STREAM:
      {            
         if (OK !=  SHIM_GetMuxerPortToAttach(muxer,sourcename, &arg.port) )        
         {
            hdistatus = NOT_OK;
            break;
         }
         else
         {
            ++gMuxer[muxer].num_ports_used;
           MUXER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"num_ports_used:%d",gMuxer[muxer].num_ports_used);            
         }
         arg.name.name    = gVideoEncoder[gTransCodeInfo[transcoder].videoencoder].devName;
         
         for(count=0;count<gMuxer[muxer].portconfig.num_streams;++count)
         {
            if (VIDEO_STREAM == gMuxer[muxer].portconfig.streams[count].comp)
            {
               /*Get a muxer port capable of connecting to video*/
               arg.u.mpeg2ts.streamID      = gMuxer[muxer].portconfig.streams[count].stream_id;
               arg.u.mpeg2ts.streamType   = gMuxer[muxer].portconfig.streams[count].stream_type;
               arg.u.mpeg2ts.tpid               =  gMuxer[muxer].portconfig.streams[count].es_pid;
               gMuxer[muxer].portconfig.streams[count].muxer_port_num = arg.port;
               break;
            }
         }
      }
         break;
      case AUDIO_STREAM:
      {
         if (OK !=  SHIM_GetMuxerPortToAttach(muxer,sourcename, &arg.port) )
         {
            hdistatus = NOT_OK;
            break;
         }
         else
         {
            ++gMuxer[muxer].num_ports_used;
           MUXER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"num_ports_used:%d",gMuxer[muxer].num_ports_used);            
         }
         

         arg.name.name    = gAudioEncoder[gTransCodeInfo[transcoder].audioencoder].devName;                  
         for(count=0;count<gMuxer[muxer].portconfig.num_streams;++count)
         {
            if (AUDIO_STREAM == gMuxer[muxer].portconfig.streams[count].comp)
            {
               arg.u.mpeg2ts.streamID      = gMuxer[muxer].portconfig.streams[count].stream_id;
               arg.u.mpeg2ts.streamType   = gMuxer[muxer].portconfig.streams[count].stream_type;
               arg.u.mpeg2ts.tpid               =  gMuxer[muxer].portconfig.streams[count].es_pid;
               gMuxer[muxer].portconfig.streams[count].muxer_port_num = arg.port;               
               break;
            }
         }         
      }
         break;
      default:
      {
         MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid stream for attachment comptype:%d",comptype);            
         hdistatus = NOT_OK;
      }
   }

   if ( hdistatus == OK )
   {
        arg.containerType = gMuxer[muxer].muxerconfig.containerType;
        arg.name.length =   NDS_MAX_DEV_LENGTH;


        if(-1 == MUXER_IOCTL(gMuxer[muxer].fd,MUXER_ATTACH_SOURCE,&arg) )
        {
               MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Muxer attach source failed errno:%d",errno);
               hdistatus = NOT_OK;
        }
        else
         {
            gMuxer[muxer].state = MUXER_ATTACHED;
         }
   }

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status:%d",hdistatus);  
  return hdistatus; 
}


HDI_STATUS SHIM_DetachMuxerPorts( XCONNECTION xcon, TRANSCODER_STREAM_COMPS streamcomp )
{
    HDI_STATUS hdistatus = OK;
    int count,transcoder,muxer;
    uint8_t portnumber;

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"xcon:0x%x streamcomp:%d",xcon,streamcomp);


    transcoder = SHIM_GetTranscoderNumber(xcon);
    muxer = gTransCodeInfo[transcoder].muxer;

    for ( count =0; count< gMuxer[muxer].portconfig.num_streams;++count )
    {
         if ( INVALID_STREAM != streamcomp )
         {
             if( gMuxer[muxer].portconfig.streams[count].comp ==  streamcomp )
             {
               portnumber = gMuxer[muxer].portconfig.streams[count].muxer_port_num;

               MUXER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"muxer:%d portnumber:%d ",muxer,portnumber);               
               if (0 !=  MUXER_IOCTL(gMuxer[muxer].fd,MUXER_DETACH_SOURCE,&portnumber) )
               {
                  MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Muxer detach source failed errno:%d",errno);                  
                  hdistatus = NOT_OK;
                  break;
               }
               else
               {
                  gMuxer[muxer].shimportcaps[portnumber].IsUsed = FALSE;
                  gMuxer[muxer].portconfig.streams[count].muxer_port_num = -1;
                  --gMuxer[muxer].num_ports_used;
               }
             }
         }
         /*Remove all the sources attached to the muxer*/
         else if ( INVALID_STREAM == streamcomp )
         {
               portnumber = gMuxer[muxer].portconfig.streams[count].muxer_port_num;

               MUXER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"muxer:%d portnumber:%d ",muxer,portnumber);               

               
               if (0 !=  MUXER_IOCTL(gMuxer[muxer].fd,MUXER_DETACH_SOURCE,&portnumber) )
               {
                  MUXER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Muxer detach source failed errno:%d",errno);                  
                  hdistatus = NOT_OK;
                  break;
               }
               else
               {
                  gMuxer[muxer].shimportcaps[portnumber].IsUsed = FALSE;
                  gMuxer[muxer].portconfig.streams[count].muxer_port_num = -1;
                  --gMuxer[muxer].num_ports_used;
               }               
         }             
    }

   if ( gMuxer[muxer].num_ports_used == 0 )
   {
      MUXER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," all the ports are free set muxer:%d to MUXER_CONFIGURED ",muxer);                     
      SHIM_SetMuxerState(muxer, MUXER_CONFIGURED);
   }
    

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status:%d",hdistatus);  
   
    return hdistatus;
}

HDI_STATUS SHIM_SetMuxerState( int Muxer, MUXER_STATES muxerState )
{
   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Muxer:%d muxerState:%d",Muxer,muxerState);

   gMuxer[Muxer].state = muxerState;

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status:OK");  
   return OK;
}

HDI_STATUS SHIM_GetMuxerPortToAttach( int Muxer, char* source,uint8_t *port )
{
   int count,count1;
   HDI_STATUS status = NOT_OK;

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Muxer:%d source:%s",Muxer,source);
   
   for(count = 0;count <gMuxer[Muxer].muxercaps.numPorts; ++count)
   {   
        /*Get free port*/ 
         if (gMuxer[Muxer].shimportcaps[count].IsUsed == FALSE)
        {
            for(count1 =0;count1<gMuxer[Muxer].shimportcaps[count].portcaps.numSourceConnections;++count1)
            {
               if (strcmp(gMuxer[Muxer].shimportcaps[count].sourcenames[count1],source) == 0)
               {
                  *port = count;            
                  gMuxer[Muxer].shimportcaps[count].IsUsed = TRUE;
                  status = OK;
                  break;
               }
            }
       }
   }   

   MUXER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status:%d port:%d",status,*port);  

   return status;
}

 
#endif  /* SHIM_TRANSCODING_FEATURE */
