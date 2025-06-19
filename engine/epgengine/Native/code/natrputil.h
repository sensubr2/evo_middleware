/*****************************************************************************
*  Copyright (c) 2011  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHCEngine
*  Task/Module Name    :  EPGEngine
*  File Name           :  natrputil.h
*  Author              :  Shailesh Alva
*  Originated          :  02/06/2011
*
*  Description         :  Native interfaces to interact directly with Resource pool 
*
*******************************************************************************
*                                                                             *
*  Last Modification  (Modification History)                                  *
*                                                                             *
*******************************************************************************/
#ifndef __NATRPUTIL_H__
#define __NATRPUTIL_H__

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

/* Resource pool ID  when using FEATURE_GIRGIT_1_0 */
#define RESOURCE_POOL_ID_GIRGIT_1_0 (-1) 

typedef struct
{
    ULONG resourcePoolID;
    UBYTE resourceSchemaID;
    ULONG resourceID;
}RESOURCE_PARAMS;

typedef struct
{
    UBYTE *data;
    ULONG size;
    ULONG cachePriority;
    UBYTE mirror_type;
    UBYTE pallete_source;	
}IMAGE_RESOURCE_DATA;

/********************************************************************************************
  *
  *  Function Name : NATRPUTIL_natReadImageResourceData
  *
  *  Description   : Reads the image data from Resource pool.Supports both old GIRGIT_1_0 and new 
  *                  new RESOURCEPOOL 2.0.
  *
  *  Arguments     : RESOURCE_PARAMS *resourceParams IN: Resource parameters
  *                : IMAGE_RESOURCE_DATA *imageData  OUT:Image resource data. 
  *              
  *  Returns       : OK
  *                : ERROR
  ******************************************************************************************/

extern STATUS NATRPUTIL_natReadImageResourceData(_in_  const RESOURCE_PARAMS *resourceParams, _out_ IMAGE_RESOURCE_DATA *imageData);

#endif /* __NATRPUTIL_H__ */

