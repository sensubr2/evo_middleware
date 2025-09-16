/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

    ===========================================================================
    \Implementation details:
    ===========================================================================
    VSS file:    $Workfile: $    $Revision: $
    VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
extern "C"
{
#include "meta_def.h"
#include "ms_xdebug.h"
#include "ms_staticlist.h"
}
#include "item_mgr.hpp"
extern "C"
{
#include "config_mgr.h"
}
#include "memory_mgr.hpp"
#include "item.hpp"

using namespace MSCPP;

/*****************************************************************************\
Definitions
\*****************************************************************************/

#define CAST_ITEM_TO_ITEM_NODE(p_item) \
    ((ITEM_NODE*) (((char*)(p_item))-sizeof(ms_staticlist_header)))

/*****************************************************************************\
\Constants
\*****************************************************************************/

ms_staticlist  ITEM_MGR::m_itemList= {XNULL, 0, 0};
XLONG          ITEM_MGR::m_maxItems;

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_item_mgr_FILE_ID, "ITEM_MGR");
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS ITEM_MGR::InitMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ITEM_MGR_InitMemory");
    MS_STATUS    ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("in initmemory");

    /* load m_maxItems */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxItems",
					     &m_maxItems);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_maxItems >= 0);

    /* declare needed memory for the static list holding the items */
    ms_status = MEMORY_MGR::DeclareNeededMemory(ItemsBufferSize(), 1);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* ask item to declare the memory it will need for his objects */
    ITEM::DeclareMemory();


XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS ITEM_MGR::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ITEM_MGR_Init");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("allocating items' static list. max items %d.", m_maxItems);

    /* fill the static_list's detail and allocate its memory */
    m_itemList.bufBegin = MEMORY_MGR::malloc(ItemsBufferSize());
    m_itemList.elementSize = sizeof(ITEM_NODE);
    m_itemList.numElements = (unsigned short)m_maxItems;

    if(m_itemList.bufBegin == XNULL)
    {
        MS_ASSERT_ZERO("Failed to allocate memory for item manager");
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }
    /* initialize list of items */
    ms_staticlist_init(&m_itemList, ItemsBufferSize());

    /* init item module */
    ms_status = ITEM::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

//    m_itemList = {XNULL, 0, 0};
    m_maxItems=-1;

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS ITEM_MGR::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ITEM_MGR_Term");

    MS_STATUS ms_status = MS_STATUS_OK;

    if(!ms_staticlist_isEmpty(&m_itemList))
    {
	XDEBUG_ERR1_0("ITEM_MGR_Term called whilst m_itemList is not empty");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    MEMORY_MGR::free(m_itemList.bufBegin);

    /* terminate the item */
    ITEM::Term();

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
XULONG ITEM_MGR::ItemsBufferSize(void)
/*!<
  \Description: returns the size (in bytes) of the buffer which is sotring the
  items.
  \Returns: the size (in bytes) of the items' buffer (the SIZE not the length)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ItemsBufferSize");

    MS_ASSERT(m_maxItems >= 0);

    /* array length is m_maxItems+1 because of static_list implementation */
    return ((m_maxItems+1) * sizeof(ITEM_NODE));
}



/*===========================================================================*/
MS_STATUS ITEM_MGR::NewItem(_out_ ITEM       **pp_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ITEM_MGR_NewItem");

    MS_STATUS  ms_status = MS_STATUS_OK;
    ITEM_NODE *p_node;

    p_node = (ITEM_NODE*)ms_staticlist_addFirst(&m_itemList, XNULL);

    if (p_node == XNULL)  /* couldn't allocate another item */
    {
        XDEBUG_ERR1_0("Can't create new item\n");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    *pp_item = &p_node->item;

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE3_1("OUT *pp_item = 0x%x\n", (XULONG)*pp_item);
    return ms_status;
}


/*===========================================================================*/
MS_STATUS ITEM_MGR::DeleteItem(_in_ ITEM  *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ITEM_MGR_DeleteItem");
    MS_STATUS  ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("_in_ p_item\n", p_item);

    ms_staticlist_remove(&m_itemList, (void*)CAST_ITEM_TO_ITEM_NODE(p_item));

    return ms_status;
}

/*===========================================================================*/
ITEM* ITEM_MGR::GetItemByXcon(_in_ XCONNECTION  xcon)
{
    ITEM_NODE *p_node;
    p_node = (ITEM_NODE*)ms_staticlist_find(&m_itemList, &xcon, CompareXcon);
    if (p_node != NULL)
    {
	return &p_node->item;
    }
    return NULL;
}


/*===========================================================================*/
#ifdef ENABLE_PVR

ITEM* ITEM_MGR::GetItemByMDContext(_in_  META_CONTEXT  meta_context)
{
    ITEM_NODE *p_node;
    p_node = (ITEM_NODE*)ms_staticlist_find(&m_itemList, &meta_context, CompareMD);
    if (p_node != NULL)
    {
	return &p_node->item;
    }
    return NULL;
}

ITEM *ITEM_MGR::GetItemByChunkInputName(_in_  const char *chunk_input_dev_name)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ITEM_MGR_GetItemByChunkInputName");
    ITEM_NODE *p_node;
    XDEBUG_TRACE1_1("looking for item with chunk input name %s", chunk_input_dev_name);
    p_node = (ITEM_NODE*)ms_staticlist_find(&m_itemList, chunk_input_dev_name, CompareChunkInputName);
    if (p_node != XNULL)
    {
	return &p_node->item;
    }
    return NULL;
}

