#include "string.h"
#ifdef MH_CORE_4_0_TTXT
#include "fusion2core.h"
#endif

#include "cappres_friend.h"
#include "cappres_magazine_driver.h"
#include "cappres_magazine.h"

#ifdef MH_CORE_4_0_TTXT
#include "coretask.h"
extern SYSTEMUTIL_CTX_Context     cappres_player_systemutil_context; 
extern SYSTEMUTIL_THR_Mutex_t cappres_driver_mutex;
#endif


static int32_t myKeyCompareFunc(const void *ref_entry_node, const void *curr_entry_node)
{
  int32_t   result;
  
  result = (int32_t)((uint32_t) ref_entry_node - (uint32_t) curr_entry_node);
  return result;
}

static void nodeFreeProcessFunc (SYSTEMUTIL_RBTREE_Tree_t tree,SYSTEMUTIL_RBTREE_Node_t node,void *user_data)
{
    void*  data;

    data = SYSTEMUTIL_RBTREE_NodeGet(node);
    if (data!= NULL) { (void)CAPPRES_Free(data);}
    (void) tree;
    (void) user_data;
    return;
}

static uint8_t  current_displayed_mag = 0U;
static uint8_t  current_displayed_page = 0U;

static void nodeDisplayProcessFunc (SYSTEMUTIL_RBTREE_Tree_t tree,SYSTEMUTIL_RBTREE_Node_t node,void *user_data)
{
    void*                         data;
    CAPPRES_DRIVER_PAGE           page;

    data = SYSTEMUTIL_RBTREE_NodeGet(node);
    if (data!= NULL) {
       page = (CAPPRES_DRIVER_PAGE) data;
       if(current_displayed_mag!=page->page.header.magazine_number)
       {
        current_displayed_mag=page->page.header.magazine_number;
       }
       if(current_displayed_page!=page->page.header.page_number)
       {
        current_displayed_page=page->page.header.page_number;
       }
    }
    (void) tree;
    (void) user_data;
    return;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_Create (CAPPRES_TTX_Driver    *aDriver)
{
  SYSTEM_STATUS         status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  CAPPRES_TTX_Driver    driver;
  CWB_Error             errorCWB;
   
   
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_Create");

  *aDriver= NULL;
  
#ifdef MH_CORE_4_0_TTXT
  status = SYSTEMUTIL_THR_MutexInit(&cappres_driver_mutex, NULL, NULL);

  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
   CAPPRES_PRINT_E(("Can't Init Driver Mutex \n"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
   return status;
  }
#endif
  
  driver = (CAPPRES_TTX_Driver)CAPPRES_Alloc(sizeof(struct CAPPRES_TTX_Driver_Tag));
  
  if (driver == NULL)
  {
   CAPPRES_PRINT_E(("Can't allocate a teletext magazine driver\n"));
   status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
   return status;
  }

  (void)memset(driver, 0, sizeof(struct CAPPRES_TTX_Driver_Tag));
  
  CWB_ARRAY_RAZ(driver->requestArray);
  errorCWB = CWB_arrayInitialize ((CWB_ArrayId)driver->requestArray, (Int32)sizeof (struct CAPPRES_TTX_Request_Tag), (Int32)NB_MAXIMUM_REQUEST);
  if(errorCWB != CWB_SUCCESS)
  {
    CAPPRES_PRINT_E(("Can't initialize driver requestArrray\n"));
    (void) CAPPRES_Free(driver);
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    return status;
  }

  status = CAPPRES_EVENTBUFFER_Create(&driver->eventBuffer);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create driver event buffer\n"));
    (void) CWB_arrayDelete(driver->requestArray);
    (void) CAPPRES_Free(driver);
    return status;
  }
  
#ifdef MH_CORE_4_0_TTXT
  driver->eventBuffer = TTXT_EV_QUEUE;
 #if defined(TTXT_MAX_PAGES_TO_CACHE)
     status = SYSTEMUTIL_RBTREE_Create(&driver->pageCache,cappres_player_systemutil_context,(uint32_t)TTXT_MAX_PAGES_TO_CACHE,myKeyCompareFunc);
 #else
     status = SYSTEMUTIL_RBTREE_Create(&driver->pageCache,cappres_player_systemutil_context,(uint32_t)TTXT_DEFAULT_MAX_PAGES_TO_CACHE,myKeyCompareFunc);
 #endif
#else
  status = SYSTEMUTIL_RBTREE_Create(&driver->pageCache,cappres_player_systemutil_context,(uint32_t)g_cappresConfig.MagCacheSize /*SYSTEMUTIL_RBTREE_NODECOUNTER_T_MAX*/,myKeyCompareFunc);
#endif
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't create the driver cache tree\n"));
    (void) CAPPRES_EVENTBUFFER_Destroy(driver->eventBuffer);
    (void) CWB_arrayDelete(driver->requestArray);
    (void) CAPPRES_Free(driver);
    return status;
  }

  status = SYSTEMUTIL_RBTREE_AllowDupes(driver->pageCache); /*in order to have the same key for a page and each subpages*/
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't allow duplicate keys to the driver cache tree\n"));
	(void) SYSTEMUTIL_RBTREE_Destroy(driver->pageCache);
    (void) CAPPRES_EVENTBUFFER_Destroy(driver->eventBuffer);
    (void) CWB_arrayDelete(driver->requestArray);
    (void) CAPPRES_Free(driver);
    return status;
  }

  (void) initDriverCurrentPages();

  driver->isStarted  =  false;
  driver->withStreamHandle = false;
  driver->serialPrevMagazine    = CAPPRES_INVALID_MAGAZINE;

  *aDriver = driver;
  
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_Create");

  return status;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_Term (CAPPRES_TTX_Driver    aDriver)
{
  SYSTEM_STATUS         status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  int32_t               insertionIndex = (int32_t)CWB_ARRAY_LENGTH(aDriver->requestArray);
  CWB_Error             errorCWB;
  CAPPRES_TTX_Request   request;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_Term");

  if (aDriver == NULL)
  {return status;}

  if (aDriver->isStarted)
  {
    status = CAPPRES_DRIVER_Stop(aDriver);
  }

  (void) SYSTEMUTIL_RBTREE_Process(aDriver->pageCache,NULL,nodeFreeProcessFunc);
  (void) SYSTEMUTIL_RBTREE_RemoveAndDestroyNodes(aDriver->pageCache);
  (void) SYSTEMUTIL_RBTREE_Destroy(aDriver->pageCache);
  
  while(insertionIndex > 1)
   {
    errorCWB = CWB_arrayGetElt(aDriver->requestArray, insertionIndex - 1, (void **)&request);
    if(errorCWB == CWB_SUCCESS)
    {
      (void)CWB_arrayRemoveElt (aDriver->requestArray, insertionIndex - 1);
    }
    insertionIndex--;
   }
   
  (void) CWB_arrayDelete(aDriver->requestArray);
  (void) CAPPRES_EVENTBUFFER_Destroy(aDriver->eventBuffer);


  (void) CAPPRES_Free(aDriver);

#ifdef MH_CORE_4_0_TTXT
  (void) SYSTEMUTIL_THR_MutexDestroy(&cappres_driver_mutex);
#endif
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_Term");

  return status;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_DisplayCache (CAPPRES_TTX_Driver    aDriver)
{
  SYSTEM_STATUS         status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_DisplayCache");

  if (aDriver == NULL)
  {return status;}


  (void) SYSTEMUTIL_RBTREE_Process(aDriver->pageCache,NULL,nodeDisplayProcessFunc);

  (void)aDriver;
  
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_DisplayCache");

  return status;
}
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_FlushCache (CAPPRES_TTX_Driver    aDriver)
{
  SYSTEM_STATUS         status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;


  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_Term");

  if (aDriver == NULL)
  {return status;}

 /*Free the page cache*/
  (void) SYSTEMUTIL_RBTREE_Process(aDriver->pageCache,NULL,nodeFreeProcessFunc);
  (void) SYSTEMUTIL_RBTREE_RemoveAndDestroyNodes(aDriver->pageCache);
  (void) SYSTEMUTIL_RBTREE_Destroy(aDriver->pageCache);

  /*Recreate the Cache*/
#ifdef MH_CORE_4_0_TTXT
 #if defined(TTXT_MAX_PAGES_TO_CACHE)
    status = SYSTEMUTIL_RBTREE_Create(&aDriver->pageCache,cappres_player_systemutil_context,(uint32_t)TTXT_MAX_PAGES_TO_CACHE,myKeyCompareFunc);
 #else
    status = SYSTEMUTIL_RBTREE_Create(&aDriver->pageCache,cappres_player_systemutil_context,(uint32_t)TTXT_DEFAULT_MAX_PAGES_TO_CACHE,myKeyCompareFunc);
 #endif
#else
  status = SYSTEMUTIL_RBTREE_Create(&aDriver->pageCache,cappres_player_systemutil_context,(uint32_t)SYSTEMUTIL_RBTREE_NODECOUNTER_T_MAX,myKeyCompareFunc);
#endif
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't re-create the driver cache tree\n"));
    return status;
  }
  status = SYSTEMUTIL_RBTREE_AllowDupes(aDriver->pageCache);
  if (!(SYSTEM_STATUS_IS_OK (status)))
  {
    CAPPRES_PRINT_E(("Can't allow duplicate keys to the driver cache tree\n"));
    return status;
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_Term");

  return status;
}

/*---------------------------------------------------------------------------*/
static void  CAPPRES_Driver_Callback( uint8_t                   *anAddr,
                                      uint32_t                  aSize,
                                      ClockValue                aCurrent_STC,
                                      CAPPROC_CLIENT_COOKIE     aClient_cookie,
                                      CAPPROC_DELIVER_FLAGS     anAux_data)
{

  CAPPRES_TTX_Driver    driver  = (CAPPRES_TTX_Driver)aClient_cookie;
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_Driver_Callback");

  driver->stc =  aCurrent_STC;
  
  if (!anAddr)
  {
    CAPPRES_PRINT_E(("No valid PES\n"));
    return;
  }
  else
  {
    if (aSize > (uint32_t)0)
    {
      CAPPRES_PRINT_I(("Push a PES\n"));
      (void)CAPPRES_DRIVER_SendPes(driver,anAddr,anAddr+aSize);
    }
    else
    {
      CAPPRES_PRINT_E(("Bad buffer in PES filtering\n"));
    }
  }

  (void)anAddr;

  CAPPRES_PRINT_FN_EXIT("CAPPRES_Driver_Callback");

  return;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_Play (CAPPRES_TTX_Driver    aDriver)
{
  SYSTEM_STATUS     status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_Play");
  
  if ( aDriver->withStreamHandle)
  {
    CAPPRES_PRINT_I(("Enable CAPPROC PES Delivery\n"));
    status = CAPPROC_DELIVER_EnableCaptionDelivery(aDriver->streamHandle,CAPPRES_Driver_Callback,(CAPPROC_CLIENT_COOKIE) aDriver,&aDriver->capprocID);
  }
  
  aDriver->isStarted  = true;
  
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_Play");
  
  return status;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_Stop (CAPPRES_TTX_Driver   aDriver)
{
  SYSTEM_STATUS     status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_stop");

  if ( aDriver->withStreamHandle)
  {
    CAPPRES_PRINT_I(("Disable CAPPROC PES Delivery\n"));
    status = CAPPROC_DELIVER_DisableCaptionDelivery(aDriver->capprocID);
  }
  
  aDriver->isStarted  = false;
  
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_stop");

  return status;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_SetRequest ( CAPPRES_TTX_Driver   aDriver,
                                          uint32_t             request_tag,
                                          uint8_t              request_flags,
                                          uint8_t              magazine_number,
                                          uint8_t              page_number,
                                          uint16_t             page_subcode,
                                          uint32_t             packet_mask,
                                          int                  type)
{
 SYSTEM_STATUS         status  = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
 struct CAPPRES_TTX_Request_Tag   request;
 CWB_Error             errorCWB;
 void*                 data;
 CAPPRES_Event         event;

 
 CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_SetRequest");

 if (aDriver == NULL)
 {
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
  return status;
 }

 if ( (magazine_number == (uint8_t)0) &&  (page_number== (uint8_t)0) && (type == (int)PAGE) )
 {
   return status;
 }

 request.type          = type;
 request.pageNbr       = (int32_t)page_number;
 request.magNbr        = (int32_t)magazine_number;
 request.requestTag    = (int32_t)request_tag;
  if ( magazine_number != (uint8_t)0)
  {
  request.key           = (uint32_t)(((uint32_t)magazine_number << (uint16_t)24)
                           |((uint32_t)page_number << (uint16_t)16) );
  }
  else
  {
  request.key           = (uint32_t)(((uint32_t)8 << (uint16_t)24)
                           |((uint32_t)page_number << (uint16_t)16) );

  }

  errorCWB = CWB_arrayAddElt(aDriver->requestArray, &request);
 if(errorCWB != CWB_SUCCESS)
 {
    CAPPRES_PRINT_E(("Can't add request to the driver request array"));
    status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
 }

 /*check if there is already a request concerning this page then send it to the driver*/
 {
    void *key,*next_key;
     SYSTEMUTIL_RBTREE_Node_t  n,start,end;
    int   i;

     key = (void *)request.key;
     start = SYSTEMUTIL_RBTREE_LowerBound(aDriver->pageCache, key);

    next_key = (void*)((((uint32_t)request.key >> 16U) + 1U)<<16U);
    end = SYSTEMUTIL_RBTREE_LowerBound(aDriver->pageCache, next_key);

    for (n = start,i=0; n != end; i++,n = SYSTEMUTIL_RBTREE_Next(aDriver->pageCache, n))
    {

    data = SYSTEMUTIL_RBTREE_NodeGet(n);
    if (data != NULL)
    {
    CAPPRES_DRIVER_PAGE page;
    page = (CAPPRES_DRIVER_PAGE)data;

    switch(request.type)
    {
      case PAGE:
      /*Don't send the page for display if the page is subtitle page as the cached page will be stale.
        Subtitle pages are cached only to handle update pages indicated through C4 and C8*/
      if(!((page->page.header.control_flags) & (uint16_t)0x0020))
      {
          event.type = (int)CAPPRES_MAG_NEW_PAGE;
          event.data = (CAPPRES_DRIVER_PAGE)CAPPRES_Alloc(sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
          if(event.data != NULL)
          {
            page->consulted++;
            if (i!=0)
            {
              page->displaySubpage=0U;
            }
            else
            {
              page->displaySubpage=1U;
            }

            (void)memcpy(event.data,page,sizeof(struct CAPPRES_DRIVER_PAGE_Tag));
            status = CAPPRES_EVENTBUFFER_PostEvent(aDriver->eventBuffer,&event);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                CAPPRES_Free(event.data);
            }
          }
          else
          {
            status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
          }
      }
      break;

      case PACKET_0:
      event.type = (int)CAPPRES_MAG_NEW_PACKET;
      event.data = (CAPPRES_DRIVER_Packet_X0)CAPPRES_Alloc(sizeof(struct CAPPRES_DRIVER_PACKET_X0_Tag));
      if(event.data != NULL)
      {
        memcpy(event.data,data,sizeof(struct CAPPRES_DRIVER_PACKET_X0_Tag));
        status = CAPPRES_EVENTBUFFER_PostEvent(aDriver->eventBuffer,&event);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            CAPPRES_Free(event.data);
        }
      }
      else
      {
        status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
      }
      break;

      case PACKET_8_30:
      event.type = (int)CAPPRES_MAG_NEW_PACKET;
      event.data=(CAPPRES_DRIVER_Packet_8_30)CAPPRES_Alloc(sizeof(struct CAPPRES_DRIVER_PACKET_8_30_Tag));
      if(event.data != NULL)
      {
        memcpy(event.data,data,sizeof(struct CAPPRES_DRIVER_PACKET_8_30_Tag));
        status = CAPPRES_EVENTBUFFER_PostEvent(aDriver->eventBuffer,&event);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            CAPPRES_Free(event.data);
        }
      }
      else
      {
        status = CAPPRES_TELETEXT_MAGAZINE_STATUS_MEMORY;
      }
      break;

      default:  CAPPRES_PRINT_I(("Send Page : bad event type"));
              return  CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
    }
   }
  }
 }
 CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_SetRequest");
 
 return status;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_ClearRequest ( CAPPRES_TTX_Driver   aDriver,
                                            uint32_t             request_tag)
{
 SYSTEM_STATUS         status         = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
 int32_t               insertionIndex = (int32_t)CWB_ARRAY_LENGTH(aDriver->requestArray);
 CWB_Error             errorCWB;
 CAPPRES_TTX_Request              request = NULL;
 bool                  found  = false;
 
 CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_ClearRequest");

 if (aDriver == NULL)
 {
  status = CAPPRES_TELETEXT_MAGAZINE_STATUS_ERROR;
  return status;
 }
 
 while(insertionIndex > 0)
 {
  errorCWB = CWB_arrayGetElt(aDriver->requestArray, insertionIndex - 1, (void **)&request);
  if(errorCWB == CWB_SUCCESS)
  {
    if((uint32_t)request->requestTag == request_tag)
    {
      /* Insertion index is good */
      found = true;
      break;
    }
  }
  insertionIndex--;
 }

 if (found)
 {
  errorCWB = CWB_arrayRemoveElt (aDriver->requestArray, insertionIndex - 1);
 }
 
 CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_ClearRequest");

 return status;
}
SYSTEM_STATUS CAPPRES_DRIVER_PageFree ( uint32_t type, uint32_t ptr_data );
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_PageFree ( uint32_t type, uint32_t ptr_data )
{
 SYSTEM_STATUS         status  = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;

 CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_PageFree");

 (void)CAPPRES_Free((uint32_t*)ptr_data);

 CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_PageFree");

 return status;
}
SYSTEM_STATUS CAPPRES_DRIVER_GetData ( uint32_t type,uint32_t ptr_address_buf,uint32_t *ptr_buff_page );
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS CAPPRES_DRIVER_GetData ( uint32_t type,
                                       uint32_t ptr_address_buf,
                                       uint32_t *ptr_buff_page )
{
  SYSTEM_STATUS         status  = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_DRIVER_GetData");

  switch(type)
  {
    case PAGE         : memcpy((void *)ptr_buff_page, (void *)ptr_address_buf, sizeof(CAPPRES_DRIVER_PAGE));   break;
    case PACKET_0     : memcpy((void *)ptr_buff_page, (void *)ptr_address_buf, sizeof(CAPPRES_DRIVER_PACKET_X0));  break;
    case PACKET_8_30  : memcpy((void *)ptr_buff_page, (void *)ptr_address_buf, sizeof(CAPPRES_DRIVER_PACKET_8_30)); break;
    default:break;
  }
  
  CAPPRES_PRINT_FN_EXIT("CAPPRES_DRIVER_GetData");

  return status;
}
                                        
/*---------------------------------------------------------------------------*/
bool CheckForDisplayableSubPage(CAPPRES_DRIVER_page_data *pagedata)
{
    bool disp_subpage  = false;
    uint8_t remainder;

    remainder = (pagedata->page.header.page_subcode)%0x10;

    if(remainder <= 9)
    {
        disp_subpage = true;
    }

    return disp_subpage;
}

/*---------------------------------------------------------------------------*/
void *CAPPRES_DRIVER_GetPrevSubPageData( CAPPRES_TTX_Driver   aDriver,
                                         uint16_t             page_number,
                                         uint16_t             page_subcode)
{
    uint32_t curr_key,prev_key;
    SYSTEMUTIL_RBTREE_Node_t  curr_node, prev_node;
    CAPPRES_DRIVER_page_data *node_data = NULL;
    uint8_t magzine,page_no;
    bool jump_out;
    unsigned int subpage = HIGHEST_DISPLAYABLE_SUB_PAGE;

    if (aDriver != NULL)
    {
        magzine = page_number/100;
        page_no = page_number%100;

        curr_key = (uint32_t)(((uint32_t)magzine << (uint16_t)24)
                              |((uint32_t)page_no << (uint16_t)16)
                              |(uint32_t)page_subcode);

        curr_node = SYSTEMUTIL_RBTREE_UpperBound(aDriver->pageCache, (void *)curr_key);

        /* prev_node should be node with lowest subpage of requested page present in cache */
        prev_key = (uint32_t)(((uint32_t)magzine << (uint16_t)24)
                              |((uint32_t)page_no << (uint16_t)16));

        prev_node = SYSTEMUTIL_RBTREE_LowerBound(aDriver->pageCache, (void *)prev_key);

        if(prev_node != NULL)
        {
            prev_key = (uint32_t)SYSTEMUTIL_RBTREE_NodeGetKey(prev_node);
        }

        if(curr_node != prev_node)
        {
            if(curr_node != NULL)
            {
                curr_key = (uint32_t)SYSTEMUTIL_RBTREE_NodeGetKey(curr_node);
            }

            /*
              currnode should be the node with highest subpage of requested page
                1)if there is no node with key less than curr_key ie there is no
                  page/subpage in cache less than requested sub page.
                2)if curr_key is less than prev_key ie page number of curr_node
                  is less than requested page.
             */
            if(((curr_node == NULL)&&(prev_node != NULL))
               ||(prev_key > curr_key))
            {
                curr_key = (uint32_t)(((uint32_t)magzine << (uint16_t)24)
                                      |((uint32_t)page_no << (uint16_t)16)
                                      |(uint32_t)subpage);

                curr_node = SYSTEMUTIL_RBTREE_UpperBound(aDriver->pageCache, (void *)curr_key);
            }
        }

        do
        {
            node_data = NULL;
            jump_out = true;

            if(curr_node != NULL)
            {
                node_data = SYSTEMUTIL_RBTREE_NodeGet(curr_node);

                /* Page should be of requested page number and magazine */
                if((node_data != NULL)
                   &&(node_data->page.header.page_number == page_no)
                   &&(node_data->page.header.magazine_number%8 == magzine%8))
                {
                    /* Hexadecimal subpage number with last digit between 
                       0x0 to 0x9 are displayable  subpages */
                    if(false == CheckForDisplayableSubPage(node_data))
                    {
                        jump_out = false;
                    }
                }
                else
                {
                    node_data = NULL;
                }
            }

            if(jump_out == true)
            {
                break;
            }

            curr_node = SYSTEMUTIL_RBTREE_Prev(aDriver->pageCache, curr_node);
            if(curr_node != NULL)
            {
                curr_key = (uint32_t)SYSTEMUTIL_RBTREE_NodeGetKey(curr_node);
            }
        }while(prev_key <= curr_key);
    }

    return node_data;
}

/*---------------------------------------------------------------------------*/
void *CAPPRES_DRIVER_GetNextSubPageData( CAPPRES_TTX_Driver   aDriver,
                                         uint16_t             page_number,
                                         uint16_t             page_subcode)
{
    uint32_t curr_key,end_key;
    SYSTEMUTIL_RBTREE_Node_t  curr_node, end_node;
    CAPPRES_DRIVER_page_data *node_data = NULL;
    unsigned char magzine,page_no;
    bool jump_out;
    unsigned int subpage = HIGHEST_DISPLAYABLE_SUB_PAGE;

    if (aDriver != NULL)
    {
        magzine = page_number/100;
        page_no = page_number%100;

        curr_key = (uint32_t)(((uint32_t)magzine << (uint16_t)24)
                              |((uint32_t)page_no << (uint16_t)16)
                              |(uint32_t)page_subcode);

        curr_node = SYSTEMUTIL_RBTREE_LowerBound(aDriver->pageCache, (void *)curr_key);

        /* End node should be node with highest subpage of requested page present in cache */
        end_key = (uint32_t)(((uint32_t)magzine << (uint16_t)24)
                             |((uint32_t)page_no << (uint16_t)16)
                             |(uint32_t)subpage);

        end_node = SYSTEMUTIL_RBTREE_UpperBound(aDriver->pageCache, (void *)end_key);

        if(end_node != NULL)
        {
            end_key = (uint32_t)SYSTEMUTIL_RBTREE_NodeGetKey(end_node);
        }

        if(curr_node != end_node)
        {
            if(curr_node != NULL)
            {
                curr_key = (uint32_t)SYSTEMUTIL_RBTREE_NodeGetKey(curr_node);
            }
            /*
               curr_node should be the node with lowest subpage of requested page
               1)if there is no node with key greater than curr_key i.e there is 
                 no page/subpage in cache greater than requested sub page.
               2)if curr_key is greater than end_key i.e page number of curr_node 
                 is greater than requested page.
             */
            if(((curr_node == NULL)&&(end_node != NULL))
               ||(end_key < curr_key))
            {
                curr_key = (uint32_t)(((uint32_t)magzine << (uint16_t)24)
                                      |((uint32_t)page_no << (uint16_t)16));

                curr_node = SYSTEMUTIL_RBTREE_LowerBound(aDriver->pageCache, (void *)curr_key);
            }
        }

        do
        {
            node_data = NULL;
            jump_out = true;

            if(curr_node != NULL)
            {
                node_data = SYSTEMUTIL_RBTREE_NodeGet(curr_node);

                /* Page should be of requested page number and magazine */
                if((node_data != NULL)
                   &&(node_data->page.header.page_number == page_no)
                   &&(node_data->page.header.magazine_number%8 == magzine%8))
                {
                    /* Hexadecimal subpage number with last digit between 
                       0x0 to 0x9 are displayable subpages */
                    if(false == CheckForDisplayableSubPage(node_data))
                    {
                        jump_out = false;
                    }
                }
                else
                {
                    node_data = NULL;
                }
            }

            if(jump_out == true)
            {
                break;
            }

            curr_node = SYSTEMUTIL_RBTREE_Next(aDriver->pageCache, curr_node);
            if(curr_node != NULL)
            {
                curr_key = (uint32_t)SYSTEMUTIL_RBTREE_NodeGetKey(curr_node);
            }
        }while(curr_key <= end_key);
    }

    return node_data;
}

