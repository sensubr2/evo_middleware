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
*  File Name           :  shim_rfmod.c
*  Author              :  
*  Originated          :  20/06/2010
*
*  Description         :  Remod code
*
*******************************************************************************/

/* CQ ULive00675864 => RF Output is not working when the RF Output channel is changed. - v1.27*/
/*CQ ULive00790829 ==> STB crash for debug build with RFMOD support -- v1.64*/
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73*/
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive00955933 - REMOD configuration not handled correctly when setting RF modulator frequency -v1.96*/
/*CQ=>ULive00961990 -[LIVE] STB not getting boot up after doing clear NVRAM. v1.98*/
/*CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63 */


#ifndef CDI_IOCTL_DEFINITIONS
#define CDI_IOCTL_DEFINITIONS "ioctl_magic.h"
#endif

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>    
#include <fcntl.h>    
#include <unistd.h>   
#include <stdbool.h>  
#include "common.h"
#include "type.h"
#include "hditype.h"
#include "hdiscart.h"
#include "swconfig.h"
#include "scart.h"
#include "ucos.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "shim_debug.h"
#include "shim_scart.h"
#include "shim_rfmod.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(RFMOD_SHIM)
XDEBUG_DEFINE_FILE("shim_rfmod.c", RFMOD_SHIM)
static const char *shim_ver = "RFMOD_SHIM 2.0";
SHIM_XDebugLog(rfmod,RFMOD_SHIM)
#endif
#ifdef SHIM_CONFIG_RFMOD_SUPPORT
#include "remod.h"
typedef struct __rf_mod_struct {
    int fd;
    RemodCaps caps;
    int out_carrier;
    bool isInited;
    REMOD_STATE remod_state;
    bool isOnStandby;
}RFMOD_DATA;

static RFMOD_DATA rfmod_dev[MAX_RFMOD_DEVICES];
static RemodConfiguration rfmod_config;

/****************************************************************************/
/*  FUNCTION    :   Remod_init()                                             */
/*  DESCRIPTION :   This function Opens the REMOD device                   */
/*  INPUTS      :   None                                                    */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :                                                 */
/****************************************************************************/
HDI_STATUS Remod_init(void){
    int i = 0;
    HDI_STATUS retval=OK;
    char rfmod_device[NDS_MAX_DEV_LENGTH];
    RFMOD_DBG(ALL_FEATURES, RFMOD_NTRY,"");
    while(i < MAX_RFMOD_DEVICES)
    {
        if(rfmod_dev[i].isInited == true)
        {
            RFMOD_DBG(ALL_FEATURES, RFMOD_ERR, "Rf modulator already initialised");
            break;
        }
        memset(&rfmod_dev[i], 0, sizeof(RFMOD_DATA));
        sprintf(rfmod_device, "%s%d", RFMOD_DEVICE, i);
        rfmod_dev[i].fd = RFMOD_OPEN(rfmod_device, O_RDONLY);
        if(rfmod_dev[i].fd <= 0)
        {
            RFMOD_DBG(ALL_FEATURES, RFMOD_ERR, "OPening the rfmod_device at %s, failed. Errorno = %d", rfmod_device, errno);
            retval=NOT_OK;
            break;
        }
        if(RFMOD_IOCTL(rfmod_dev[i].fd, REMOD_GET_CAPS, &rfmod_dev[i].caps) == -1)
        {
            RFMOD_DBG(ALL_FEATURES, RFMOD_ERR, "ioctl_REMOD_GET_CAPS, failed. Errorno = %d", errno);
            retval=NOT_OK;
            break;
        }
        else 
        {
            RFMOD_DBG(ALL_FEATURES, RFMOD_MSG,"ioctl_REMOD_GET_CAPS successful ");
            RFMOD_DBG(ALL_FEATURES, RFMOD_MSG," freqMin = %d",rfmod_dev[i].caps.frequencyMin);
            RFMOD_DBG(ALL_FEATURES, RFMOD_MSG," freqMax = %d",rfmod_dev[i].caps.frequencyMax);
            RFMOD_DBG(ALL_FEATURES, RFMOD_MSG," standards = 0x%x",rfmod_dev[i].caps.standards);
            RFMOD_DBG(ALL_FEATURES, RFMOD_MSG," freqStep = %d", rfmod_dev[i].caps.frequencyStep);
         }

        rfmod_dev[i].remod_state = REMOD_OPENED;
        i++;
    }
    RFMOD_DBG(ALL_FEATURES, RFMOD_XIT,"retval=%d",retval);
    return retval;
}

