/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of decoder resource factory.

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h" /*for using the FILE_ID enum*/
#include "decoder_resource_factory.h"
#include "decoder_resource_instance.h"
#include "array_list.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("decoder_resource_factory.c", RCM);

/* ARRAY_LIST that includes all the decoder instances. */
AL_PRE_INIT_MACRO(DECODER_INSTANCE, MAX_DECODERS, decoderBuffer);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static RESOURCE_FACTORY gstDecoderFactory;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS         DECODER_FACTORY_INTL_AddResourceInstance(_in_ RCM_RESOURCE_USES_ASSIGNMENT* p_resource);
PRVFUNC XSTATUS         DECODER_FACTORY_INTL_RemoveResourceInstance(_in_ RCM_RESOURCE_USES_ASSIGNMENT* p_resource);
PRVFUNC XSTATUS         DECODER_FACTORY_INTL_UpdateResourceInstance(_in_ RCM_RESOURCE_UPDATE_INFO* p_update_info, _out_ RCM_RESOURCE_USES_ASSIGNMENT* p_conf_info);
PRVFUNC XSTATUS         DECODER_FACTORY_INTL_GetResourceInstance(_in_ RCM_RESOURCE_INSTANCE_ID instance_id, _in_ RCM_HOST_ID host_id, _out_ RESOURCE_INSTANCE ** p_resource_instance);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void DECODER_FACTORY_Init(void)
{
   /* Initialize the instances_list of the factory	*/
   AL_INIT_MACRO(gstDecoderFactory.instances_list, DECODER_INSTANCE, MAX_DECODERS, decoderBuffer);

   /* Virtual functions assignments	*/
   gstDecoderFactory.addInstance = DECODER_FACTORY_INTL_AddResourceInstance;
   gstDecoderFactory.removeInstance = DECODER_FACTORY_INTL_RemoveResourceInstance;
   gstDecoderFactory.getResourceInstance = DECODER_FACTORY_INTL_GetResourceInstance;
   gstDecoderFactory.updateResourceInstance = DECODER_FACTORY_INTL_UpdateResourceInstance;

   /* Fields assignments	*/
   gstDecoderFactory.type = F_RCM_RESOURCE_TYPE_DECODER;
   gstDecoderFactory.num_instances = 0;
   gstDecoderFactory.max_instances = MAX_DECODERS;

   return;
}

PUBFUNC XSTATUS DECODER_FACTORY_GetFactory(_out_ RESOURCE_FACTORY **   p_factory_addr)
{
   *p_factory_addr = &gstDecoderFactory;
   return X_OK;
}

PUBFUNC XSTATUS DECODER_FACTORY_GetResourceInstance(_in_ RCM_RESOURCE_INSTANCE_ID instance_id,
                                                    _in_ RCM_HOST_ID              host_id,
                                                    _out_ RESOURCE_INSTANCE **     p_resource_instance)
{
   return DECODER_FACTORY_INTL_GetResourceInstance(instance_id, host_id, p_resource_instance);
}

/*======================= Implementation of Virtual Functions ============== */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_FACTORY_INTL_AddResourceInstance(_in_ RCM_RESOURCE_USES_ASSIGNMENT*  p_resource)
{
   XDEBUG_DEFINE_FUNC(DECODER_FACTORY_INTL_AddResourceInstance)

   XSTATUS           stat = XSTATUS_ERROR;
   DECODER_INSTANCE    decoder;
   ARRAY_LIST_HANDLE decoder_element_handle;

   /* Assert instance != decoder. */
   XDEBUG_ASSERT(p_resource->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_DECODER);

   /* Check if the factory can add another instnace.
		If num_instances => max_instances no more instance can be assigned.*/
   XERR_AB(gstDecoderFactory.num_instances < gstDecoderFactory.max_instances);

   /* Check that the factory doesn't have already instance with same id on same host
		and if so assert it. */
   stat = AL_GetHandleByElem(&(gstDecoderFactory.instances_list), &RF_AL_FILTER_FUNC, &p_resource->resource_identifier, &decoder_element_handle);
   XERR_AB(decoder_element_handle == AL_ILLEGAL_HANDLE);

   stat = DECODER_INSTANCE_Init(p_resource, &decoder);
   XERR_AB(stat == X_OK);

#ifdef DEBUG_RESOURCES_STATE
   decoder.generic_info.state[DEBUG_OLD_STATE].assignedJob = XRCM_JOB_HANDLE_ILLEGAL;
   decoder.generic_info.state[DEBUG_OLD_STATE].pendingJob = XRCM_JOB_HANDLE_ILLEGAL;
   decoder.generic_info.state[DEBUG_OLD_STATE].max_releasing = 0;

   decoder.generic_info.state[DEBUG_NEW_STATE].assignedJob = XRCM_JOB_HANDLE_ILLEGAL;
   decoder.generic_info.state[DEBUG_NEW_STATE].pendingJob = XRCM_JOB_HANDLE_ILLEGAL;
   decoder.generic_info.state[DEBUG_NEW_STATE].max_releasing = 0;
#endif

   stat = AL_AddElem(&(gstDecoderFactory.instances_list), &decoder, &decoder_element_handle);
   XERR_AB(stat == X_OK);

   /*Advance the total number of decoder instances */
   ++gstDecoderFactory.num_instances;

   XDEBUG_EXIT_POINT;
   return stat;
}