ITEM *ITEM_MGR::GetItemByDemuxOutputName(_in_  const char *demux_output_dev_name)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetItemByDemuxOutputName");
    ITEM_NODE *p_node;
    XDEBUG_TRACE1_1("looking for item with demux output name %s", demux_output_dev_name);
    p_node = (ITEM_NODE*)ms_staticlist_find(&m_itemList, demux_output_dev_name, CompareDemuxOutputName);
    if (p_node != XNULL)
    {
	return &p_node->item;
    }
    return NULL;
}

/*===========================================================================*/


#endif /* ENABLE_PVR */



ITEM *ITEM_MGR::GetItemByCMcon(_in_ XULONG cm_connection)
{
    ITEM_NODE *p_node;
    p_node = (ITEM_NODE*)ms_staticlist_find(&m_itemList, &cm_connection, CompareCMcon);
    if (p_node != NULL)
    {
	return &p_node->item;
    }
    return NULL;
}
ITEM *ITEM_MGR::GetPreparedItemByCMcon(_in_ XULONG cm_connection)
{
    ITEM_NODE *p_node;
    p_node = (ITEM_NODE*)ms_staticlist_find(&m_itemList, &cm_connection, CompareCMconAndPrepareState);
    if (p_node != NULL)
    {
	return &p_node->item;
    }
    return NULL;
}

ITEM *ITEM_MGR::GetPreparedItemByIPTVInputName(_in_ const char *iptv_input_dev_name)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPreparedItemByIPTVInputName");
    ITEM_NODE *p_node;
    
    XDEBUG_TRACE1_1("iptv_input_dev_name=%s",
                    iptv_input_dev_name);
    p_node = (ITEM_NODE*)ms_staticlist_find(&m_itemList, iptv_input_dev_name, CompareIPTVInputAndPrepareState);
    if (p_node != NULL)
    {
        return &p_node->item;
    }
    return NULL;
}

ITEM *ITEM_MGR::GetPreparedItemByDestIdInfo(_in_ const ITEM_VARIABLE_DEST_ID_INFO dest_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPreparedItemByDestIdInfo");
    ITEM_NODE *p_node;

    XDEBUG_TRACE1_2("dest_UDN=%s dest_displat_target=%d",
                    dest_info.dest_UDN,
		    dest_info.dest_display_target);
    p_node = (ITEM_NODE*)ms_staticlist_find(&m_itemList, &dest_info, CompareDestIdInfoAndPrepareState);
    if (p_node != NULL)
    {
        return &p_node->item;
    }
    return NULL;
}


#ifdef ENABLE_STREAM_TO_NETWORK
ITEM *ITEM_MGR::GetItemByCallbackInfo(NET_CALLBACK_INFO *p_callback_info)
{
    ITEM_NODE *p_node;
    p_node = (ITEM_NODE*)ms_staticlist_find(&m_itemList, p_callback_info, CompareCallbackInfo);
    if (p_node != NULL)
    {
	return &p_node->item;
    }
    return NULL;
}
#endif
/*********************  Private Functions    *********************************/



unsigned char ITEM_MGR::CompareCMconAndPrepareState(_in_ const void *p_void_cmcon,
						  _in_  const void *p_void_item_node)
/*!<
  \Description: Checks if given item is of given cm_connection and in prepared state
  \Parameters:
  \- cm_id : Pointer to a struct that contains the cm id and callback id
  \- p_void_item_node : Pointer to item
  \Returns: 1 if the given cmcon and  and the item's are identical and the item is prepared
  0 otherwise.
  \*---------------------------------------------------------------------------*/
    
{
    const XULONG  	*p_cmcon = (const XULONG*)p_void_cmcon;
    ITEM          *p_item = &((ITEM_NODE*)p_void_item_node)->item;
    return ((*p_cmcon == p_item->GetCMconnection()) && p_item->IsPrepared());
}


unsigned char ITEM_MGR::CompareIPTVInputAndPrepareState(_in_ const void *p_void_iptv_input_name,
							_in_  const void *p_void_item_node)