HDI_STATUS ReMod_OperationMode(OPERATING_MODES opMod)
{
    int i=0;
    HDI_STATUS retStatus = OK;
    char rfmod_device[2*NDS_MAX_DEV_LENGTH];

    RFMOD_DBG(ALL_FEATURES, RFMOD_NTRY,"opMod=%d",opMod);
    switch(opMod)
    {
    case STANDBY_MODE:
        RFMOD_DBG(ALL_FEATURES, RFMOD_MSG,"***********Closing remod device on standby**************");
    
        for(i=0;i<MAX_RFMOD_DEVICES;i++)
        {
            if (rfmod_dev[i].remod_state != REMOD_CLOSED)
            {   
                if (rfmod_dev[i].fd > 0)
                {
                    if(RFMOD_CLOSE(rfmod_dev[i].fd)!=0)
                    {
                      RFMOD_DBG(ALL_FEATURES,RFMOD_ERR,"RFMOD close failed with errno=%d",errno);
                      retStatus|=NOT_OK;
                      continue;
                    } 
                    rfmod_dev[i].fd = -1;
                    rfmod_dev[i].isInited = false;
                    rfmod_dev[i].remod_state = REMOD_CLOSED;
                }
            
                rfmod_dev[i].isOnStandby = true;
            }
        
        }
    
    break;
    case NORMAL_MODE:
        RFMOD_DBG(ALL_FEATURES, RFMOD_MSG,"*************Remod Normal Mode****************");
    
        for(i=0;i<MAX_RFMOD_DEVICES;i++)
        {
            if (rfmod_dev[i].remod_state == REMOD_CLOSED )
            {   
                sprintf(rfmod_device, "%s%d", RFMOD_DEVICE, i);
                rfmod_dev[i].fd = RFMOD_OPEN(rfmod_device, O_RDONLY);
                if(rfmod_dev[i].fd <= 0)
                {
                    RFMOD_DBG(ALL_FEATURES, RFMOD_ERR,"Remod_OperationMode: Opening the rfmod_device at %s, failed. Errorno = %d", rfmod_device, errno);
                    retStatus|=NOT_OK;                 
                }
                else
                 {
                    RFMOD_DBG(ALL_FEATURES, RFMOD_MSG,"**********Successfully opened the rfmod device %d************", i);
                    rfmod_dev[i].remod_state = REMOD_OPENED;
                    rfmod_dev[i].isOnStandby = false;
                 }
            }
        
        }
        
        for(i=0;i<MAX_RFMOD_DEVICES;i++)
        {
            if (( rfmod_config.frequency) && (rfmod_dev[i].remod_state==REMOD_OPENED))
           {
                if(RFMOD_IOCTL(rfmod_dev[i].fd, REMOD_CONFIGURE, &rfmod_config)==-1)                
                {
                    RFMOD_DBG(ALL_FEATURES, RFMOD_ERR,"Failed to set RF Modulator Frequency");
                    retStatus|=NOT_OK;                    
                }
                else
                {
                    RFMOD_DBG(ALL_FEATURES, RFMOD_MSG,"**********Successfully configured the rfmod device %d************", i);
                    rfmod_dev[i].isInited = true;
                    rfmod_dev[i].remod_state = REMOD_CONFIGURED;
                }
                
            }
         }

    break;
    default:
    RFMOD_DBG(ALL_FEATURES, RFMOD_ERR,"Unknown operation mode configured");
    retStatus = NOT_OK;
    break;
    }
    RFMOD_DBG(ALL_FEATURES, RFMOD_XIT,"retStatus=%d",retStatus);
    return retStatus;
}