PRVFUNC XSTATUS DECODER_FACTORY_INTL_RemoveResourceInstance(_in_ RCM_RESOURCE_USES_ASSIGNMENT*  p_resource)
{
   XDEBUG_DEFINE_FUNC(DECODER_FACTORY_INTL_RemoveResourceInstance)

   XSTATUS           stat = XSTATUS_ERROR;
   ARRAY_LIST_HANDLE elem_handle;

   /* Assert if instance != decoder. */
   XDEBUG_ASSERT(p_resource->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_DECODER);

   /* Check if there instances to remove. */
   XERR_AB(gstDecoderFactory.num_instances > 0);

   stat = AL_GetHandleByElem(&gstDecoderFactory.instances_list, &RF_AL_FILTER_FUNC, &p_resource->resource_identifier, &elem_handle);
   XERR_AB(elem_handle == AL_ILLEGAL_HANDLE);
   XERR_AB(stat == X_OK);

   stat = AL_RemoveElem(&gstDecoderFactory.instances_list, elem_handle);
   XERR_AB(stat == X_OK);

   /*update the counter for instances ID	*/
   --gstDecoderFactory.num_instances;

   XDEBUG_EXIT_POINT;
   return stat;
}

PRVFUNC XSTATUS DECODER_FACTORY_INTL_GetResourceInstance(_in_ RCM_RESOURCE_INSTANCE_ID instance_id,
                                                         _in_ RCM_HOST_ID              host_id,
                                                         _out_ RESOURCE_INSTANCE **     p_resource_instance)
{
   XDEBUG_DEFINE_FUNC(DECODER_FACTORY_INTL_GetResourceInstance)

   XSTATUS                 stat = XSTATUS_ERROR;
   ARRAY_LIST_HANDLE       elem_handle;
   RCM_RESOURCE_IDENTIFIER resource_id;

   /* Check if there instances to fetch. */
   XERR_AB(gstDecoderFactory.num_instances > 0);

   resource_id.host_id = host_id;
   resource_id.instance_id = instance_id;
   resource_id.resource_type = F_RCM_RESOURCE_TYPE_DECODER;

   stat = AL_GetHandleByElem(&gstDecoderFactory.instances_list, &RF_AL_FILTER_FUNC, &resource_id, &elem_handle);
   XERR_AB(stat == X_OK);

   stat = AL_GET_ELEM(&gstDecoderFactory.instances_list, elem_handle, p_resource_instance);
   XERR_AB(stat == X_OK);

   XDEBUG_EXIT_POINT;
   return stat;
}

PRVFUNC XSTATUS DECODER_FACTORY_INTL_UpdateResourceInstance(_in_ RCM_RESOURCE_UPDATE_INFO*         p_update_info,
                                                            _out_ RCM_RESOURCE_USES_ASSIGNMENT*    p_conf_info)
{
   XDEBUG_DEFINE_FUNC(DECODER_FACTORY_INTL_UpdateResourceInstance)

   XSTATUS              stat = X_OK;
   ARRAY_LIST_HANDLE    elem_handle;
   DECODER_INSTANCE*    p_decoder;

   switch(p_update_info->event)
   {
      case E_RCM_RESOURCE_UPDATE_EVENT_DISABLED:
         stat = AL_GetHandleByElem(&gstDecoderFactory.instances_list, &RF_AL_FILTER_FUNC, &(p_update_info->resource_identifier), &elem_handle);
         XERR_AB(stat == X_OK);

         stat = AL_GET_ELEM(&gstDecoderFactory.instances_list, elem_handle, &p_decoder);
         p_decoder->generic_info.is_enable = XFALSE;

         XDEBUG_LOW_REPORT_1(0u, "Decoder instance %d is now disable", p_update_info->resource_identifier.instance_id);
         break;

      case E_RCM_RESOURCE_UPDATE_EVENT_ENABLED:
         /* Enable the next available decoder instance */
         stat = AL_GetHandleByElem(&gstDecoderFactory.instances_list, &RF_AL_FILTER_FUNC, &(p_update_info->resource_identifier), &elem_handle);
         XERR_AB(stat == X_OK);

         stat = AL_GET_ELEM(&gstDecoderFactory.instances_list, elem_handle, &p_decoder);
         p_decoder->generic_info.is_enable = XTRUE;
		 p_decoder->decoder_group = p_update_info->specific_info.decoder_info.decoder_group;

         XDEBUG_LOW_REPORT_1(0u, "Decoder instance %d is now enable", p_update_info->resource_identifier.instance_id);
         break;

      case E_RCM_RESOURCE_UPDATE_EVENT_UNDEF:
      case E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD:
      case E_RCM_RESOURCE_UPDATE_EVENT_LAST:
         XDEBUG_ASSERT_ZERO("Incorrect event in decoder update resource context");
   }

   // XDEBUG_ASSERT_ZERO("No updates for decoder");
   XDEBUG_EXIT_POINT;
   return stat;
}

/*=================== End Of Implementation of Virtual Functions =========== */