/*!<
  \Description: Checks if given item is with given IPTVInput Name and in prepared state
  \Parameters:
  \- cm_id : Pointer that contains the IPTVInput Name and callback id
  \- p_void_item_node : Pointer to item
  \Returns: 1 if the given IPTVInput and the item's are identical and the item is prepared
  0 otherwise.
  \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CompareIPTVInputAndPrepareState");
    ITEM_VARIABLE  item_var;
    const char     *iptv_input_name = (const char*)p_void_iptv_input_name;
    ITEM           *p_item          = &((ITEM_NODE*)p_void_item_node)->item;
    unsigned char  ret_value        = 0;

    XDEBUG_TRACE1_1("comparing iptv_input_name %s", iptv_input_name);
    p_item->GetVariable(E_ITEM_VAR_TYPE_IPTV_INPUT_DEV_NAME, &item_var);

    if (item_var.u.iptv_input_dev_name.iptv_input_dev_name != NULL)
    {
	XDEBUG_TRACE1_1("comparing to %s",item_var.u.iptv_input_dev_name.iptv_input_dev_name);
	if (strcmp(item_var.u.iptv_input_dev_name.iptv_input_dev_name, iptv_input_name) == 0)
	{
	    XDEBUG_TRACE1_0("string are equal");
	    ret_value = 1;
	}
    }
    return (ret_value && p_item->IsPrepared());
}

unsigned char ITEM_MGR::CompareDestIdInfoAndPrepareState(_in_ const void *p_void_dest_info,
						       _in_  const void *p_void_item_node)
/*!<
  \Description: Checks if given item is with given dest UDN and in prepared state
  \Parameters:
  \- cm_id : Pointer that contains the dest UDN and callback id
  \- p_void_item_node : Pointer to item
  \Returns: 1 if the given dest UDN and the item's are identical and the item is prepared
  0 otherwise.
  \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CompareDestIdInfoAndPrepareState");
    ITEM_VARIABLE  item_var;
    const ITEM_VARIABLE_DEST_ID_INFO dest_info  = *(const ITEM_VARIABLE_DEST_ID_INFO*)p_void_dest_info;    
    ITEM           *p_item          = &((ITEM_NODE*)p_void_item_node)->item;
    unsigned char  ret_value        = 0;

    XDEBUG_TRACE1_2("comparing dest info dest_UDN=%s dest_display_target=%d", 
		    dest_info.dest_UDN,
		    dest_info.dest_display_target);
    p_item->GetVariable(E_ITEM_VAR_TYPE_DEST_ID_INFO, &item_var);    

    if (item_var.u.dest_id_info_data.dest_UDN != NULL)
    {
        XDEBUG_TRACE1_2("comparing to dest_UDN=%s dest_display_target=%d",
			item_var.u.dest_id_info_data.dest_UDN,
			item_var.u.dest_id_info_data.dest_display_target);

        if ((strcmp(item_var.u.dest_id_info_data.dest_UDN, dest_info.dest_UDN) == 0) &&
	    (item_var.u.dest_id_info_data.dest_display_target == dest_info.dest_display_target))
        {
            XDEBUG_TRACE1_0("DEST_ID_INFO are equal");	  
	    ret_value = 1;	     
	}
    }
    return (ret_value && p_item->IsPrepared());
}



#ifdef ENABLE_STREAM_TO_NETWORK
unsigned char ITEM_MGR::CompareCallbackInfo(_in_ const void *p_void_net_callback_info,
						  _in_  const void *p_void_item_node)
/*!<
  \Description: Checks if given item is of given cm_connection and callback identifier
  \Parameters:
  \- p_void_net_callback_info : Pointer to a struct that contains the cm id and callback id
  \- p_void_item_node : Pointer to item
  \Returns: 1 if the given cmcon and callback id and the item's are identical,
  0 otherwise.
  \*---------------------------------------------------------------------------*/
{    
    const NET_CALLBACK_INFO *p_http_callback_info = (const NET_CALLBACK_INFO*)p_void_net_callback_info;
    ITEM                             *p_item = &((ITEM_NODE*)p_void_item_node)->item;
    ITEM_VARIABLE item_var;
    p_item->GetVariable(E_ITEM_VAR_TYPE_HTTP_CALLBACK_IDENTIFIER,&item_var);
    
    return ((p_http_callback_info->http_callback_identifier == item_var.u.http_callback_identifier.value) &&
	    (p_http_callback_info->cm_id == p_item->GetCMconnection()));
}
#endif

unsigned char ITEM_MGR::CompareCMcon(_in_ const void *p_void_cmcon,
                                  _in_  const void *p_void_item_node)
