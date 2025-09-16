/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Item manager manages the pool of items, i.e. it is in charge of
   allocating de-allocating and finding Items.


  ===========================================================================
  VSS file:    $Workfile: srcpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef ITEM_MGR_HPP
#define ITEM_MGR_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "item.hpp"
#include "ms_types.h"
#include "ms_staticlist.h"
namespace MSCPP
{

/* node in the static list that contains an item */
typedef struct _ITEM_NODE
{
    ms_staticlist_header    header;      /* used for ms_staticlist */
    ITEM                 item;
} ITEM_NODE;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*used in order to match between http callback and its item. used in item_mgr   */
struct NET_CALLBACK_INFO
{
    XULONG cm_id;
    int http_callback_identifier; 
};

/* item_mgr object */
class ITEM_MGR 
{
public:

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
static MS_STATUS InitMemory(void);
/*!<
  \Description: Declares memory needed for the item manager
  \Parameters:
  \-  :
  \Returns: MS_STATUS_OK or else otherwise
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS Init(void);
/*!<
  \Description: Initializes the item manager
  \Parameters:
  \-  :
  \Returns: MS_STATUS_OK
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS NewItem(_out_ ITEM  **pp_item);
/*!<
  \Description: Allocates a new item.
  \Parameters:
  \- pp_item : Will point to the newly created item.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS DeleteItem(_in_ ITEM	*p_item);
/*!<
  \Description: Delete the given item and free resources.
  \Parameters:
  \- item_id : Pointer to the item to be deleted
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

#ifdef ENABLE_PVR
/*===========================================================================*/
static ITEM *GetItemByMDContext(_in_  META_CONTEXT	meta_context);
/*!<
  \Description: Returns the item for the submitted metadata context handle
  \Parameters:
  \- meta_context : metadata context handle.
  \Returns: pointer to the Item if such exists, XNULL otherwise
  \*===========================================================================*/
#endif /* ENABLE_PVR */


/*===========================================================================*/
static ITEM *GetItemByCMcon(_in_ XULONG cm_connection);
/*!<
  \Description: Finds an Item by comparing item cm_connection.
  \Parameters:
  \- cm_connection : The cm_connection to compare by.
  \Returns: pointer to the Item if such exists, XNULL otherwise
  \*===========================================================================*/

static ITEM *GetPreparedItemByCMcon(_in_ XULONG cm_connection);
/*!<
  \Description: Finds an Item with the given cm con which is in prepared state.
  \Parameters:
  \- p_callback_info - cm id.
  \Returns: pointer to the Item if such exists, XNULL otherwise
  \*===========================================================================*/

static ITEM *GetPreparedItemByIPTVInputName(_in_ const char *iptv_input_dev_name);
/*!<
  \Description: Finds an Item with the given IPTVInput which is in prepared state.
  \Parameters:
  \- p_callback_info - cm id.
  \Returns: pointer to the Item if such exists, XNULL otherwise
  \*===========================================================================*/

static ITEM *GetPreparedItemByDestIdInfo(_in_ const ITEM_VARIABLE_DEST_ID_INFO dest_info);
/*!<
  \Description: Finds an Item with the given dest info which is in prepared state.
  \Parameters:
  \Returns: pointer to the Item if such exists, XNULL otherwise
  \*===========================================================================*/

#ifdef ENABLE_STREAM_TO_NETWORK

static ITEM *GetItemByCallbackInfo(NET_CALLBACK_INFO *p_callback_info);
/*!<
  \Description: Finds an Item by comparing callback info.
  \Parameters:
  \- p_callback_info - cm id and callback identifier.
  \Returns: pointer to the Item if such exists, XNULL otherwise
  \*===========================================================================*/

#endif
/*===========================================================================*/
static ITEM *GetItemByChunkInputName(_in_ const char *chunk_input_dev_name);
/*!<
  \Description: Finds an Item by comparing item chunk input device name.
  \Parameters:
  \- chunk_input_dev_name : The chunk_input_dev_name to compare by.
  \Returns: pointer to the Item if such exists, XNULL otherwise
  \*===========================================================================*/

/*===========================================================================*/
static ITEM *GetItemByDemuxOutputName(_in_  const char *demux_output_dev_name);
/*!<
  \Description: Finds an Item by comparing item demux output device name.
  \Parameters:
  \- demux_output_dev_name : The demux_output_dev_name to compare by.
  \Returns: pointer to the Item if such exists, XNULL otherwise
  \*===========================================================================*/

/*===========================================================================*/
static ITEM *GetItemByXcon(_in_ XCONNECTION	xcon);
/*!<
  \Description: Finds an Item by comparing item xconnections.
  \Parameters:
  \- xcon : The xconnection to compare by.
  \Returns: pointer to the Item if such exists, XNULL otherwise
  \*===========================================================================*/


/*===========================================================================*/
static MS_STATUS Term(void);
/*!<
  \Description: Terminates the item manager
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

private:


/*****************************************************************************\
\Variables
\*****************************************************************************/

/* static list of items */
    static ms_staticlist m_itemList;

/* maximum number of items allowed in all the media streamer (in total) */
    static XLONG m_maxItems;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
static XULONG ItemsBufferSize(void);

static unsigned char CompareMD(_in_ const void *p_void_meta_context,
                                _in_ const void *p_void_item);

static unsigned char CompareXcon(_in_ const void *p_void_xcon,
                                  _in_  const void *p_void_item);

static unsigned char CompareCMcon(_in_ const void *p_void_cmcon,
                                  _in_  const void *p_void_item_node);

static unsigned char CompareCallbackInfo(_in_ const void *p_void_net_callback_info,
					    _in_  const void *p_void_item_node);

static unsigned char CompareChunkInputName(_in_ const void *p_void_chunk_input_name,
					      _in_ const void *p_void_item_node);

static unsigned char CompareDemuxOutputName(_in_ const void *p_void_demux_output_name,
					    _in_ const void *p_void_item_node);

static unsigned char CompareCMconAndPrepareState(_in_ const void *p_void_cmcon,
						 _in_  const void *p_void_item_node);

static unsigned char CompareIPTVInputAndPrepareState(_in_ const void *p_void_iptv_input_name,
						     _in_  const void *p_void_item_node);

static unsigned char CompareDestIdInfoAndPrepareState(_in_ const void *p_void_dest_info,
						      _in_  const void *p_void_item_node);
};

};
#endif /* ITEM_MGR_HPP */