#endif
/****************************************************************************/
/*  FUNCTION    :   HDISetRFModulatorFrequency()                            */
/*  DESCRIPTION :   This function enables to control the vision carrier     */
/*                  frequency of the RF modulator                           */
/*  INPUTS      :   vision_carrier : vision carrier frequency               */
/*  VALID RANGE :   vision_carrier : 3300 to 91000                          */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*                  PARAMETER_ERROR                                         */
/*                  HARDWARE_RESTRICTION                                    */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core                                                    */
/****************************************************************************/
HDI_STATUS HDISetRFModulatorFrequency (ULONG vision_carrier)
{
#ifdef SHIM_CONFIG_RFMOD_SUPPORT

        ULONG               carrier;
        HDI_STATUS          rval = OK;
        RemodConfiguration  RfConfig;
        int                 devIndex ;
        int                 rv = 0;
        char rfmod_device[2*NDS_MAX_DEV_LENGTH];


        RFMOD_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "vision_carrier = %d", vision_carrier);
        if (( vision_carrier < 3300) || (vision_carrier > 91000))
        {
            rval |= PARAMETER_ERROR;
        }

        RFMOD_DBG(ALL_FEATURES, RFMOD_MSG," vision_carrier = %d",vision_carrier);
        carrier = 10000 * vision_carrier;

        RFMOD_DBG(ALL_FEATURES, RFMOD_MSG,"carrier = 10000 * %d = %d", vision_carrier, carrier);
        RFMOD_DBG(ALL_FEATURES, RFMOD_MSG,"---------------------RFMOD CAPS ------------------------");

       for(devIndex=0;devIndex < MAX_RFMOD_DEVICES;devIndex++)
       {
        if ( rfmod_dev[devIndex].remod_state == REMOD_CLOSED && rfmod_dev[devIndex].isOnStandby == true )
       {
             RFMOD_DBG(ALL_FEATURES, RFMOD_ERR,"HDISetRFModulatorFrequency: called when on standby, returning not_ok");
           return NOT_OK;
       }
        if (( carrier < rfmod_dev[devIndex].caps.frequencyMin)
            || (carrier > rfmod_dev[devIndex].caps.frequencyMax)){
            RFMOD_DBG(ALL_FEATURES, RFMOD_ERR, "driver doesnt support %d freq. Acceptable range is from %d to %d",
                carrier, rfmod_dev[devIndex].caps.frequencyMin, rfmod_dev[devIndex].caps.frequencyMax);
            rval |= HARDWARE_RESTRICTION;            
            continue;
        }
        if(!(rfmod_dev[devIndex].caps.standards & REMOD_STANDARD_PAL_B)){
            RFMOD_DBG(ALL_FEATURES, RFMOD_ERR, "PAL standard not supported by the drivers");
            rval |= HARDWARE_RESTRICTION;
        }
        
        if(carrier == rfmod_config.frequency)
        {
            RFMOD_DBG(ALL_FEATURES, RFMOD_MSG,"RFMOD configured already");
            return OK;
        }

        if (rfmod_dev[devIndex].isInited == true){
            /*Close the RFMod device and open again */
            if(rfmod_dev[devIndex].fd > 0){
                if(RFMOD_CLOSE(rfmod_dev[devIndex].fd)!=0)
                {
                    RFMOD_DBG(ALL_FEATURES,RFMOD_ERR,"RFMOD close failed with errno=%d",errno);
                }  
                else
                {
                    rfmod_dev[devIndex].fd = -1;
                    rfmod_dev[devIndex].remod_state=REMOD_CLOSED;
                }
            }

            memset(rfmod_device, 0, sizeof(rfmod_device));
            sprintf(rfmod_device, "%s%d", RFMOD_DEVICE, devIndex);
            RFMOD_DBG(ALL_FEATURES,RFMOD_MSG,"RFMOD device name = %s",rfmod_device);
            rfmod_dev[devIndex].fd = RFMOD_OPEN(rfmod_device, O_RDONLY);
            
            if(rfmod_dev[devIndex].fd <= 0){
                RFMOD_DBG(ALL_FEATURES,RFMOD_ERR,"Opening the rfmod_device at %s, failed. Errorno = %d", rfmod_device, errno);
                return NOT_OK;
            }
            else
            {
                RFMOD_DBG(ALL_FEATURES,RFMOD_MSG,"rfmod device opened successfully");
                rfmod_dev[devIndex].remod_state = REMOD_OPENED;
            }
        }

        RfConfig.standard = REMOD_STANDARD_PAL_B;
        RfConfig.frequency = carrier;
        if(rfmod_dev[devIndex].remod_state == REMOD_OPENED)
            {
                rv =  RFMOD_IOCTL(rfmod_dev[devIndex].fd, REMOD_CONFIGURE, &RfConfig);
                if (rv == -1)
                {
                    RFMOD_DBG(ALL_FEATURES, RFMOD_ERR, "Failed to set RF Modulator Frequency. Error No : %d",errno);
                    rval |= NOT_OK;
                }
                else
               {
                    RFMOD_DBG(ALL_FEATURES, RFMOD_MSG," updating rfmod_config  RfConfig.frequency %u", rfmod_config.frequency);
                    rfmod_config = RfConfig;
                    rfmod_dev[devIndex].remod_state = REMOD_CONFIGURED;

                    if(rfmod_dev[devIndex].isInited != true)
                    {
                        rfmod_dev[devIndex].isInited = true;
                        rfmod_config = RfConfig;
                    }
                    else
                    {
                        RFMOD_DBG(ALL_FEATURES, RFMOD_MSG," RFMOD device is already initialized");
                    }
                }
             }
        else
            {
                RFMOD_DBG(ALL_FEATURES, RFMOD_ERR,"REMOD device[%d]not in opened state,hence not configuring, device state =%d",devIndex,rfmod_dev[devIndex].remod_state);
            }        
        }

    RFMOD_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning %d", rval);
    return rval;

#else /* SHIM_CONFIG_RFMOD_SUPPORT */
    RFMOD_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "vision_carrier = %d", vision_carrier);
    RFMOD_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "returning FEATURE_NOT_SUPPORTED");
    return(FEATURE_NOT_SUPPORTED);

#endif /* SHIM_CONFIG_RFMOD_SUPPORT */
}