/*!<
  \Description: Checks if given item is of given cm_connection
  \Parameters:
  \- p_void_cmcon : Pointer to cm_connection
  \- p_void_item_node : Pointer to item
  \Returns: 1 if the given cmcon and the item's cmcon are identical,
  0 otherwise.
  \*---------------------------------------------------------------------------*/
{
    const XULONG  	*p_cmcon = (const XULONG*)p_void_cmcon;
    ITEM          *p_item = &((ITEM_NODE*)p_void_item_node)->item;

    return (*p_cmcon == p_item->GetCMconnection());
}


unsigned char ITEM_MGR::CompareMD(_in_ const void *p_void_meta_context,
                                _in_  const void *p_void_item_node)
/*!<
  \Description: Compares two items by their MD context
  \Parameters:
  \- p_keyval : Pointer to metadata context
  \- p_element : Pointer to item
  \Returns: 1 if the given MD context and the item's MD context are identical,
  0 otherwise.
  \*---------------------------------------------------------------------------*/
{
    ITEM_VARIABLE item_var;
    const META_CONTEXT 	*p_md_context = (const META_CONTEXT*)p_void_meta_context;
    ITEM    *p_item       = &((ITEM_NODE*)p_void_item_node)->item;

    p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    return (item_var.u.metadata_context.context == *p_md_context);
}

/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
unsigned char ITEM_MGR::CompareXcon(_in_ const void *p_void_xcon,
                                  _in_  const void *p_void_item_node)
/*!<
  \Description: Checks if given item is of given xcon
  \Parameters:
  \- p_void_xcon : Pointer to xconnection
  \- p_void_item_node : Pointer to item
  \Returns: 1 if the given xcon and the item's xcon are identical,
  0 otherwise.
  \*---------------------------------------------------------------------------*/
{
    const XCONNECTION  	*p_xcon = (const XCONNECTION*)p_void_xcon;
    ITEM          *p_item = &((ITEM_NODE*)p_void_item_node)->item;

    return (*p_xcon == p_item->GetXconnection());
}
unsigned char ITEM_MGR::CompareChunkInputName(_in_ const void *p_void_chunk_input_name,
					    _in_ const void *p_void_item_node)
/*!<
  \Description: Compares two items by their chunk input device name
  \Parameters:
  \- p_keyval : Pointer to chunk input device name
  \- p_element : Pointer to item
  \Returns: 1 if the given chunk input name and the item's chunk input name are identical,
  0 otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CompareChunkInputName");
    ITEM_VARIABLE  item_var;
    const char  *chunk_input_name = (const char*)p_void_chunk_input_name;
    ITEM    *p_item         = &((ITEM_NODE*)p_void_item_node)->item;
    unsigned char  ret_value   = 0;

    XDEBUG_TRACE1_1("comparing chunk_input_name %s", chunk_input_name);
    p_item->GetVariable(E_ITEM_VAR_TYPE_CHUNK_INPUT_DEV_NAME, &item_var);

    if (item_var.u.chunk_input_dev_name.chunk_input_dev_name != NULL)
    {
	XDEBUG_TRACE1_1("comparing to %s",item_var.u.chunk_input_dev_name.chunk_input_dev_name);
	if (strcmp(item_var.u.chunk_input_dev_name.chunk_input_dev_name, chunk_input_name) == 0)
	{
	    XDEBUG_TRACE1_0("string are equal");
	    ret_value = 1;
	}
    }
    return ret_value;
}

unsigned char ITEM_MGR::CompareDemuxOutputName(_in_ const void *p_void_demux_output_name,
					    _in_ const void *p_void_item_node)
/*!<
  \Description: Compares two items by their demux output device name
  \Parameters:
  \- p_keyval : Pointer to chunk input device name
  \- p_element : Pointer to item
  \Returns: 1 if the given chunk input name and the item's chunk input name are identical,
  0 otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CompareDemuxOutputName");
    ITEM_VARIABLE  item_var;
    const char  *demux_output_name = (const char*)p_void_demux_output_name;
    ITEM    *p_item         = &((ITEM_NODE*)p_void_item_node)->item;
    unsigned char  ret_value   = 0;

    XDEBUG_TRACE1_1("comparing demux output_name %s", demux_output_name);
    p_item->GetVariable(E_ITEM_VAR_TYPE_DEMUX_OUTPUT_BUFFER, &item_var);

    if (item_var.u.demux_output_buffer.demux_output_name != NULL)
    {
	XDEBUG_TRACE1_1("comparing to %s",item_var.u.demux_output_buffer.demux_output_name);
	if (strcmp(item_var.u.demux_output_buffer.demux_output_name, demux_output_name) == 0)
	{
	    XDEBUG_TRACE1_0("string are equal");
	    ret_value = 1;
	}
    }
    return ret_value;
}


