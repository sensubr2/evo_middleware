#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif

#include "cappres_horizontal_subt_TTML.h"
#include "cappres_subt_track_TTML_parser.h"

#include "cappres_horizontal_subt_common.h"

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_internal.h"
#endif

#include "cappres_friend.h"
#include "slre.h"
#include "gfx_image.h"

/* Below header files are included to get the clock value for proper subtitle sync */
#include "hditype.h"
#include "hdievent.h"
#include "pes.h"

#define TTML_NB_MAX_PAGES_BUFFER   60
#define VALUE 4U
#define PES_BUFFER_SIZE (64U *1024U * VALUE)
#define TTML_INSTANCE_COMPLETE_BUFFER_OFFSET 64U

#define starts_before(a,b) (ll_lt(((a)->page_start),((b)->page_start)))?true:false
#define starts_at(a,b) (ll_eq(((a)->page_start),((b)->page_start)))?true:false
#define starts_after(a,b) (ll_gt(((a)->page_start), ((b)->page_start)))?true:false
#define starts_after_end(a,b) (ll_ge(((a)->page_start), ((b)->page_end)))?true:false
#define starts_at_end(a,b) (ll_eq(((a)->page_start),((b)->page_end)))?true:false
#define starts_before_end(a,b) (ll_lt(((a)->page_start),((b)->page_end)))?true:false
#define ends_before(a,b) (ll_lt(((a)->page_end),((b)->page_end)))?true:false
#define ends_at(a,b) (ll_eq(((a)->page_end),((b)->page_end)))?true:false
#define ends_after(a,b) (ll_gt(((a)->page_end),((b)->page_end)))?true:false
#define ends_before_start(a,b) (ll_le(((a)->page_end),((b)->page_start)))?true:false

#define ELAPSED_TIME_LIMIT 2000
#define MAX_PCR_RETRY_TIME (300 * 1000) /* Retry for PCR will be done for a maximum of 300 ms. Reconfigure if needed */
#define DELAY_FOR_PCR_RETRY (20 * 1000)

#define PNG_IEND 0X49454e44 /*PNG end chunck's Signature*/
#define PNG_IDAT 0X49444154 /* PNG image chuck's Sinature*/
#define PNG_SIGNATURE_LENGTH_IN_BYTES 8
#define PNG_CHUNK_LENGTH_IN_BYTES 4
#define PNG_CHUNK_TYPE_LENGTH_IN_BYTES 4
#define PNG_CHUNK_CRC_LENGTH_IN_BYTES 4

#define BUFFERED_STATUS_TIMEOUT             (200u)
#define MAX_PTS_DIFF_FOR_BUFFERED_RECOVERY  (1000)
/*
it is observed that some PNG images don't have IEND chunk, that could cause a infinite loop(eventually STB crash) if the logic is
based on that chunk.

So it is better to check whether current image address is in given data range(length).
*/
#define BREAK_IF_CURR_ADDRESS_NOT_IN_RANGE(baseAddress, currentAddress, range) if((currentAddress - baseAddress) > range)\
                                                                                    break;

char f_pngSignature[PNG_SIGNATURE_LENGTH_IN_BYTES] = {137, 80, 78, 71, 13, 10, 26, 10};/*(ASCII C notation)  \211 P  N   G   \r  \n \032 \n*/

#ifdef ENABLE_TTML_SUBTITLES
extern SYSTEMUTIL_CTX_Context     cappres_player_systemutil_context;
#endif

extern uint32_t gFontColor;
extern uint32_t gFontHeight;
extern uint32_t gFontWidth;
extern int32_t gFontVertSpace;
extern uint32_t gBottomBoundry;
extern GFX_FONT_Font  gfontObject_StyleRegular;
extern bool     gTtmlUseSystemPts;

CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P  TTML_gBitmapInfo_p = NULL;


/**************************************************************************************************
extern function prototypes
**************************************************************************************************/
extern SYSTEM_STATUS CAPPRES_HORI_SUBT_process_TTML_Namespace(SYSTEMUTIL_XML_Document_t Xml_Document,
                                                                                const char *buffer);
extern uint32_t CAPPRES_ConvertPtsToMilliSeconds(Int64 val);

/**************************************************************************************************
static function prototypes
**************************************************************************************************/
static void CAPPRES_HORI_SUBT_TTML_reader_send_packet( CAPPRES_HORI_SUBT_TTML_Decoder decoder,
                                                                const unsigned char*          data,
                                                                uint32_t                           prefixlen);



static bool check_for_TTML_instance_complete(CAPPRES_HORI_SUBT_TTML_Decoder decoder);

static int CAPPRES_HORI_SUBT_TTML_reader_PageGetInsertionIndex(CWB_ArrayId aHorizontalSubtArray, Int64 start_time);
static void CAPPRES_HORI_SUBT_TTML_reader_InsertCWB(CAPPRES_HORI_SUBT_TTML_Reader reader);
static void CAPPRES_HORI_SUBT_TTML_reader_InsertImageInCWB(CAPPRES_HORI_SUBT_TTML_Reader reader);
static SYSTEM_STATUS CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(CAPPRES_TTML_Subtitle_DataTextImage imageData, bool *isDefaultRegion);

static void CAPPRES_HORI_SUBT_TTML_reader_HandleFirstPageEvent (void* aCallbackData);
static void CAPPRES_HORI_SUBT_TTML_reader_HandleTimerCBEvent (SYSTEMALARM_ALARM_HANDLE CBAlarmhandle, void* aCallbackData);
static void CAPPRES_HORI_SUBT_TTML_reader_HandleTimeOutCBEvent (SYSTEMALARM_ALARM_HANDLE CBAlarmhandle, void* aCallbackData);


static void destroy_Textlist(CAPPRES_HORI_SUBT_TTML_Page page);
static void merge_TextPages(CAPPRES_HORI_SUBT_TTML_Page page1, CAPPRES_HORI_SUBT_TTML_Page page2);
void subtitleText_free( CAPPRES_TTML_Subtitle_DataTextImage data);


static void destroy_ImageList(CAPPRES_HORI_SUBT_TTML_Page page);
void SubtitleImage_free( CAPPRES_TTML_Subtitle_DataTextImage data);
static void merge_ImagePages(CAPPRES_HORI_SUBT_TTML_Page page1, CAPPRES_HORI_SUBT_TTML_Page page2);


static void prepend(unsigned char* existing, const char* newStr,uint32_t offset);



static void draw_regionBitmaps(CAPPRES_HORI_SUBT_TTML_Decoder decoder,uint32_t regionBitmapCount,uint32_t lastIndex);

static SYSTEM_STATUS page_clone(CAPPRES_HORI_SUBT_TTML_Page clonePage, CAPPRES_HORI_SUBT_TTML_Page sourcePage);
static unsigned int convertByteArrayToInt32(uint8_t*buffer);
static bool is_big_endian(void);
static bool isImageTypePNG(uint8_t*data);
static bool areDuplicateImages(PNG_IDAT_CRC *idatCRC1, PNG_IDAT_CRC *idatCRC2);
static void extractAndUpdatePNGImageCRC(CAPPRES_TTML_Subtitle_DataTextImage imageData);
static bool hasValidpageId(CAPPRES_HORI_SUBT_TTML_Page page);
static bool arePagesSame(CAPPRES_HORI_SUBT_TTML_Page page1 , CAPPRES_HORI_SUBT_TTML_Page page2);
static void updateSMPTEImageCRC(CAPPRES_HORI_SUBT_TTML_Page page);
static SYSTEM_STATUS validatePageForDisplay(CAPPRES_HORI_SUBT_TTML_Page page, CAPPRES_HORI_SUBT_TTML_Decoder decoder);
static void removePageFromCWBArrayAndDestroy(CWB_ArrayId array, int pageIndex, CAPPRES_HORI_SUBT_TTML_Page page);

/* Below functions are added for subtitle control during pause/resume and trick play */
static void cappres_SetTimer(void* aCallbackData);
static uint32_t cappress_check_for_validpage_and_calculate_delay(CAPPRES_HORI_SUBT_TTML_Reader reader, bool *page_found );
static bool areTextPagesSame(CAPPRES_HORI_SUBT_TTML_Page newPage, CAPPRES_HORI_SUBT_TTML_Page curPage);

#if 0 //enable this for geting prints from this file
#define DIAG_DECLARE_FUNCTION(aFunctionName) printf("\nCAPPRES: Entered "); printf (aFunctionName); printf("\n")
#define DIAG_LOG_FN_ENTRY(a) printf("\n");
#define DIAG_LOG_FN_EXIT(a, b) printf("\nCAPPRES: Exit "); printf (b); printf("\n");
#define DIAG_LOG_WARN(x,y) printf("\nCAPPRES_WARN: ");printf y; printf("\n");
#define DIAG_LOG_FATAL(x,y) printf("\nCAPPRES_FATAL: ");printf y; printf("\n");
#define DIAG_LOG_INFO(x,y) printf("\nCAPPRES_INFO: ");printf y; printf("\n");
#define DIAG_LOG_ERROR(x,y) printf("\nCAPPRES_ERROR: ");printf y; printf("\n");
#endif

static void destroy_Textlist(CAPPRES_HORI_SUBT_TTML_Page page)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;

    SYSTEMUTIL_DLIST_ListNode_t node  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CAPPRES_TTML_Region_List regionData = NULL;

    CAPPRES_PRINT_FN_ENTRY(("destroy_Textlist"));

    (void)page; /*misra*/

    if((page != NULL)&& (page->textList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        node = SYSTEMUTIL_DLIST_First(page->textList);

        while (node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            regionData = (CAPPRES_TTML_Region_List)SYSTEMUTIL_DLIST_NodeGet(node);

            if(regionData)
            {
                delete_regionList_node(regionData);
            }

           node = SYSTEMUTIL_DLIST_Next(page->textList, node);
        }

        if ((status = SYSTEMUTIL_DLIST_DestroyNodes(page->textList)) != SYSTEMUTIL_STATUS_OK)
        {
          CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_DestroyNodes FAILS Wnd_page:[%p] status=0x%X", page,status));
        }
        if((status = SYSTEMUTIL_DLIST_Destroy(page->textList)) != SYSTEMUTIL_STATUS_OK)
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Destroy failed status=0x%X",status));
        }
    }
    else
    {
        CAPPRES_PRINT_E(("ERROR:page is NULL or page->textList is NULL"));
    }

    CAPPRES_PRINT_FN_EXIT(("destroy_Textlist"));
}
void delete_regionList_node(CAPPRES_TTML_Region_List regionData)
{
    SYSTEMUTIL_DLIST_ListNode_t textNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CAPPRES_TTML_Subtitle_DataTextImage textData = NULL;

    CAPPRES_PRINT_FN_ENTRY("delete_regionList_node");

    if(regionData)
    {
        if(regionData->regionName)
        {
            cappres_Free(regionData->regionName);
        }

        textNode = SYSTEMUTIL_DLIST_First(regionData->textList);

        while(textNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            textData = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(textNode);

            if(textData)
            {
               subtitleText_free(textData);
            }
            textNode = SYSTEMUTIL_DLIST_Next(regionData->textList,textNode);
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_DestroyNodes(regionData->textList)))
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_DestroyNodes FAILED"));
        }

        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Destroy(regionData->textList)))
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Destroy failed"));
        }

        memset(regionData,0,sizeof(*regionData));
        cappres_Free(regionData);
    }

    CAPPRES_PRINT_FN_EXIT("delete_regionList_node");
}

/*this function frees page->rowList*/
static void destroy_ImageList(CAPPRES_HORI_SUBT_TTML_Page page)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;

    SYSTEMUTIL_DLIST_ListNode_t node  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY(("destroy_ImageList"));

    (void)page; /*misra*/

    if ((page != NULL) && (page->imageList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        CAPPRES_PRINT_E(("ERROR:page is NULL"));

        node = SYSTEMUTIL_DLIST_First(page->imageList);
        while (node != NULL)
        {
           CAPPRES_TTML_Subtitle_DataTextImage data;

           data  = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(node);

           SubtitleImage_free(data);

           node = SYSTEMUTIL_DLIST_Next(page->imageList, node);
        }

        if ((status = SYSTEMUTIL_DLIST_DestroyNodes(page->imageList)) != SYSTEMUTIL_STATUS_OK)
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_DestroyNodes FAILS Wnd_page:[%p] and status=0x%X", page, status));
        }

        if((status = SYSTEMUTIL_DLIST_Destroy(page->imageList)) != SYSTEMUTIL_STATUS_OK)
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Destroy failed status=0x%X",status));
        }

        page->imageList = NULL;

    }
    else
    {
        CAPPRES_PRINT_E(("ERROR:page is NULL or page->imageList is NULL"));
    }

    CAPPRES_PRINT_FN_EXIT(("destroy_ImageList"));
}
/*TODO - check the parser API*/
void SubtitleImage_free( CAPPRES_TTML_Subtitle_DataTextImage data)
{
    CAPPRES_PRINT_FN_ENTRY(("SubtitleImage_free"));

    if(data)
    {
        CAPPRES_PRINT_I(("destroying Image at %p",data));

        if (data->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE)
        {
            if (data->SubtData.subtImageData)
            {
            if (data->SubtData.subtImageData->imageData)
            {
                (void)cappres_Free(data->SubtData.subtImageData->imageData);
                }

                (void)cappres_Free(data->SubtData.subtImageData);
            }
        }
        else
        {
            CAPPRES_PRINT_W(("Invalid Data in Text list [%p]",data));
        }

        memset(data,0,sizeof(*data));
        (void)cappres_Free(data);
        data = NULL;
    }

    CAPPRES_PRINT_FN_EXIT(("SubtitleImage_free"));
}


/*TODO - check the parser API*/
void subtitleText_free( CAPPRES_TTML_Subtitle_DataTextImage data)
{
    CAPPRES_PRINT_FN_ENTRY(("subtitleText_free"));

    if(data)
    {
        CAPPRES_PRINT_I(("destroying Text at %p",data));

        if (data->SubtDataType == TTML_SUBT_DATA_TYPE_TEXT)
        {
            if (data->SubtData.subtTextData)
            {
            if(data->SubtData.subtTextData->subtString)
            {
                (void)cappres_Free(data->SubtData.subtTextData->subtString);
                }
                (void)cappres_Free(data->SubtData.subtTextData);
            }
        }
        else
        {
            CAPPRES_PRINT_W(("Invalid Data in Image list [%p]",data));
        }

        (void)cappres_Free(data);
        data = NULL;
    }

    CAPPRES_PRINT_FN_EXIT(("subtitleText_free"));
}


static int32_t match (const void *data, const void *key)
{
     CAPPRES_TTML_Region_List pageRegiondata = (CAPPRES_TTML_Region_List)data;

     if(pageRegiondata != NULL)
     {
        return strncmp((const char *)pageRegiondata->regionName,(const char *)key,strlen(key));
     }
     else
     {
        return -1;
     }
}

#if 0
static int32_t match_imageData (const void *data, const void *key)
{
    CAPPRES_TTML_Subtitle_DataTextImage data1 = (CAPPRES_TTML_Subtitle_DataTextImage)data;
    CAPPRES_TTML_Subtitle_DataTextImage data2 = (CAPPRES_TTML_Subtitle_DataTextImage)key;

    if((data1 == NULL) || data2 == NULL)
    {
        return -1;
    }
    else if((data1->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE)
        && (data2->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE)
        && (data1->SubtData.subtImageData->pageExtent.height == data2->SubtData.subtImageData->pageExtent.height)
        && (data1->SubtData.subtImageData->pageExtent.width == data2->SubtData.subtImageData->pageExtent.width)
        && (data1->SubtData.subtImageData->pageOrigin.xPosition == data2->SubtData.subtImageData->pageOrigin.xPosition)
        && (data1->SubtData.subtImageData->pageOrigin.yPosition == data2->SubtData.subtImageData->pageOrigin.yPosition))
    {
        return 0;
    }
    else
    {
        return -1;
    }
}
#endif


/*This function merges page2 into page1*/
static void merge_TextPages(CAPPRES_HORI_SUBT_TTML_Page destPage, CAPPRES_HORI_SUBT_TTML_Page srcPage)
{
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_ListNode_t srcPageRegion = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CAPPRES_TTML_Region_List destPageRegiondata = NULL;
    CAPPRES_TTML_Region_List srcPageRegiondata = NULL;

    SYSTEMUTIL_DLIST_ListNode_t targetRegion = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CAPPRES_TTML_Region_List newRegiondata = NULL;

    CAPPRES_PRINT_FN_ENTRY(("merge_TextPages"));

    if((destPage->textList == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) && (srcPage->textList == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        return;
    }
#if 0
    /*new endtime is max(pag1,page2)*/
    if (ll_ge(page1->page_end,page2->page_end))
    {
        page1->page_end  = page1->page_end;
    }
    else
    {
        page1->page_end  = page2->page_end;
    }

    page1->page_displayDuration =  (int)CAPPRES_ConvertPtsToMilliSeconds(page1->page_end) - CAPPRES_ConvertPtsToMilliSeconds(page1->page_start);

    if(page1->page_displayDuration < 0)
    {
        page1->page_displayDuration = 0;
    }
#endif
    srcPageRegion = SYSTEMUTIL_DLIST_First(srcPage->textList);

    while(srcPageRegion != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        srcPageRegiondata = (CAPPRES_TTML_Region_List)SYSTEMUTIL_DLIST_NodeGet(srcPageRegion);

        if(srcPageRegiondata != NULL)
        {
            targetRegion = SYSTEMUTIL_DLIST_Find(destPage->textList,srcPageRegiondata->regionName,match);
            if(targetRegion == NULL)
            {
                newRegiondata = cappres_Malloc(sizeof(CAPPRES_TTML_Region_ListRec));

                if(newRegiondata == NULL)
                {
                    CAPPRES_PRINT_E(("cappres_Malloc failed"));
                }
                else
                {
                    status = CAPPRES_STATUS_OK;

                    memset(newRegiondata,0,sizeof(CAPPRES_TTML_Region_ListRec));

                    newRegiondata->regionName = (char *)cappres_Malloc(strlen(srcPageRegiondata->regionName)+1);

                    if(newRegiondata->regionName == NULL)
                    {
                        CAPPRES_PRINT_E(("cappres_Malloc failed"));
                        cappres_Free(newRegiondata);
                        status = CAPPRES_STATUS_ERROR;
                    }
                    else
                    {
                        strncpy(newRegiondata->regionName,srcPageRegiondata->regionName,strlen(srcPageRegiondata->regionName));
                        newRegiondata->pageExtent = srcPageRegiondata->pageExtent;
                        newRegiondata->pageOrigin = srcPageRegiondata->pageOrigin;
                        newRegiondata->regionName[strlen(srcPageRegiondata->regionName)] = '\0';

                        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&newRegiondata->textList,cappres_player_systemutil_context,SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                        {
                            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Create failed"));
                            status = CAPPRES_STATUS_ERROR;
                        }
                        else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Transfer(newRegiondata->textList,srcPageRegiondata->textList,SYSTEMUTIL_DLIST_First(srcPageRegiondata->textList))))
                        {
                            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Transfer failed"));
                            status = CAPPRES_STATUS_ERROR;
                        }
                        else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&lnode,cappres_player_systemutil_context,(void *)newRegiondata)))
                        {
                            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                            status = CAPPRES_STATUS_ERROR;
                        }
                        else
                        {
                            if(destPage->textList == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                            {
                                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&destPage->textList,cappres_player_systemutil_context,SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                                {
                                    CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Create failed"));
                                    status = CAPPRES_STATUS_ERROR;
                                }
                                else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(destPage->textList,lnode)))
                                {
                                    CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Append failed"));
                                    status = CAPPRES_STATUS_ERROR;
                                }
                                else
                                {
                                    /*misra*/
                                    destPage->totalRows += srcPage->totalRows;
                                    /* TODO: totalRows to be handled with multiple regions */
                                }
                            }
                            else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(destPage->textList,lnode)))
                            {
                                CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Append failed"));
                                status = CAPPRES_STATUS_ERROR;
                            }
                            else
                            {
                                /*misra*/
                                destPage->totalRows += srcPage->totalRows;
                                /* TODO: totalRows to be handled with multiple regions */
                            }
                        }
                    }

                    if(status != CAPPRES_STATUS_OK)
                    {
                        delete_regionList_node(newRegiondata);
                    }
                }
            }
            else
            {
                /*region already part of destPage so, transfer*/
                destPageRegiondata = (CAPPRES_TTML_Region_List)SYSTEMUTIL_DLIST_NodeGet(targetRegion);

                if(destPageRegiondata != NULL)
                {
                    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Transfer(destPageRegiondata->textList,srcPageRegiondata->textList,SYSTEMUTIL_DLIST_First(srcPageRegiondata->textList))))
                    {
                        CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Transfer failed"));
                    }
                    else
                    {
                        destPage->totalRows += srcPage->totalRows;
                        /* TODO: totalRows to be handled with multiple regions */
                    }
                }
            }
        }
        srcPageRegion = SYSTEMUTIL_DLIST_Next(srcPage->textList,srcPageRegion);
    }

    destroy_Textlist(srcPage);

    CAPPRES_PRINT_FN_EXIT(("merge_TextPages"));

}

static void merge_ImagePages(CAPPRES_HORI_SUBT_TTML_Page destPage, CAPPRES_HORI_SUBT_TTML_Page srcPage)
{
    SYSTEM_STATUS status;
#if 0
    SYSTEMUTIL_DLIST_ListNode_t imageNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t searchNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t newNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CAPPRES_TTML_Subtitle_DataTextImage imageData = NULL;
#endif
    CAPPRES_PRINT_FN_ENTRY(("merge_ImagePages"));

    if(srcPage->imageList == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        return;
    }
#if 0
    /*new endtime is max(pag1,page2)*/
    if (ll_ge(page1->page_end,page2->page_end))
    {
        page1->page_end  = page1->page_end;
    }
    else
    {
        page1->page_end  = page2->page_end;
    }

    page1->page_displayDuration =  (int)CAPPRES_ConvertPtsToMilliSeconds(page1->page_end) - CAPPRES_ConvertPtsToMilliSeconds(page1->page_start);

    if(page1->page_displayDuration < 0)
    {
        page1->page_displayDuration = 0;
    }
#endif
    if(destPage->imageList == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        /*creat pahe1->imageList*/
        status = SYSTEMUTIL_DLIST_Create(&destPage->imageList,cappres_player_systemutil_context,SYSTEMUTIL_DLIST_COUNT_T_MAX);

        if(status != SYSTEMUTIL_STATUS_OK)
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Create failed"));
        }
        else if((status = SYSTEMUTIL_DLIST_Transfer(destPage->imageList,srcPage->imageList,SYSTEMUTIL_DLIST_First(srcPage->imageList))) != SYSTEMUTIL_STATUS_OK)
        {
            CAPPRES_PRINT_E(("Not able to transer image pages status=0x%x",status));
            SYSTEMUTIL_DLIST_Destroy(destPage->imageList);
            destPage->imageList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        }
        else
        {
            /*misra*/
        }
    }
    else
    {
#if 0
        imageNode = SYSTEMUTIL_DLIST_First(page2->imageList);

        while(imageNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            imageData = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(imageNode);

            if(imageData!= NULL)
            {
                if((searchNode = SYSTEMUTIL_DLIST_Find(page1->imageList,(const void *)imageData,match_imageData)) != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    SubtitleImage_free(SYSTEMUTIL_DLIST_NodeGet(searchNode));
                    SYSTEMUTIL_DLIST_NodePut(searchNode,(void *) imageData);
                    SYSTEMUTIL_DLIST_NodePut(imageNode,NULL);
                }
                else
                {
                    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodePut(imageNode,NULL)))
                    {
                        CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodePut failed"));
                    }
                    else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&newNode,cappres_player_systemutil_context,(void *)imageData)))
                    {
                        CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                    }
                    else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(page1->imageList,newNode)))
                    {
                        CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Append failed"));

                        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeDestroy(newNode)))
                        {
                            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                        }

                        SubtitleImage_free(imageData);

                    }
                    else
                    {
                        /*misra*/
                    }
                }
            }

            imageNode = SYSTEMUTIL_DLIST_Next(page2->imageList,imageNode);
        }

#else
        status = SYSTEMUTIL_DLIST_Transfer(destPage->imageList,srcPage->imageList,SYSTEMUTIL_DLIST_First(srcPage->imageList));

        if(status != SYSTEMUTIL_STATUS_OK)
        {
            CAPPRES_PRINT_E(("Not able to transer image pages status=0x%x",status));
        }
#endif
    }
    destroy_ImageList(srcPage);

    CAPPRES_PRINT_FN_EXIT(("merge_ImagePages"));

}

static Card32 CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay(CAPPRES_HORI_SUBT_TTML_Decoder decoder, Int64 aPts)
{
    Card32           delay;
    Int64            delta;
    Int64            stc = int2ll(0);
    Int64            tmp;
#ifdef ENABLE_TTML_SUBTITLES
    PCR PCR_data_structure;
    UBYTE *PCR_data = PCR_data_structure.pcr_value;
    HDI_STATUS hdi_status;
    ClockValue stc_new = {0};
    uint32_t retry_count = 0;
    uint32_t retry_time = 0;
#endif

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay");

    stc.high = (Int32)( decoder -> stc).high;
    stc.low =  ( decoder -> stc).low;

#ifdef ENABLE_TTML_SUBTITLES
    do
    {
        hdi_status = PesGetPcr(&PCR_data_structure);
        if (hdi_status == OK)
        {
            CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay(): PesGetPcr() successful. retry_count = %d. Breaking while loop", retry_count));
            break;
        }
        else if (hdi_status == NO_PCR)
        {
            if(retry_time < MAX_PCR_RETRY_TIME)
            {
                retry_count ++;
                CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay(): PesGetPcr() failed due to NO_PCR. Retry(%d) after 20 milli sec.", retry_count));

                /* In this case, it is ok to do a retry after few milli seconds */
                usleep(DELAY_FOR_PCR_RETRY);

                retry_time = (retry_time + DELAY_FOR_PCR_RETRY);
                CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay(): Going to retry for PCR. Time taken so far  = %d(micro sec.)", retry_time));
            }
            else
            {
                CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay(): PesGetPcr() all retries failed due to NO_PCR. retry_count = %d, Total time taken so far for retry = %d. breaking do-while loop since MAX_PCR_RETRY_TIME reached. This can cause subtitle sync issues. Check how to handle this.", retry_count, retry_time));
                break;
            }
        }
        else
        {
            CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay(): PesGetPcr() failed with status = %d. exiting do-while loop. This may cause subtitle sync issues. Check how to handle this. retry_count = %d, Total time taken so far for retry = %d", hdi_status, retry_count, retry_time));

            break;
        }
    } while(hdi_status != OK);

    if (hdi_status == OK)
    {
        stc_new.high = (Int32) (PCR_data[4] & 0x01);

        stc_new.low = (Card32) ( (((ULONG)PCR_data[3]) << 24 )
                                | (((ULONG)PCR_data[2]) << 16 )
                                | (((ULONG)PCR_data[1]) << 8 )
                                | ((ULONG)PCR_data[0]));
    }
    CAPPRES_PRINT_I(("stc_new.high = %d, stc_new.low = %u", stc_new.high, stc_new.low));

    CAPPRES_PRINT_I(("STC Got from Pes Task: stc=%d,%u ; pts=%d,%u",stc.high,stc.low,aPts.high,aPts.low));
    stc.high = stc_new.high;
    stc.low = stc_new.low;
#endif

    CAPPRES_PRINT_I(("stc=%d,%u ; pts=%d,%u",stc.high,stc.low,aPts.high,aPts.low));

    if(ll_ge(aPts, stc))
    {
        delta = ll_sub(aPts, stc);
        CAPPRES_PRINT_I(("before 90KHz conversion, delta=(high: %d, low: %u)",delta.high,delta.low));

        /* Compute delta in ms */
        tmp = int2ll(90U);      /* STC (PCR_BASE) is 90KHz based */
        delta = ll_div(delta, tmp);

        tmp  = int2ll(10U);
        CAPPRES_PRINT_I(("delta=%u,%u",delta.high,delta.low));

        if(ll_le(delta, tmp))
        {
            /* Present now ! */
            delay = (Card32)10; /* ms */
        }
        else
        {
#if defined(NDS_GCOV_ENABLED)
            delay = (Card32)10 ;/*just to force the subtitle's presentation for gcov*/
#else
            delay = ll_low(delta);
            if (delay > 30U)
            {
                 delay = (Card32)(ll_low(delta) - 30U); /*decrease by 30ms to consider the time for characters decoding*/
                 if (delay < 10U)
                 {
                   delay = (Card32)10;
                 }
            }
#endif
        }
    }
    else
    {   // delayed delivery
        delta = ll_sub( stc,aPts);
        CAPPRES_PRINT_I(("before 90KHz conversion, delta=(high: %d, low: %u)",delta.high,delta.low));

        /* Compute delta in ms */
        tmp = int2ll(90U);      /* STC (PCR_BASE) is 90KHz based */
        delta = ll_div(delta, tmp);

        tmp  = int2ll(ELAPSED_TIME_LIMIT);
        CAPPRES_PRINT_I(("delta=%u,%u",delta.high,delta.low));

        if(ll_le(delta, tmp))
        {
            /* Present now though delayed by a sec! */
            delay = (Card32)10; /* ms */
        }
        else
        {
            CAPPRES_PRINT_W(("delta < ELAPSED_TIME_LIMIT. Discard this entry. delta.low = %d", delta.low));
            /* delay by 2000ms means presentation time of this is mostlymostly  elapsed. no point in adding this to CWB array.
               Setting delay to 0 will cause this entry to be discarded without adding to CWB array. */
            delay = (Card32)0; /* ms */
        }
    }

    CAPPRES_PRINT_I(("delay=%d",delay));
    (void)decoder;
    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay");
    return delay;
}

static int32_t CAPPRES_HORI_SUBT_TTML_ComputeDelay(CAPPRES_HORI_SUBT_TTML_Decoder decoder, Int64 aPts)
{
    int32_t           delay = 0;
    Int64            delta;
    Int64            stc = int2ll(0);
    Int64            tmp;
    PCR PCR_data_structure;
    UBYTE *PCR_data = PCR_data_structure.pcr_value;
    HDI_STATUS hdi_status;
    ClockValue stc_new = {0};
    uint32_t retry_count = 0;
    uint32_t retry_time = 0;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_ComputeDelay");

    /* This function is called by the display thread, to calculate the display timer alarm delay,
       in sync with the current PCR. Sometimes aftre trick play, it is observed that PesGetPcr() function
       is returning NO_PCR and it takes some time to get the proper PCR value in such scenarios.
       If PCR is not received at first attempt, we will be retrying for PCR in 20 ms(DELAY_FOR_PCR_RETRY) intervals,
       for a maximum of MAX_PCR_RETRY_TIME(300 ms). With the testing done so far, we are able to get the PCR with this logic.
       Even after these retries, if PCR is not received properly, there is changce of subtitle sync issues.
       Enhance the retry logic(retry to be continued for more time) in future, if any sync issues are faced due to
       unavailability of proper PCR value. */

    do
    {
        hdi_status = PesGetPcr(&PCR_data_structure);
        if (hdi_status == OK)
        {
            CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_ComputeDelay(): PesGetPcr() successful. retry_count = %d. Breaking while loop", retry_count));
            break;
        }
        else if (hdi_status == NO_PCR)
        {
            if(retry_time < MAX_PCR_RETRY_TIME)
            {
                retry_count ++;
                CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_ComputeDelay(): PesGetPcr() failed due to NO_PCR. Retry(%d) after 20 milli sec.", retry_count));

                /* In this case, it is ok to do a retry after few milli seconds */
                usleep(DELAY_FOR_PCR_RETRY);

                retry_time = (retry_time + DELAY_FOR_PCR_RETRY);
                CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_ComputeDelay(): Going to retry for PCR. Time taken so far  = %d(micro sec.)", retry_time));
            }
            else
            {
                CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_ComputeDelay(): PesGetPcr():All retry attempts failed due to NO_PCR.retry_count = %d, Time taken so far for retry = %d. breaking do-while loop since MAX_PCR_RETRY_TIME reached. This can cause subtitle sync issues. Check how to handle this.", retry_count, retry_time));
                break;
            }
        }
        else
        {
            CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_ComputeDelay(): PesGetPcr() failed with status = %d. retry_count = %d, Time taken so far for retry = %d. Exiting while loop. This may cause subtitle sync issues. Check how to handle this.", hdi_status, retry_count, retry_time));

            break;
        }
    } while(hdi_status != OK);

    if (hdi_status == OK)
    {
        stc_new.high = (Int32) (PCR_data[4] & 0x01);
        stc_new.low = (Card32) ( (((ULONG)PCR_data[3]) << 24 )
                                | (((ULONG)PCR_data[2]) << 16 )
                                | (((ULONG)PCR_data[1]) << 8 )
                                | ((ULONG)PCR_data[0]));

        CAPPRES_PRINT_I(("stc_new.high = %u, stc_new.low = %u", stc_new.high, stc_new.low));

        stc.high = stc_new.high;
        stc.low = stc_new.low;

        CAPPRES_PRINT_I(("stc=%u,%u ; pts=%u,%u",stc.high,stc.low,aPts.high,aPts.low));

        delta = ll_sub(aPts, stc);
        CAPPRES_PRINT_I(("before 90KHz conversion, delta=(high: %u, low: %u)",delta.high,delta.low));

        /* Compute delta in ms */
        tmp = int2ll(90U);      /* STC (PCR_BASE) is 90KHz based */
        delta = ll_div(delta, tmp);

        tmp  = int2ll(10U);
        CAPPRES_PRINT_I(("delta=%u,%u",delta.high,delta.low));

        delay = delta.low;

    }
    else
    {
        CAPPRES_PRINT_E(("CAPPRES_HORI_SUBT_TTML_ComputeDelay(): PesGetPcr() failed with status = %d. This may cause subtitle sync issues. Check how to handle this.", hdi_status));
        /* As of now, not doing anything. So delay will be 0, which will result in
        immediate presentation/removal of subtitle. Enhance if needed. */
    }

    CAPPRES_PRINT_I(("delay=%d",delay));
    (void)decoder;

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_ComputeDelay");
    return delay;
}

static SYSTEMALARM_ALARM_HANDLE pause_timer_id = SYSTEMALARM_HANDLE_ILLEGAL;

/* Below functions are added for subtitle control during pause/resume and trick play */
void cappres_ClearTimer(void* aCallbackData)
{
    SYSTEM_STATUS                       status;
    CAPPRES_HORI_SUBT_TTML_Reader       reader  = (CAPPRES_HORI_SUBT_TTML_Reader)aCallbackData ;
    CAPPRES_HORI_SUBT_EventManager      TTML_EventManager;

    CAPPRES_PRINT_FN_ENTRY("cappres_ClearTimer");

    if((NULL != reader) && (NULL != reader->EventManager) )
    {
        TTML_EventManager = reader->EventManager;

        if (TTML_EventManager->PTS_timer_active || TTML_EventManager->page_timer_active) /* ie timer set and running */
        {
            if (TTML_EventManager->Pending_TimerId != SYSTEMALARM_HANDLE_ILLEGAL)
            {
                status = SYSTEMALARM_Cancel(TTML_EventManager->Pending_TimerId);
                if (!(SYSTEM_STATUS_IS_OK (status)))
                {
                    CAPPRES_PRINT_E(("Can't Cancel the PREV Alarm:[0x%x]", TTML_EventManager->Pending_TimerId));
                }
                else
                {
                    CAPPRES_PRINT_W(("cappres_ClearTimer(): Cancelled the PREV Alarm:[0x%x]", TTML_EventManager->Pending_TimerId));
                }
                pause_timer_id = TTML_EventManager->Pending_TimerId;
                TTML_EventManager->Pending_TimerId = SYSTEMALARM_HANDLE_ILLEGAL;
            }

            /* Do not reset xx_timer_active flags eventhough timer is cancelld through this call. Also do not reset current_timer_timeout to 0 */
        }
    }
    else
    {
        CAPPRES_PRINT_W(("cappres_ClearTimer(): reader OR reader->TTML_EventManager is NULL. Can't clear timer"));
    }

    CAPPRES_PRINT_FN_EXIT("cappres_ClearTimer");
}

static uint32_t cappress_check_for_validpage_and_calculate_delay(CAPPRES_HORI_SUBT_TTML_Reader reader, bool *page_found )
{
    CAPPRES_HORI_SUBT_EventManager TTML_EventManager;
    uint32_t delay = 0;
    int32_t presentation_delay;
    CAPPRES_HORI_SUBT_TTML_Page pTempHorizontal_Sub_Details;
    CWB_Error                           errorCWB;
    bool get_next_page = false;

    TTML_EventManager = reader->EventManager;

    do
    {
        get_next_page = false;
        *page_found = false;
        errorCWB = CWB_arrayGetElt(TTML_EventManager->subCache, 0, (void**)&pTempHorizontal_Sub_Details);

        if(errorCWB == CWB_SUCCESS)
        {
            if(pTempHorizontal_Sub_Details)
            {
                /* Calculate the timer time with respect to current STC to ensure proper sync */
                presentation_delay = CAPPRES_HORI_SUBT_TTML_ComputeDelay((CAPPRES_HORI_SUBT_TTML_Decoder)reader->output, pTempHorizontal_Sub_Details->page_start);
                CAPPRES_PRINT_W(("cappress_check_for_validpage_and_calculate_delay(): presentation_delay = %d", presentation_delay));//change it to _Info log

                if(presentation_delay >= 0)
                {
                    delay = (uint32_t)presentation_delay;
                    CAPPRES_PRINT_I(("cappress_check_for_validpage_and_calculate_delay(): Found a valid page with presentation_delay >= 0. Setting *page_found = true"));
                    *page_found = true;
                }
                else
                {
                    CAPPRES_PRINT_W(("cappress_check_for_validpage_and_calculate_delay(): presentation delay is less than 0(%d). try reducing this from page duration. pTempHorizontal_Sub_Details->page_displayDuration = %d", presentation_delay, pTempHorizontal_Sub_Details->page_displayDuration));

                    delay = 0;
                    pTempHorizontal_Sub_Details->page_displayDuration = pTempHorizontal_Sub_Details->page_displayDuration + presentation_delay;

                    CAPPRES_PRINT_W(("cappress_check_for_validpage_and_calculate_delay(): New display duration for the page = %d", pTempHorizontal_Sub_Details->page_displayDuration));

                    if(pTempHorizontal_Sub_Details->page_displayDuration < 0)
                    {

                        CAPPRES_PRINT_W(("cappress_check_for_validpage_and_calculate_delay(): presenation time and dipslayDuration for this page is already elapsed. So deleting this page and CWB arrary entry, then try to set alarm for the next valid page."));

                        /* if page_displayDuration is less than 0 for the this page,
                        it is better not to display this page and set timer for the next valid page.*/
                        destroy_ImageList( ((CAPPRES_HORI_SUBT_TTML_Decoder)reader->output)->pTTMLpage);
                        destroy_Textlist( ((CAPPRES_HORI_SUBT_TTML_Decoder)reader->output)->pTTMLpage);

                        (void) CWB_arrayRemoveElt(TTML_EventManager->subCache, 0);
                        get_next_page = true;

                        CAPPRES_PRINT_W(("cappress_check_for_validpage_and_calculate_delay(): After removing CWB entry : pTempHorizontal_Sub_Details->page_displayDuration = %d. Setting get_next_page = true", pTempHorizontal_Sub_Details->page_displayDuration));
                    }
                    else
                    {
                        CAPPRES_PRINT_W(("cappress_check_for_validpage_and_calculate_delay(): Can present this page till page_displayDuration elapses. Setting *page_found = true"));
                        *page_found = true;
                    }
                }
            }
            else
            {
                CAPPRES_PRINT_W(("cappress_check_for_validpage_and_calculate_delay(): Unable to retrieve TTML page. breaking do-while loop."));
                break;
            }
        } //end of if(errorCWB == CWB_SUCCESS)
        else
        {
            CAPPRES_PRINT_W(("cappress_check_for_validpage_and_calculate_delay(): Error in Getting element from page array - breaking do-while loop."));
            break;
        }

    } while(get_next_page == true );

    return delay;
}


static void cappres_SetTimer(void* aCallbackData)
{
    SYSTEM_STATUS                   status;
    SYSTEMALARM_ALARM_INFO  alarmInfo;
    CAPPRES_HORI_SUBT_TTML_Reader    reader = NULL;
    CAPPRES_HORI_SUBT_EventManager TTML_EventManager;
    uint32_t hori_subt_instance=0u;
    uint32_t delay = 0;
    int32_t timer_time_left;
    bool page_found = false;

    reader = (CAPPRES_HORI_SUBT_TTML_Reader)aCallbackData;
    TTML_EventManager = reader->EventManager;

    CAPPRES_PRINT_FN_ENTRY("cappres_SetTimer");

    CAPPRES_PRINT_I(("cappres_SetTimer(): TTML_EventManager->PTS_timer_active = %d, TTML_EventManager->page_timer_active = %d", TTML_EventManager->PTS_timer_active, TTML_EventManager->page_timer_active));

    if ((TRUE == TTML_EventManager->PTS_timer_active) || (TRUE == TTML_EventManager->page_timer_active) )
    {
        if (!(SYSTEM_STATUS_IS_OK(CAPPRES_GetInstanceTagUsingReader(reader->EventManager, &hori_subt_instance))))
        {
            CAPPRES_PRINT_E(("cappres_SetTimer(): Can't Get InstanceTagUsingReader:[%p]", reader));
        }
        else
        {
            alarmInfo.is_absolute = false;
            alarmInfo.alarm_data.rel_info.user_data = hori_subt_instance;
            alarmInfo.alarm_data.rel_info.is_repeating = false;

            if(TRUE == TTML_EventManager->PTS_timer_active)
            {
                delay = cappress_check_for_validpage_and_calculate_delay(reader, &page_found);

                alarmInfo.alarm_data.rel_info.callback = CAPPRES_HORI_SUBT_reader_TimerCallback;
            }
            else//page_timeout timer was active: restart it from the left over time
            {
                CAPPRES_PRINT_I(("cappres_SetTimer(): reader->displayTimeout_end[high, low] = %d, %d", reader->displayTimeout_end.high, reader->displayTimeout_end.low));
                page_found = true; /* set to true for page_timeout timer */
                timer_time_left = CAPPRES_HORI_SUBT_TTML_ComputeDelay((CAPPRES_HORI_SUBT_TTML_Decoder)reader->output, reader->displayTimeout_end);

                CAPPRES_PRINT_I(("cappres_SetTimer(): page timeout delay = %d", timer_time_left));

                delay = (uint32_t)timer_time_left;

                if(timer_time_left < 0)
                {
                    delay = 0;
                }

                alarmInfo.alarm_data.rel_info.callback = CAPPRES_HORI_SUBT_reader_DisplayTimeoutCallback;
            }

            CAPPRES_PRINT_W(("cappres_SetTimer(): Resuming Timer after pause/resume:page_found = %d, delay/timeout = %u ", page_found, delay));

            if(true == page_found)
            {
                alarmInfo.alarm_data.rel_info.timeout = (uint32_t)delay;

                status = SYSTEMALARM_Set(&alarmInfo,&TTML_EventManager->Pending_TimerId);

                if (!(SYSTEM_STATUS_IS_OK (status)))
                {
                    CAPPRES_PRINT_E(("cappres_SetTimer(): should not happen!! alaram set failed"));
                }
                else
                {
                    CAPPRES_PRINT_I(("cappres_SetTimer(): alaram set sucess. Resuming timer successful. TTML_EventManager->Pending_TimerId:[0x%x], timer timeout = %u", TTML_EventManager->Pending_TimerId, alarmInfo.alarm_data.rel_info.timeout));
                }
            }
        }
    }

    CAPPRES_PRINT_FN_EXIT("cappres_SetTimer");
}

static void CAPPRES_HORI_SUBT_TTML_reader_HandlePauseResumeSubtitles (bool is_sub_paused, void* aCallbackData)
{
    SYSTEM_STATUS                       status;
    CAPPRES_HORI_SUBT_TTML_Reader    reader = NULL;
    CAPPRES_HORI_SUBT_EventManager TTML_EventManager;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_HandlePauseResumeSubtitles");

    reader = (CAPPRES_HORI_SUBT_TTML_Reader)aCallbackData;

    if((NULL != reader) && (NULL != reader->EventManager) )
    {
        TTML_EventManager = reader->EventManager;

        CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_reader_HandlePauseResumeSubtitles: is_sub_paused: %d, TTML_EventManager->PTS_timer_active = %d, TTML_EventManager->page_timer_active = %d", is_sub_paused, TTML_EventManager->PTS_timer_active, TTML_EventManager->page_timer_active));

        status = SYSTEMUTIL_THR_MutexLock (&cappres_horizon_subt_reader_mutex);
        if(SYSTEM_STATUS_IS_OK (status))
        {
            if(is_sub_paused)
            {
                /* subtitle is paused. cancel the ongoing alarm, save the remaing time of ongoing alarm */
                if ((TRUE == TTML_EventManager->PTS_timer_active) || (TRUE == TTML_EventManager->page_timer_active) )
                {
                    /* Clear the timer now. Dont change the  timer_active status, so that the corresponding timer can be set back during resume */
                    cappres_ClearTimer(aCallbackData);

                    /* Keep xx_timer_active values as it is eventhough timer is cancelld through above call */
                }
            }
            else
            {
                /* subtitle is resumed. set alarm for the remaing time of last timer */
                if ((TRUE == TTML_EventManager->PTS_timer_active) || (TRUE == TTML_EventManager->page_timer_active) )
                {
                    /* Restore the left over timer delay*/
                     cappres_SetTimer(aCallbackData);
                }
            }

            (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizon_subt_reader_mutex);
        }
    }
    else
    {
        CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_reader_HandlePauseResumeSubtitles: is_sub_paused: %d. reader OR reader->TTML_EventManager is NULL. Can't Pause/Resume subtitles.", is_sub_paused));
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_HandlePauseResumeSubtitles");
}
/* Above functions are added for subtitle control during pause/resume and trick play */


static void CAPPRES_HORI_SUBT_TTML_reader_HandleFirstPageEvent (void* aCallbackData)
{
    SYSTEM_STATUS                   status;
    CAPPRES_HORI_SUBT_TTML_Reader    reader = NULL;
    CAPPRES_HORI_SUBT_EventManager TTML_EventManager;
    uint32_t hori_subt_instance=0u;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_HandleFirstPageEvent");

    status = SYSTEMUTIL_THR_MutexLock (&cappres_horizon_subt_reader_mutex);

     reader = (CAPPRES_HORI_SUBT_TTML_Reader)aCallbackData;
     TTML_EventManager = reader->EventManager;

     if(SYSTEM_STATUS_IS_OK (status))
     {
        if (!TTML_EventManager->isRunning)
        {
            CAPPRES_PRINT_W(("Reader Not Running - Skip HandleFirstPageEvent"));
        }
        else
        {
            int nbPages=0;
            SYSTEMALARM_ALARM_INFO  alarmInfo;
            nbPages = (int) CWB_ARRAY_LENGTH (TTML_EventManager->subCache);

            if(nbPages != 0)
            {
                CAPPRES_HORI_SUBT_TTML_Page pTempTTMLPage = NULL;
                Card32 delay = 0u;
#ifdef ENABLE_TTML_SUBTITLES
                bool page_found = false;
#endif
                (void) CWB_arrayGetElt(TTML_EventManager->subCache, 0, (void **)&pTempTTMLPage);

                if(pTempTTMLPage != NULL)
                {
                    delay = pTempTTMLPage->delay;
                    if (!(SYSTEM_STATUS_IS_OK(CAPPRES_GetInstanceTagUsingReader(reader->EventManager, &hori_subt_instance))))
                    {
                      CAPPRES_PRINT_E(("Can't Get InstanceTagUsingReader:[%p]", reader));
                    }
                    else
                    {
                      if ((TTML_EventManager->Pending_TimerId != SYSTEMALARM_HANDLE_ILLEGAL) && (TRUE == TTML_EventManager->page_timer_active))
                      {
                        CAPPRES_PRINT_W(("FP event: page timer is active. Not processing this First page event. It will be automatically processed in Timeoutcallback of current page"));
                      }
                      else
                      {
#ifdef ENABLE_TTML_SUBTITLES
                        delay = (Card32)cappress_check_for_validpage_and_calculate_delay(reader, &page_found);
                        if(page_found == true)
                        {
#endif
                        CAPPRES_PRINT_W(("FP event: BUFFERING STATUS = %d", TTML_EventManager->is_buffered_status_underflow));
                        if(TTML_EventManager->is_buffered_status_underflow)
                        {
                            CAPPRES_PRINT_W(("FP event: is_buffered_status_underflow TRUE; So ignoring the actual delay as the PCR read can be wrong. Just set timer for a small fixed delay(BUFFERED_STATUS_TIMEOUT = %d), so that by the time HandleTimerCallback() gets called, underflow might recover and we can calculate the presentation time more accurately.", BUFFERED_STATUS_TIMEOUT));

                            /* If the playback is in underflow, ignore the actual delay as the PCR read can be wrong.
                             * Instead, set the  timer for a small fixed delay(BUFFERED_STATUS_TIMEOUT), so that
                             * by the time HandleTimerCallback() gets called, underflow might recover and we can 
                             * calculate the presentation time more accurately.
                             */
                            delay = BUFFERED_STATUS_TIMEOUT;
                            TTML_EventManager->is_first_page_after_underflow_recovery = TRUE;
                        }

                        alarmInfo.is_absolute = false;
                        alarmInfo.alarm_data.rel_info.user_data = hori_subt_instance;
                        alarmInfo.alarm_data.rel_info.is_repeating = false;
                        alarmInfo.alarm_data.rel_info.callback = CAPPRES_HORI_SUBT_reader_TimerCallback;
                        alarmInfo.alarm_data.rel_info.timeout = (uint32_t)delay;

                        CAPPRES_PRINT_I(("Add Timer - delay/timeout = 0x%x - %d pending pages(s)", delay, nbPages));

                        if (TTML_EventManager->Pending_TimerId != SYSTEMALARM_HANDLE_ILLEGAL)
                        {
                              status = SYSTEMALARM_Cancel(TTML_EventManager->Pending_TimerId);
                              if (!(SYSTEM_STATUS_IS_OK (status)))
                              {
                                CAPPRES_PRINT_E(("Can't Cancel the PREV Alarm:[0x%x]", TTML_EventManager->Pending_TimerId));
                              }
                              else
                              {
                                CAPPRES_PRINT_W(("Cancelled the PREV Alarm:[0x%x]", TTML_EventManager->Pending_TimerId));
                                /* below code is to control subtitle display during pause, resume and trick play */
                                TTML_EventManager->PTS_timer_active = FALSE;
                                TTML_EventManager->page_timer_active = FALSE;
                                /* Above code is to control subtitle display during pause, resume and trick play */
                              }
                              TTML_EventManager->Pending_TimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                              reader->displayTimeout_end = int2ll(0);
                        }

                        status = SYSTEMALARM_Set(&alarmInfo,&TTML_EventManager->Pending_TimerId);
                        if (!(SYSTEM_STATUS_IS_OK (status)))
                        {
                            CAPPRES_PRINT_E(("should not happen!! alaram set failed"));
                        }
                        else
                        {
                            /* below code is to control subtitle display during pause, resume and trick play */
                            TTML_EventManager->PTS_timer_active = TRUE;
                            TTML_EventManager->page_timer_active = FALSE;
                            /* Above code is to control subtitle display during pause, resume and trick play */
                            CAPPRES_PRINT_I(("alaram set sucess"));
                        }
#ifdef ENABLE_TTML_SUBTITLES
                       } //TTML: end of if(page_found == true)
                       else
                       { //TTML: else case of: if(page_found == true)
                           CAPPRES_PRINT_W(("No valid Page found to set Alarm for display"));
                       } //TTML: end of else case: if(page_found == true)
#endif
                      }//TTML:Fix for stopping the page timer during new first page event
                    }
                }
                else
                {
                    CAPPRES_PRINT_I(("Reported no.pages:[%d] - But no element obtained to set Alarm for display", nbPages));
                }
            }
            else
            {
                CAPPRES_PRINT_I(("No Pending pages to set Alarm for display"));
            }

        }

        (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizon_subt_reader_mutex);
     }
     else
     {
        CAPPRES_PRINT_E(("Mutex lock failed"));
     }


    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_HandleFirstPageEvent");
    return;
}

static void CAPPRES_HORI_SUBT_TTML_reader_HandleTimerCBEvent (SYSTEMALARM_ALARM_HANDLE CBAlarmhandle, void* aCallbackData)
{
    CWB_Error                           errorCWB;
    int                                 nb = 0;

    CAPPRES_HORI_SUBT_TTML_Reader       reader  = (CAPPRES_HORI_SUBT_TTML_Reader)aCallbackData ;
    CAPPRES_HORI_SUBT_TTML_Decoder      decoder = (CAPPRES_HORI_SUBT_TTML_Decoder)reader->output;
    SYSTEM_STATUS                       status;
    CAPPRES_HORI_SUBT_EventManager      TTML_EventManager = reader->EventManager;

    CAPPRES_HORI_SUBT_TTML_Page         temp_ttml_page1 = NULL;
    uint32_t                            hori_subt_instance = 0u;
#ifdef ENABLE_TTML_SUBTITLES
    CAPPRES_HORI_SUBT_TTML_Page         temp_ttml_page2 = NULL;
    Int64            page_time_gap;
    Card32           page_diff;
#endif
    uint32_t                delay = 0;
    int32_t                 presentation_delay = 0;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_HandleTimerCBEvent");

    status = SYSTEMUTIL_THR_MutexLock (&cappres_horizon_subt_reader_mutex);

    CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_reader_HandleTimerCBEvent: is_buffered_status_underflow = %d", TTML_EventManager->is_buffered_status_underflow));

    if (SYSTEM_STATUS_IS_OK (status))
    {
        if (!TTML_EventManager->isRunning)
        {
            CAPPRES_PRINT_I(("Reader Not Running - Skip HandleTimerCBEvent CB_Alarm:[%u]", CBAlarmhandle));
        }
        else if (CBAlarmhandle!= TTML_EventManager->Pending_TimerId)
        {
            CAPPRES_PRINT_I(("Alarm CB received for Cancelled Alaram -Skip HandleTimerCBEvent CB_Alarm:[%u] Pending_Alarm:[%u]"
                                                    , CBAlarmhandle
                                                    , TTML_EventManager->Pending_TimerId));
        }
        else if(TTML_EventManager->is_buffered_status_underflow)
        {
            if (!(SYSTEM_STATUS_IS_OK(CAPPRES_GetInstanceTagUsingReader(reader->EventManager, &hori_subt_instance))))
            {
                CAPPRES_PRINT_E(("Can't Get InstanceTagUsingReader:[%p]", reader));
            }
            else
            {
                SYSTEMALARM_ALARM_INFO  alarm_info;

                CAPPRES_PRINT_W(("HandleTimerCBEvent -- CB_Alarm:[0x%x]:hori_subt_instance %d Underflow encountered--", CBAlarmhandle,hori_subt_instance));
                TTML_EventManager->Pending_TimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                alarm_info.is_absolute = false;
                alarm_info.alarm_data.rel_info.user_data = hori_subt_instance;
                alarm_info.alarm_data.rel_info.is_repeating = false;
                alarm_info.alarm_data.rel_info.callback = CAPPRES_HORI_SUBT_reader_TimerCallback;
                alarm_info.alarm_data.rel_info.timeout = BUFFERED_STATUS_TIMEOUT;

                status = SYSTEMALARM_Set(&alarm_info,&TTML_EventManager->Pending_TimerId);
                if (!(SYSTEM_STATUS_IS_OK (status)))
                {
                  CAPPRES_PRINT_E(("Underflow encountered: setting the alarm has failed"));
                  status = CAPPRES_STATUS_ERROR;
                  TTML_EventManager->PTS_timer_active = FALSE;
                }
                else
                {
                    TTML_EventManager->PTS_timer_active = TRUE;
                    TTML_EventManager->is_first_page_after_underflow_recovery = TRUE;
                }
            }
        }
        else
        {
            if((TTML_EventManager->is_first_page_after_underflow_recovery))
            {
                TTML_EventManager->Pending_TimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                reader->displayTimeout_end = int2ll(0);

                /* below code is to control subtitle display during pause, resume and trick play */
                TTML_EventManager->PTS_timer_active = FALSE; /* PTS timer is expired. so set this flag to FALSE */
                /* Above code is to control subtitle display during pause, resume and trick play */

                nb = (int) CWB_ARRAY_LENGTH (TTML_EventManager->subCache);
                CAPPRES_PRINT_I(("No of Pages:[0x%x]", nb));
                if (nb==0)
                {
                    CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_reader_TimerCallback : No pages in the cache CWB_Array - should not happen"));
                }
                else
                {
                    errorCWB = CWB_arrayGetElt(TTML_EventManager->subCache, 0, (void**)&temp_ttml_page1);

                    if(errorCWB != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_W(("Error in Getting element from page array - should not happen"));
                    }
                    else
                    {
                        presentation_delay = CAPPRES_HORI_SUBT_TTML_ComputeDelay((CAPPRES_HORI_SUBT_TTML_Decoder)reader->output, temp_ttml_page1->page_start);
                        CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_TTML_reader_HandleTimerCBEvent(): presentation_delay = %d is_first_page_after_underflow_recovery %d", presentation_delay,TTML_EventManager->is_first_page_after_underflow_recovery));
                        if(presentation_delay > 0)
                        {
                            delay = (uint32_t)presentation_delay;
                        }
                    }
                }
            }

            /* Delay can be > 0 only for the first page after underflow, which is not yet presented.
             * For other subtitle pages, execution will directly go to the else case and present the subtitles.
             * First page after underflow with presentation delay <= MAX_PTS_DIFF_FOR_BUFFERED_RECOVERY
             * will also be presented immediately.
             */
            if((delay > MAX_PTS_DIFF_FOR_BUFFERED_RECOVERY))
            {
                if (!(SYSTEM_STATUS_IS_OK(CAPPRES_GetInstanceTagUsingReader(reader->EventManager, &hori_subt_instance))))
                {
                    CAPPRES_PRINT_E(("Can't Get InstanceTagUsingReader:[%p]", reader));
                }
                else
                {
                    SYSTEMALARM_ALARM_INFO  alarm_info;

                    CAPPRES_PRINT_I(("HandleTimerCBEvent -- CB_Alarm:[0x%x]:hori_subt_instance %d Underflow recovered - delta observed--", CBAlarmhandle,hori_subt_instance));
                    TTML_EventManager->Pending_TimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                    alarm_info.is_absolute = false;
                    alarm_info.alarm_data.rel_info.user_data = hori_subt_instance;
                    alarm_info.alarm_data.rel_info.is_repeating = false;
                    alarm_info.alarm_data.rel_info.callback = CAPPRES_HORI_SUBT_reader_TimerCallback;
                    /* Sometimes after underflow recovery, it takes time for the PCR to return correct value in some platforms.
                     * So, adding below logic of recalculating the page presentation delay by setting timer for 200ms
                     */
                    alarm_info.alarm_data.rel_info.timeout = BUFFERED_STATUS_TIMEOUT;
                    TTML_EventManager->is_first_page_after_underflow_recovery = TRUE;

                    status = SYSTEMALARM_Set(&alarm_info,&TTML_EventManager->Pending_TimerId);
                    if (!(SYSTEM_STATUS_IS_OK (status)))
                    {
                      CAPPRES_PRINT_E(("First subtitle page after Underflow encountered-- setting the alarm has failed"));
                      status = CAPPRES_STATUS_ERROR;
                      TTML_EventManager->PTS_timer_active = FALSE;
                    }
                    else
                    {
                        TTML_EventManager->PTS_timer_active = TRUE;
                    }
                }
            }
            else
            {
                CAPPRES_PRINT_I(("HandleTimerCBEvent -- CB_Alarm:[0x%x]", CBAlarmhandle));

                TTML_EventManager->is_first_page_after_underflow_recovery = FALSE;
                TTML_EventManager->Pending_TimerId = SYSTEMALARM_HANDLE_ILLEGAL;
                reader->displayTimeout_end = int2ll(0);

                /* below code is to control subtitle display during pause, resume and trick play */
                TTML_EventManager->PTS_timer_active = FALSE; /* PTS timer is expired. so set this flag to FALSE */
                /* Above code is to control subtitle display during pause, resume and trick play */

                nb = (int) CWB_ARRAY_LENGTH (TTML_EventManager->subCache);
                CAPPRES_PRINT_I(("No of Pages:[0x%x]", nb));
                if (nb==0)
                {
                    CAPPRES_PRINT_W(("CAPPRES_HORI_SUBT_reader_TimerCallback : No pages in the cache CWB_Array - should not happen"));
                }
                else
                {
                    errorCWB = CWB_arrayGetElt(TTML_EventManager->subCache, 0, (void**)&temp_ttml_page1);

                    if(errorCWB != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_W(("Error in Getting element from page array - should not happen"));
                    }
                    else
                    {
                        /*int nbPages=0;*/
                        SYSTEMALARM_ALARM_INFO         alarm_info;
                        Int64 start_time,end_time;
                        uint32_t timeout=0u;

                        CAPPRES_PRINT_I(("DISPLAY Page for CB_Alarm:[0x%x]", CBAlarmhandle));

                        /*merge pages with same start time*/

#if 0
                        while((errorCWB = CWB_arrayGetElt(TTML_EventManager->subCache, 1, (void**)&temp_ttml_page2)) == CWB_SUCCESS)
                        {
                            if(ll_eq(temp_ttml_page1->page_start,temp_ttml_page2->page_start))
                            {
                                merge_TextPages(temp_ttml_page1,temp_ttml_page2);
                                merge_ImagePages(temp_ttml_page1,temp_ttml_page2);

                                (void)CWB_arrayRemoveElt(TTML_EventManager->subCache,1);
                            }
                            else
                            {
                                break;
                            }
                        }
#endif
                        decoder->pTTMLpage = temp_ttml_page1;

                        start_time.low = decoder->pTTMLpage->page_start.low;
                        start_time.high = decoder->pTTMLpage->page_start.high;
                        end_time.low   = decoder->pTTMLpage->page_end.low;
                        end_time.high   = decoder->pTTMLpage->page_end.high;

                        timeout = (uint32_t)decoder->pTTMLpage->page_displayDuration;

#ifdef ENABLE_TTML_SUBTITLES
                        if(((errorCWB = CWB_arrayGetElt(TTML_EventManager->subCache, 1, (void**)&temp_ttml_page2)) == CWB_SUCCESS))
                        {
                            CAPPRES_PRINT_I(("temp_ttml_page2->page_start.low = %d, temp_ttml_page2->page_start.high = %d, current page start_time.low = %d, start_time.high = %d, decoder->pTTMLpage->page_displayDuration = %d", temp_ttml_page2->page_start.low, temp_ttml_page2->page_start.high, start_time.low, start_time.high, decoder->pTTMLpage->page_displayDuration));

                            page_time_gap = ll_sub(temp_ttml_page2->page_start, temp_ttml_page1->page_end);
                            page_diff = ll_low(page_time_gap);
                            CAPPRES_PRINT_I(("page_diff = %x, page_diff = %d", page_diff, page_diff));
                            if(page_diff <= 20U)
                            {
                                /*decrease by 20ms to consider the time for characters decoding for next page */
                                if(((uint32_t)decoder->pTTMLpage->page_displayDuration) > 20U)
                                {
                                    CAPPRES_PRINT_I(("===== Adjusting Duration ===="));
                                    timeout = (uint32_t)(decoder->pTTMLpage->page_displayDuration - 20/*reduce 20 ms from the display duration to handle the display processing time */);
                                }
                            }
                        }
#endif

                        CAPPRES_PRINT_I(("start_time.low[0x%x] start_time.high[0x%x] end_time.low[0x%x] end_time.high[0x%x] timeout[0x%x]",
                                                        start_time.low,
                                                        start_time.high,
                                                        end_time.low,
                                                        end_time.high,
                                                        timeout));

                        /* output the page,the subt string memory will be released by the display function*/
                        if (reader->output_func)
                        {
                            reader->output_func(decoder);
                        }

                        (void) CWB_arrayRemoveElt(TTML_EventManager->subCache, 0);

                        if (!(SYSTEM_STATUS_IS_OK(CAPPRES_GetInstanceTagUsingReader(reader->EventManager, &hori_subt_instance))))
                        {
                            CAPPRES_PRINT_E(("Can't Get InstanceTagUsingReader:[%p]", reader));
                        }
                        else
                        {
                            alarm_info.is_absolute = false;
                            alarm_info.alarm_data.rel_info.user_data = hori_subt_instance;
                            alarm_info.alarm_data.rel_info.is_repeating = false;
                            alarm_info.alarm_data.rel_info.callback = CAPPRES_HORI_SUBT_reader_DisplayTimeoutCallback;
                            alarm_info.alarm_data.rel_info.timeout = timeout;

                            reader->displayTimeout_end = end_time;

                            CAPPRES_PRINT_I(("timeout[0x%x]",timeout));

                            status = SYSTEMALARM_Set(&alarm_info,&TTML_EventManager->Pending_TimerId);

                            if (!(SYSTEM_STATUS_IS_OK (status)))
                            {
                              CAPPRES_PRINT_E(("Can't set the Alarm"));
                              status = CAPPRES_STATUS_ERROR;
                            }
                            else
                            {
                                /* below code is to control subtitle display during pause, resume and trick play */
                                TTML_EventManager->page_timer_active = TRUE;
                                /* page end time is stored in reader->displayTimeout_end. This can be used for time left over time calculation,
                                if pause/resume is called during page display */

                                /* Above code is to control subtitle display during pause, resume and trick play */

                                CAPPRES_PRINT_I(("ALARM SET with Pending_TimerId:[%u]", TTML_EventManager->Pending_TimerId));
                            }
#if 0

                             /* Create a timer for the next page */
                            nbPages = (int) CWB_ARRAY_LENGTH (TTML_EventManager->subCache);
                            CAPPRES_PRINT_I(("No of Pages:[0x%x]", nbPages));
                            if(nbPages != 0)
                            {
                                CAPPRES_HORI_SUBT_TTML_Page pTempHorizontal_Sub_Details;
                                (void) CWB_arrayGetElt(TTML_EventManager->subCache, 0, (void **)&pTempHorizontal_Sub_Details);

                                if(pTempHorizontal_Sub_Details)
                                {
                                    CAPPRES_PRINT_I(("pTempHorizontal_Sub_Details->page_start.low[0x%x] pTempHorizontal_Sub_Details->page_start.high[0x%x] pTempHorizontal_Sub_Details->page_end.low[0x%x] pTempHorizontal_Sub_Details->page_end.high[0x%x]",
                                                                    pTempHorizontal_Sub_Details->page_start.low,
                                                                    pTempHorizontal_Sub_Details->page_start.high,
                                                                    pTempHorizontal_Sub_Details->page_end.low,
                                                                    pTempHorizontal_Sub_Details->page_end.high));

                                    /*if start of 2nd page less than end of first page set display duartion of first =start of 2nd - start of first*/
                                    if(ll_le(pTempHorizontal_Sub_Details->page_start, end_time))
                                    {
                                        reader->displayTimeout_end = int2ll(0);
                                        alarmInfo.alarm_data.rel_info.timeout = CAPPRES_ConvertPtsToMilliSeconds(ll_sub(pTempHorizontal_Sub_Details->page_start,start_time));
                                        alarmInfo.alarm_data.rel_info.callback = CAPPRES_HORI_SUBT_reader_TimerCallback;
                                    }

                                    CAPPRES_PRINT_I(("Add Timer - delay = [0x%x] - [0x%x] pending pages(s)", alarmInfo.alarm_data.rel_info.timeout, nbPages));
                                }
                                else
                                {
                                    CAPPRES_PRINT_I(("Setting Timeout alarm delay[0x%x] to clear the screen", (uint32_t)alarmInfo.alarm_data.rel_info.timeout));
                                }
                            }
                            else
                            {
                               /*CAPPRES_PRINT_I(("Setting Timeout alarm delay[0x%x] to clear the screen", (uint32_t)decoder->phorizontal_Sub_Details->displayDuration));*/
                            }

                            status = SYSTEMALARM_Set(&alarmInfo,&TTML_EventManager->Pending_TimerId);
                            if (!(SYSTEM_STATUS_IS_OK (status)))
                            {
                              CAPPRES_PRINT_W(("Can't set the Alarm"));
                              status = CAPPRES_STATUS_ERROR;
                            }
                            CAPPRES_PRINT_I(("ALARM SET with Pending_TimerId:[%u]", TTML_EventManager->Pending_TimerId));
#endif
                        }
                    }
                }

            }
        }

        (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizon_subt_reader_mutex);
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_HandleTimerCBEvent");
    return;
}


static void CAPPRES_HORI_SUBT_TTML_reader_HandleTimeOutCBEvent (SYSTEMALARM_ALARM_HANDLE CBAlarmhandle, void* aCallbackData)
{
    CAPPRES_HORI_SUBT_TTML_Reader   reader =(CAPPRES_HORI_SUBT_TTML_Reader)aCallbackData;
    CAPPRES_HORI_SUBT_TTML_Decoder  decoder =  (CAPPRES_HORI_SUBT_TTML_Decoder)reader->output;
    SYSTEM_STATUS                   status;
    CAPPRES_HORI_SUBT_EventManager  TTML_EventManager = reader->EventManager;
    uint32_t                        hori_subt_instance = 0u;
#ifdef ENABLE_TTML_SUBTITLES
     int32_t                  presentation_delay;
#endif
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_HandleTimeOutCBEvent");

    status = SYSTEMUTIL_THR_MutexLock (&cappres_horizon_subt_reader_mutex);
    if (SYSTEM_STATUS_IS_OK (status))
    {
        if(TTML_EventManager->Pending_TimerId != CBAlarmhandle)
        {
            CAPPRES_PRINT_I(("Timeout Alarm CB received for Cancelled Alarm -Skip HandleTimerCBEvent CB_Alarm:[%u] Pending_Alarm:[%u]"
                                                        , CBAlarmhandle
                                                        , TTML_EventManager->Pending_TimerId));
        }
        else
        {
            int nbPages=0;
            SYSTEMALARM_ALARM_INFO         alarmInfo;

            TTML_EventManager->Pending_TimerId = SYSTEMALARM_HANDLE_ILLEGAL;

            nbPages = (int) CWB_ARRAY_LENGTH (TTML_EventManager->subCache);

            CAPPRES_PRINT_I(("No of Pages:[0x%x]", nbPages));

            if(nbPages != 0)
            {
                CAPPRES_HORI_SUBT_TTML_Page pTempHorizontal_Sub_Details;
                (void) CWB_arrayGetElt(TTML_EventManager->subCache, 0, (void **)&pTempHorizontal_Sub_Details);

                if (!(SYSTEM_STATUS_IS_OK(CAPPRES_GetInstanceTagUsingReader(reader->EventManager, &hori_subt_instance))))
                {
                    CAPPRES_PRINT_E(("Can't Get InstanceTagUsingReader:[%p]", reader));
                }
                else if(pTempHorizontal_Sub_Details)
                {

                    alarmInfo.is_absolute = false;
                    alarmInfo.alarm_data.rel_info.user_data = hori_subt_instance;
                    alarmInfo.alarm_data.rel_info.is_repeating = false;
                    alarmInfo.alarm_data.rel_info.callback = CAPPRES_HORI_SUBT_reader_TimerCallback;
                    if(ll_eqz(reader->displayTimeout_end))
                    {
                        CAPPRES_PRINT_E(("display time out end is 0 should not happen?"));
                        alarmInfo.alarm_data.rel_info.timeout = 100u;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("pTempHorizontal_Sub_Details->page_start.low[0x%x] pTempHorizontal_Sub_Details->page_start.high[0x%x] pTempHorizontal_Sub_Details->page_end.low[0x%x] pTempHorizontal_Sub_Details->page_end.high[0x%x]",
                                                        pTempHorizontal_Sub_Details->page_start.low,
                                                        pTempHorizontal_Sub_Details->page_start.high,
                                                        pTempHorizontal_Sub_Details->page_end.low,
                                                        pTempHorizontal_Sub_Details->page_end.high));


                        alarmInfo.alarm_data.rel_info.timeout = CAPPRES_ConvertPtsToMilliSeconds(ll_sub(pTempHorizontal_Sub_Details->page_start,reader->displayTimeout_end));

#ifdef ENABLE_TTML_SUBTITLES
#if 0//TODO:Can use below function too
                        alarmInfo.alarm_data.rel_info.timeout = (Card32)cappress_check_for_validpage_and_calculate_delay(reader, &page_found);
#endif
                        /* TTML: Inside CAPPRES_HORI_SUBT_TTML_reader_HandleTimeOutCBEvent(), no need to checkfor valid page.
                        Ideally the 0th entry available in the CWB array should be valid. So not doing valid page check.
                        Just setting time for the page at index 0. */
                        presentation_delay = CAPPRES_HORI_SUBT_TTML_ComputeDelay(decoder, pTempHorizontal_Sub_Details->page_start);

                        if(presentation_delay >= 0)
                        {
                            CAPPRES_PRINT_W(("alarmInfo.alarm_data.rel_info.timeout:[%u]. Now replace it with presentation_delay. presentation_delay = %d", alarmInfo.alarm_data.rel_info.timeout, presentation_delay));

                            alarmInfo.alarm_data.rel_info.timeout = presentation_delay;
                        }
                        else
                        {
                            CAPPRES_PRINT_W(("presentation delay is less than 0(%d). try reducing this from page duration.  pTempHorizontal_Sub_Details->page_displayDuration = %d", presentation_delay, pTempHorizontal_Sub_Details->page_displayDuration));

                            alarmInfo.alarm_data.rel_info.timeout = 0;
                            pTempHorizontal_Sub_Details->page_displayDuration = pTempHorizontal_Sub_Details->page_displayDuration + presentation_delay ;

                            if(pTempHorizontal_Sub_Details->page_displayDuration < 0)
                            {
                                pTempHorizontal_Sub_Details->page_displayDuration = 0;
                            }

                            CAPPRES_PRINT_W(("New display duration for the page = %d", pTempHorizontal_Sub_Details->page_displayDuration));
                        }
#endif

                        CAPPRES_PRINT_I(("alarmInfo.alarm_data.rel_info.timeout:[0x%x]", alarmInfo.alarm_data.rel_info.timeout));

                        reader->displayTimeout_end = int2ll(0);
                    }
                    status = SYSTEMALARM_Set(&alarmInfo,&TTML_EventManager->Pending_TimerId);
                    if (!(SYSTEM_STATUS_IS_OK (status)))
                    {
                      CAPPRES_PRINT_E(("Can't set the Alarm"));
                      status = CAPPRES_STATUS_ERROR;
                    }
                    else
                    {
                        /* below code is to control subtitle display during pause, resume and trick play */
                        TTML_EventManager->PTS_timer_active = TRUE;
                       /* Above code is to control subtitle display during pause, resume and trick play */

                        CAPPRES_PRINT_I(("ALARM SET with Pending_TimerId:[0x%x]", TTML_EventManager->Pending_TimerId));
                    }

                }
                else
                {
                    /*misra*/
                }
            }
            else
            {
                CAPPRES_PRINT_I(("No pages in CWB array"));
            }

        }

        /*stop the currently displayed page*/
        decoder->display->disp_stop(decoder->display->display);

        (void) SYSTEMUTIL_THR_MutexUnlock(&cappres_horizon_subt_reader_mutex);

    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_HandleTimeOutCBEvent");
}

#ifndef ENABLE_TTML_SUBTITLES
static void CAPPRES_HORI_SUBT_TTML_decoder_Create_Layout( GFX_FONT_Font   fontObject,
                                                                                                                        GFX_FONT_Layout *layout,
                                                                                                                        const char * Layout_String,
                                                                                                                        uint32_t ui32StringSize,
                                                                                                                        uint32_t* LayoutWidth,
                                                                                                                        int32_t  *adjustY)
{
    SYSTEM_STATUS           status    = CAPPRES_SUBT_TRACK_STATUS_OK;
    GFX_FONT_Bounds         bounds;
    GFX_FONT_Metrics        metrics;

    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_decoder_Create_Layout"));
    *LayoutWidth = 0U;

    if ( *layout == NULL )
    {
        status = GFX_FONT_LAYOUT_Create(fontObject, (const void*)Layout_String, (int32_t)ui32StringSize, layout);
    }
    else
    {
        status = GFX_FONT_LAYOUT_SetText (*layout, fontObject, (const void*)Layout_String, (int32_t)ui32StringSize );
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        CAPPRES_PRINT_W(("Not able to Create a layout or Didn't set Text to the layout\n"));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(GFX_FONT_LAYOUT_GetBounds(*layout,&bounds)))
        {
            CAPPRES_PRINT_E(("GFX_FONT_LAYOUT_GetBounds call is failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(GFX_FONT_GetMetrics(gfontObject_StyleRegular,&metrics)))
        {
            CAPPRES_PRINT_E(("GFX_FONT_GetMetrics call is failed"));
        }
        else
        {
            *LayoutWidth = (uint32_t)(bounds.advance_x);
            *adjustY     = (metrics.height - bounds.height)/2;


            CAPPRES_PRINT_I(("adjustY:[%d]", *adjustY));

            CAPPRES_PRINT_I(("Bounds for the layout adjust_x:[%d] adjust_y:[%d] width:[%d] height:[%d] advance_x:[%d] advance_y:[%d]\n"
                                        ,bounds.adjust_x
                                        ,bounds.adjust_y
                                        ,bounds.width
                                        ,bounds.height
                                        ,bounds.advance_x
                                        ,bounds.advance_y));

            CAPPRES_PRINT_I(("Metrics for the font metrics.ascent:[%d] metrics.descent:[%d] metrics.height:[%d] metrics.leading:[%d]\n"
                                        ,metrics.ascent
                                        ,metrics.descent
                                        ,metrics.height
                                        ,metrics.leading));
        }
    }

    CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_decoder_Create_Layout"));
}
#endif

static void CAPPRES_HORI_SUBT_TTML_decoder_Store_Bitmap_Info(CAPPRES_HORI_SUBT_TTML_PARSER_INFO_P ParserInfo_p,
                                                                                    uint32_t regionWidth,
                                                                                    uint8_t *splitedLinesCount)
{
    uint32_t i;
    uint32_t ui32StringSize = 0U;
    uint32_t ui32PrevRowSize = 0U;
    uint32_t ui32RemainingStringSize = 0U;
    uint32_t ui32RowSize = 0U;
    uint32_t ui32AvailLayoutSize = 0U;
    uint32_t ui32ActualLayoutWidth =0U;
    uint32_t ui32CurLayoutWidth =0U;

    CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P CurBitmapInfo_p = NULL;

    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_decoder_Store_Bitmap_Info"));
    do
    {
        ++ParserInfo_p->ui32numBitmap;
        i = ParserInfo_p->ui32numBitmap-1U;
        if ( ParserInfo_p->ui32numBitmap >  INITIAL_BITMAP_NUM_TTML)
        {
            CAPPRES_PRINT_W(("Bitmap Info Array exceeded, so dropping bitmaps"));
            --ParserInfo_p->ui32numBitmap;
            break;
        }
        CurBitmapInfo_p = (CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P )TTML_gBitmapInfo_p + i;

        CurBitmapInfo_p->StartIndex = ParserInfo_p->ui32Startindex;
        CurBitmapInfo_p->RowIndex = ParserInfo_p->ui32RowIndex;
        CurBitmapInfo_p->FontColor = ParserInfo_p->ui32FontColor;
        CurBitmapInfo_p->BackgroundColor = ParserInfo_p->ui32BackgroundColor;
        CurBitmapInfo_p->fontSize = ParserInfo_p->fontSize;
        CurBitmapInfo_p->Font_style = ParserInfo_p->FontStyle;

        CurBitmapInfo_p->regionWidth = ParserInfo_p->regionWidth;
        CurBitmapInfo_p->regionHeight= ParserInfo_p->regionHeight;
        CurBitmapInfo_p->originX = ParserInfo_p->originX;
        CurBitmapInfo_p->originY = ParserInfo_p->originY;
        CurBitmapInfo_p->textAlignment = ParserInfo_p->textAlignment;
        CurBitmapInfo_p->isDefaultRegion = ParserInfo_p->isDefaultRegion;

        CurBitmapInfo_p->isOutlinePresent = ParserInfo_p->isOutlinePresent;
        CurBitmapInfo_p->textOutLine.Color = ParserInfo_p->textOutLine.Color;
        CurBitmapInfo_p->textOutLine.Thickness = ParserInfo_p->textOutLine.Thickness;
        CurBitmapInfo_p->textOutLine.BlurRadius = ParserInfo_p->textOutLine.BlurRadius;
        CurBitmapInfo_p->displayAlignment = ParserInfo_p->displayAlignment;


        ui32StringSize = ParserInfo_p->ui32CurrentIndex -ParserInfo_p->ui32Startindex;

        ui32PrevRowSize = 0U;

        if (i>0U)
        {
            if (((TTML_gBitmapInfo_p + (i-1U))->regionWidth == CurBitmapInfo_p->regionWidth) &&
               ((TTML_gBitmapInfo_p + (i-1U))->regionHeight == CurBitmapInfo_p->regionHeight) &&
               ((TTML_gBitmapInfo_p + (i-1U))->originX == CurBitmapInfo_p->originX) &&
               ((TTML_gBitmapInfo_p + (i-1U))->originY == CurBitmapInfo_p->originY))
            {
                if (CurBitmapInfo_p->RowIndex == (TTML_gBitmapInfo_p + (i-1U))->RowIndex)
                {
                    ui32PrevRowSize =  (TTML_gBitmapInfo_p + (i-1U))->RowSize;
                }
            }
            else
            {
                CAPPRES_PRINT_I(("Got the same region bitmap"));
            }

        }

#ifndef ENABLE_TTML_SUBTITLES
        (void )CAPPRES_HORI_SUBT_TTML_decoder_Create_Layout( gfontObject_StyleRegular
                                                                           , &(CurBitmapInfo_p->layout)
                                                                           , ( ParserInfo_p ->Buffer+CurBitmapInfo_p->StartIndex )
                                                                           , ui32StringSize
                                                                           , &ui32CurLayoutWidth
                                                                           , &(CurBitmapInfo_p->adjustY));
#else
        GetTTMLSubStringWidth(( ParserInfo_p ->Buffer+CurBitmapInfo_p->StartIndex ), ui32StringSize, CurBitmapInfo_p->fontSize, CurBitmapInfo_p->isOutlinePresent, CurBitmapInfo_p->textOutLine.Thickness, &ui32CurLayoutWidth);
#endif

        ui32RowSize = ui32PrevRowSize + ui32CurLayoutWidth;
        ui32ActualLayoutWidth = ui32CurLayoutWidth;


        if(ui32RowSize > (uint32_t)regionWidth)
        {
            uint32_t ui32Index = 0U;
            uint32_t ui32CurrentStringSize= ui32StringSize;
            bool bIsStringDivided= false;

            ui32AvailLayoutSize = ((uint32_t)regionWidth) - ui32PrevRowSize;

            for( ui32Index= 1U; ui32Index <ui32StringSize; ++ui32Index)
            {
                if( ParserInfo_p ->Buffer[( ParserInfo_p->ui32CurrentIndex -ui32Index )] == 0x20)
                {
                    ui32CurrentStringSize = ui32StringSize -ui32Index;

#ifndef ENABLE_TTML_SUBTITLES
                    (void )CAPPRES_HORI_SUBT_TTML_decoder_Create_Layout( gfontObject_StyleRegular
                                                                                           , &(CurBitmapInfo_p->layout)
                                                                                           , ( ParserInfo_p ->Buffer+CurBitmapInfo_p->StartIndex )
                                                                                           , ui32CurrentStringSize
                                                                                           , &ui32CurLayoutWidth
                                                                                           , &(CurBitmapInfo_p->adjustY));
#else
                    GetTTMLSubStringWidth(( ParserInfo_p ->Buffer+CurBitmapInfo_p->StartIndex ), ui32CurrentStringSize, CurBitmapInfo_p->fontSize, CurBitmapInfo_p->isOutlinePresent, CurBitmapInfo_p->textOutLine.Thickness, &ui32CurLayoutWidth);
#endif
                    if (ui32CurLayoutWidth <= ui32AvailLayoutSize)
                    {
                        bIsStringDivided = true;
                        break;
                    }
                }
            }
            if (!bIsStringDivided)
            {
                 if ( (!ui32PrevRowSize) && (ui32ActualLayoutWidth >= (uint32_t)regionWidth))
                 {
                    ui32CurrentStringSize = regionWidth/ gFontWidth;//TODO:Test this path with appropriate stream

#ifndef ENABLE_TTML_SUBTITLES
                    (void )CAPPRES_HORI_SUBT_TTML_decoder_Create_Layout( gfontObject_StyleRegular
                                                                                           , &(CurBitmapInfo_p->layout)
                                                                                           , ( ParserInfo_p ->Buffer+CurBitmapInfo_p->StartIndex )
                                                                                           , ui32CurrentStringSize
                                                                                           , &ui32CurLayoutWidth
                                                                                           , &(CurBitmapInfo_p->adjustY));
#else
                    GetTTMLSubStringWidth(( ParserInfo_p ->Buffer+CurBitmapInfo_p->StartIndex ), ui32CurrentStringSize, CurBitmapInfo_p->fontSize, CurBitmapInfo_p->isOutlinePresent, CurBitmapInfo_p->textOutLine.Thickness, &ui32CurLayoutWidth);
#endif
                    CurBitmapInfo_p->LayoutWidth= ui32CurLayoutWidth;
                    CurBitmapInfo_p->RowSize= ui32CurLayoutWidth;
                    CurBitmapInfo_p->StringSize =ui32CurrentStringSize;

                    ui32RemainingStringSize =ui32StringSize - ui32CurrentStringSize;
                    ParserInfo_p->ui32Startindex += CurBitmapInfo_p->StringSize;
#ifdef ENABLE_TTML_SUBTITLES
                    CurBitmapInfo_p->subtStringSize = ui32CurrentStringSize;
                    CurBitmapInfo_p->subtString = ParserInfo_p->Buffer;
                    (*splitedLinesCount)++;
#endif
                 }
                 else
                 {

                    --ParserInfo_p->ui32numBitmap;
                    ui32RemainingStringSize = ui32StringSize;
                 }
            }
            else
            {
                ui32RowSize = ui32PrevRowSize + ui32CurLayoutWidth;
                ui32RemainingStringSize = ui32StringSize - ui32CurrentStringSize;

                CurBitmapInfo_p->LayoutWidth= ui32CurLayoutWidth;
                CurBitmapInfo_p->RowSize= ui32RowSize;
                CurBitmapInfo_p->StringSize =ui32CurrentStringSize;

                ParserInfo_p->ui32Startindex += CurBitmapInfo_p->StringSize;
#ifdef ENABLE_TTML_SUBTITLES
                CurBitmapInfo_p->subtStringSize = ui32CurrentStringSize;
                CurBitmapInfo_p->subtString = ParserInfo_p->Buffer;
                (*splitedLinesCount)++;
#endif
            }
            ++ParserInfo_p->ui32RowIndex;
        }
        else
        {
#ifdef ENABLE_TTML_SUBTITLES
        CurBitmapInfo_p->subtStringSize = ui32StringSize;
        CurBitmapInfo_p->subtString = ParserInfo_p->Buffer + (ParserInfo_p->ui32Startindex);
#endif
            CurBitmapInfo_p->LayoutWidth= ui32CurLayoutWidth;
            CurBitmapInfo_p->StringSize = ui32StringSize;
            CurBitmapInfo_p->RowSize= ui32RowSize;

            ui32RemainingStringSize =0U;
        }
    }while (ui32RemainingStringSize!=0U);

    CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_decoder_Store_Bitmap_Info"));

}

static void CAPPRES_HORI_SUBT_TTML_decoder_draw_bitmaps(CAPPRES_HORI_SUBT_TTML_Decoder decoder)
{
    uint32_t ui32BitmapCount = 0U;

    uint32_t regionBitmapCount=0U;

    uint32_t i=0;

    uint32_t regionWidth=0U;
    uint32_t regionHeight=0U;
    uint32_t xOrigin=0U;
    uint32_t yOrigin=0U;

    CAPPRES_HORI_SUBT_TTML_PARSER_INFO_P    ParserInfo_p = NULL;

    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_decoder_draw_bitmaps"));

    ParserInfo_p = &(decoder->ParserInfo);
    /*Buffer = decoder->ParserInfo.Buffer;*/

    ui32BitmapCount = ParserInfo_p->ui32numBitmap;

    if(ui32BitmapCount > 0)
    {
        regionWidth = TTML_gBitmapInfo_p[0].regionWidth;
        regionHeight = TTML_gBitmapInfo_p[0].regionHeight;

        xOrigin = TTML_gBitmapInfo_p[0].originX;
        yOrigin = TTML_gBitmapInfo_p[0].originY;

        regionBitmapCount = 1U;

        for(i=1U;i<ui32BitmapCount;i++)
        {
            if((TTML_gBitmapInfo_p[i].regionWidth != regionWidth) || (TTML_gBitmapInfo_p[i].regionHeight != regionHeight) || (TTML_gBitmapInfo_p[i].originX != xOrigin) || (TTML_gBitmapInfo_p[i].originY != yOrigin))
            {
                /*new region*/
                draw_regionBitmaps(decoder,regionBitmapCount,i-1U);

                regionBitmapCount = 1U;

                /*copy new region properties*/
                regionWidth = TTML_gBitmapInfo_p[i].regionWidth;
                regionHeight = TTML_gBitmapInfo_p[i].regionHeight;
                xOrigin = TTML_gBitmapInfo_p[i].originX;
                yOrigin = TTML_gBitmapInfo_p[i].originY;
            }
            else
            {
                /*same region*/
                ++regionBitmapCount;
            }
        }
        draw_regionBitmaps(decoder,regionBitmapCount,i-1U);
    }

    CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_decoder_draw_bitmaps"));

}


static void draw_regionBitmaps(CAPPRES_HORI_SUBT_TTML_Decoder decoder,uint32_t regionBitmapCount,uint32_t lastIndex)
{
    uint32_t ui32BitmapCount = regionBitmapCount;
#ifndef ENABLE_TTML_SUBTITLES
    uint32_t ui32NumRow = 0U;
    uint32_t ui32Bitmap_Xpos = 0U;
    uint32_t ui32PrevRowIndex = 0U;
    uint32_t ui32RowStart_Xpos= 0U;
    uint32_t ui32RowStart_Ypos = 0U;
    GFX_FONT_Metrics metrics;
#endif
    CAPPRES_HORI_SUBT_Display  disp;
    CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P CurBitmapInfo_p;

    CAPPRES_PRINT_FN_ENTRY("draw_regionBitmaps");
    disp = decoder->display;


    if (ui32BitmapCount > 0)
    {
            CurBitmapInfo_p = &TTML_gBitmapInfo_p[lastIndex];
#ifndef ENABLE_TTML_SUBTITLES
        ui32NumRow = TTML_gBitmapInfo_p[lastIndex].RowIndex + 1U;

        ui32PrevRowIndex = ui32NumRow;

        for (;ui32BitmapCount > 0U;--ui32BitmapCount )
        {
            uint32_t ui32RowSize = 0U;
            uint32_t ui32RowIndex = 0U;
            uint32_t ui32LayoutWidth = 0U;


            CurBitmapInfo_p = &TTML_gBitmapInfo_p[lastIndex];

            ui32RowSize = CurBitmapInfo_p->RowSize;
            ui32RowIndex = CurBitmapInfo_p->RowIndex;
            ui32LayoutWidth = CurBitmapInfo_p->LayoutWidth;

            if (ui32PrevRowIndex != ui32RowIndex)
            {
                switch(CurBitmapInfo_p->textAlignment)
                {
                    case TEXTALIGN_CENTER:
                    {
                        ui32RowStart_Xpos=  CurBitmapInfo_p->originX +((CurBitmapInfo_p->regionWidth-ui32RowSize) /2U);
                    }
                    break;

                    case TEXTALIGN_LEFT:
                    {
                        ui32RowStart_Xpos = CurBitmapInfo_p->originX ;
                    }
                    break;

                    case TEXTALIGN_RIGHT:
                    {
                        ui32RowStart_Xpos = CurBitmapInfo_p->originX +(CurBitmapInfo_p->regionWidth - ui32RowSize);
                    }
                    break;

                    default:
                    {
                        CAPPRES_PRINT_W(("error never comes here"));
                    }
                    break;
                }
                (void)GFX_FONT_GetMetrics(gfontObject_StyleRegular,&metrics);
                ui32RowStart_Ypos =  ((CurBitmapInfo_p->originY + CurBitmapInfo_p->regionHeight) - (( (ui32NumRow - 1U) - ui32RowIndex ) * metrics.height) ) \
                - ((ui32NumRow -ui32RowIndex ) * ( (uint32_t)gFontVertSpace) );

                ui32PrevRowIndex = ui32RowIndex;
            }

            ui32Bitmap_Xpos = ui32RowStart_Xpos +  (ui32RowSize - ui32LayoutWidth);

            disp->disp_bitmap(disp->display,
                          (int)ui32Bitmap_Xpos,
                          (int)ui32RowStart_Ypos,
                          (int)ui32LayoutWidth,
                          (int)metrics.height,
                          CurBitmapInfo_p->layout,
                          CurBitmapInfo_p->FontColor,
                          CurBitmapInfo_p->BackgroundColor,
                          CurBitmapInfo_p->adjustY);

            --lastIndex;
        }
#else
        CAPPRES_HORI_SUBT_Display_TTML_Text(disp->display, CurBitmapInfo_p, ui32BitmapCount, decoder->pTTMLpage->totalRows);
#endif
    }

    CAPPRES_PRINT_FN_EXIT("draw_regionBitmaps");
}



static void CAPPRES_HORI_SUBT_TTML_decoder_prepare_bitmaps(CAPPRES_HORI_SUBT_TTML_Decoder decoder)
{
    CAPPRES_HORI_SUBT_TTML_PARSER_INFO_P ParserInfo_p;

    SYSTEMUTIL_DLIST_ListNode_t regionNode  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t textNode  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    uint8_t splitedLinesCount = 0;

    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_decoder_prepare_bitmaps"));
    if(decoder->pTTMLpage->totalRows == 0)
    {
        /*nothing to process exit*/
        return;
    }
    ParserInfo_p = &(decoder->ParserInfo);

    memset (ParserInfo_p, 0x00, sizeof(CAPPRES_HORI_SUBT_TTML_ParserInfoRec));
    memset (TTML_gBitmapInfo_p, 0x00, (size_t)INITIAL_BITMAP_STORAGE_SIZE_TTML);

    regionNode = SYSTEMUTIL_DLIST_First(decoder->pTTMLpage->textList);

     while(regionNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
     {
         CAPPRES_TTML_Region_List  regionData;

         uint32_t regionWidth = 0u;
         uint32_t max_row_size_ttml = 0u;
         uint32_t regionHeight = 0u;

         uint32_t xOrigin = 0u;
         uint32_t yOrigin = 0u;


         bool isDefaultRegion = false;


         regionData  = (CAPPRES_TTML_Region_List)SYSTEMUTIL_DLIST_NodeGet(regionNode);

         if(regionData)
         {
             ParserInfo_p->ui32FontColor = gFontColor;
             ParserInfo_p->FontStyle = GFX_FONT_StyleRegular;
             ParserInfo_p->ui32RowIndex = 0xffffffffu;

             if((regionData->pageExtent.width < 0) || (regionData->pageExtent.height< 0) || (regionData->pageOrigin.xPosition< 0) || (regionData->pageOrigin.yPosition < 0))
             {
#ifndef ENABLE_TTML_SUBTITLES
                 regionWidth = FRAME_WIDTH; /*TODO:need config*/
                 regionHeight = gBottomBoundry; /*TODO:need config*/
#else
/* Above code is commented and below code is added while porting to evolution. */
                 GetTTMLSubtScreenDimension(&regionWidth, &regionHeight);
                 ParserInfo_p->isDefaultRegion = true;
                 max_row_size_ttml = regionWidth - (regionWidth * TTML_SUB_REGION_LEFT_MARGIN_PERCENTAGE) - (regionWidth * TTML_SUB_REGION_RIGHT_MARGIN_PERCENTAGE);
#endif
                 xOrigin = 0u;
                 yOrigin = 0u;

                 isDefaultRegion = true;
             }
             else
             {
                 regionWidth = (uint32_t)regionData->pageExtent.width;
                 regionHeight= (uint32_t)regionData->pageExtent.height;
                 xOrigin = (uint32_t)regionData->pageOrigin.xPosition;
                 yOrigin = (uint32_t)regionData->pageOrigin.yPosition;
             }

             textNode = SYSTEMUTIL_DLIST_First(regionData->textList);

             while(textNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
             {
                 CAPPRES_TTML_Subtitle_DataTextImage textData = NULL;

                 textData = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(textNode);

                 if(textData)
                 {
                     if(textData->SubtDataType == TTML_SUBT_DATA_TYPE_TEXT)
                     {
                        CAPPRES_PRINT_I(("#####################################"));
                        CAPPRES_PRINT_I(("subtString=%s",textData->SubtData.subtTextData->subtString));
                        CAPPRES_PRINT_I(("bgcolor=0x%x",textData->SubtData.subtTextData->style.bgColor));
                        CAPPRES_PRINT_I(("fgcolor=0x%x",textData->SubtData.subtTextData->style.fgColor));
                        CAPPRES_PRINT_I(("#####################################"));
#if 0
                        printf("\n #####################################\n");
                        printf("\nsubtString=%s\n",textData->SubtData.subtTextData->subtString);
                        printf("\nsubtStringSize=%d\n",textData->SubtData.subtTextData->subtStringSize);
                        printf("\nbgcolor=0x%x\n", textData->SubtData.subtTextData->style.bgColor);
                        printf("\nfgcolor=0x%x\n", textData->SubtData.subtTextData->style.fgColor);
                        printf("\nregionWidth = %d\n", regionWidth);
                        printf("\nregionHeight = %d\n", regionHeight);
                        printf("\nxOrigin = %d\n", xOrigin);
                        printf("\nyOrigin = %d\n", yOrigin);
                        printf("\ntextData->SubtData.subtTextData->pageTextAlign =  %d\n", textData->SubtData.subtTextData->pageTextAlign);
                        printf("\n #####################################\n");
#endif

                        ParserInfo_p->Buffer = (char *)textData->SubtData.subtTextData->subtString;
                        ParserInfo_p->BufferSize = textData->SubtData.subtTextData->subtStringSize;
                        ParserInfo_p->ui32FontColor = textData->SubtData.subtTextData->style.fgColor;
                        ParserInfo_p->ui32BackgroundColor = textData->SubtData.subtTextData->style.bgColor;
                        ParserInfo_p->fontSize = textData->SubtData.subtTextData->style.fontSize;

                        if(-1 == textData->SubtData.subtTextData->style.textOutLine.Thickness)
                        {
                            ParserInfo_p->isOutlinePresent = FALSE;
                            ParserInfo_p->textOutLine.Color = 0;
                            ParserInfo_p->textOutLine.Thickness = 0;
                            ParserInfo_p->textOutLine.BlurRadius = 0;
                        }
                        else
                        {
                            ParserInfo_p->isOutlinePresent = TRUE;
                            ParserInfo_p->textOutLine.Color = textData->SubtData.subtTextData->style.textOutLine.Color;
                            ParserInfo_p->textOutLine.Thickness = textData->SubtData.subtTextData->style.textOutLine.Thickness;
                            ParserInfo_p->textOutLine.BlurRadius = textData->SubtData.subtTextData->style.textOutLine.BlurRadius;
                        }

                        ParserInfo_p->regionWidth = regionWidth;
                        ParserInfo_p->regionHeight = regionHeight;
                        ParserInfo_p->originX = xOrigin;
                        ParserInfo_p->originY = yOrigin;
                        ParserInfo_p->textAlignment = isDefaultRegion? (TEXTALIGN_CENTER) : (textData->SubtData.subtTextData->pageTextAlign);
                        ParserInfo_p->displayAlignment = isDefaultRegion? (DISPLAYALIGN_AFTER) : ( regionData->pageDisplayAlign);

                        if(textData->SubtData.subtTextData->isNewRow == true)
                        {
                            ParserInfo_p->ui32RowIndex = textData->SubtData.subtTextData->noOfEmptyLinesBeforeSubtitle + ParserInfo_p->ui32RowIndex +1u;
                         }
                        ParserInfo_p->ui32Startindex = 0u;
                        ParserInfo_p->ui32CurrentIndex = ParserInfo_p->BufferSize;

                        /* max_row_size_ttml ia calculated based on screen dimension */
                        CAPPRES_HORI_SUBT_TTML_decoder_Store_Bitmap_Info(ParserInfo_p,isDefaultRegion?max_row_size_ttml:regionWidth, &splitedLinesCount);
                     }
                 }

                 textNode = SYSTEMUTIL_DLIST_Next(regionData->textList,textNode);
             }
         }

        regionNode = SYSTEMUTIL_DLIST_Next(decoder->pTTMLpage->textList,regionNode);
     }

     decoder->num_bitmaps += (int)(ParserInfo_p->ui32numBitmap);
     decoder->pTTMLpage->totalRows += splitedLinesCount;/*total rows increases if any subtile strings are splitted*/
      CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_decoder_prepare_bitmaps"));
}


static void CAPPRES_HORI_SUBT_TTML_update_imageCount(CAPPRES_HORI_SUBT_TTML_Decoder decoder)
{
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_Count_t imageNodeCount = 0;
    CAPPRES_TTML_Subtitle_DataTextImage imageData = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    if((status = SYSTEMUTIL_DLIST_Count(decoder->pTTMLpage->imageList, &imageNodeCount)) != SYSTEMUTIL_STATUS_OK)
    {
        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_update_imageCount(): SYSTEMUTIL_DLIST_Count failed status=0x%x",status));
    }
    else
    {
        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_update_imageCount(): node_count=ox%x",imageNodeCount));

        node = SYSTEMUTIL_DLIST_First(decoder->pTTMLpage->imageList);

        while ( node != NULL)
        {
            imageData  = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(node);

            if (imageData->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE)
            {
                if (imageData->SubtData.subtImageData->imageData != NULL)
                {
                  decoder->num_bitmaps +=1;
                }
            }
            else
            {
                CAPPRES_PRINT_E(("FAILED TO GET IMAGE"));
            }
            node = SYSTEMUTIL_DLIST_Next(decoder->pTTMLpage->imageList,node);
        }
        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_update_imageCount(): num_bitmaps=ox%x", decoder->num_bitmaps));
    }
}

static SYSTEM_STATUS CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(CAPPRES_TTML_Subtitle_DataTextImage imageData,
                                                                                                bool *isDefaultRegion)
{
    SYSTEM_STATUS status = OK;
    extentStyle subtitleInputResolution;

    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea"));

    GetTTMLSubtScreenDimension((uint32_t*)&subtitleInputResolution.width, (uint32_t*)&subtitleInputResolution.height);

    *isDefaultRegion = false;

    CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): GetTTMLSubtScreenDimension() returned subtitleInputResolution.width = %d, subtitleInputResolution.height = %d", subtitleInputResolution.width, subtitleInputResolution.height) );

    CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): Origin: PIXEL values are: imageData->SubtData.subtImageData->pageOrigin.xPosition = %d, imageData->SubtData.subtImageData->pageOrigin.yPosition = %d, PERCENTAGE values are : imageData->SubtData.subtImageData->regionAreaInPercent.x = %f, imageData->SubtData.subtImageData->regionAreaInPercent.y = %f", imageData->SubtData.subtImageData->pageOrigin.xPosition, imageData->SubtData.subtImageData->pageOrigin.yPosition, imageData->SubtData.subtImageData->regionAreaInPercent.x, imageData->SubtData.subtImageData->regionAreaInPercent.y) );

    CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): Extent: PIXEL values are: imageData->SubtData.subtImageData->pageExtent.width = %d, imageData->SubtData.subtImageData->pageExtent.height = %d, PERCENTAGE values are : imageData->SubtData.subtImageData->regionAreaInPercent.w = %f, imageData->SubtData.subtImageData->regionAreaInPercent.h = %f", imageData->SubtData.subtImageData->pageExtent.width, imageData->SubtData.subtImageData->pageExtent.height, imageData->SubtData.subtImageData->regionAreaInPercent.w, imageData->SubtData.subtImageData->regionAreaInPercent.h) );

    if( (imageData->SubtData.subtImageData->regionAreaInPercent.w != -1) &&
        (imageData->SubtData.subtImageData->regionAreaInPercent.h != -1) )
    {
        /* Extent is specified as percentage in the input SMPTE XML file.*/
        imageData->SubtData.subtImageData->pageExtent.width = (subtitleInputResolution.width * imageData->SubtData.subtImageData->regionAreaInPercent.w) / (100 * FRCATIONS_LIMIT_IN_PERCENTAGE) ;
        imageData->SubtData.subtImageData->pageExtent.height = (subtitleInputResolution.height * imageData->SubtData.subtImageData->regionAreaInPercent.h) / (100 * FRCATIONS_LIMIT_IN_PERCENTAGE) ;

        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): Going to Use Extent percentage. Calculated Extent(w,h) = (%d,%d)", imageData->SubtData.subtImageData->pageExtent.width, imageData->SubtData.subtImageData->pageExtent.height) );
    }
    else if ((imageData->SubtData.subtImageData->pageExtent.height != -1) &&
    (imageData->SubtData.subtImageData->pageExtent.width != -1))
    {
        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): Extent is given in pixels. imageData->SubtData.subtImageData->pageExtent.width = %d, imageData->SubtData.subtImageData->pageExtent.height = %d", imageData->SubtData.subtImageData->pageExtent.width, imageData->SubtData.subtImageData->pageExtent.height) );
    }
    else
    {
        /* Extent(both pecentage and pixel value) is missing in the input SMPTE XML file.
        Use player default region for subtitle display. */
        uint16_t imageWidth = 0u;
        uint16_t imageHeight = 0u;

        status = GetImageDimension(imageData->SubtData.subtImageData->imageData,
                                        imageData->SubtData.subtImageData->imageDataSize,
                                        &imageWidth,
                                        &imageHeight);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            CAPPRES_PRINT_E(("FAILED TO READ THE IMAGE HEADER status[0X%X] ",status));
        }
        else
        {
            imageData->SubtData.subtImageData->pageExtent.width = imageWidth;
            imageData->SubtData.subtImageData->pageExtent.height = imageHeight;
        }

        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): Extent is not specified as percentage or pixels. Will use image width and height(w,h) = (%d,%d)", imageData->SubtData.subtImageData->pageExtent.width, imageData->SubtData.subtImageData->pageExtent.height) );
    }

    if( (imageData->SubtData.subtImageData->regionAreaInPercent.x != -1) &&
        (imageData->SubtData.subtImageData->regionAreaInPercent.y != -1) )
    {
        /* Origin is specified as percentage in the input SMPTE XML file.
        Convert it to screen coordinates to get subtitle x,y. */
        imageData->SubtData.subtImageData->pageOrigin.xPosition = (subtitleInputResolution.width * imageData->SubtData.subtImageData->regionAreaInPercent.x) / (100 * FRCATIONS_LIMIT_IN_PERCENTAGE) ;
        imageData->SubtData.subtImageData->pageOrigin.yPosition = (subtitleInputResolution.height * imageData->SubtData.subtImageData->regionAreaInPercent.y) / (100 * FRCATIONS_LIMIT_IN_PERCENTAGE) ;

        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): Going to Use Origin percentage. Calculated Origin coordinates(x,y) = (%d,%d), isDefaultRegion = %d", imageData->SubtData.subtImageData->pageOrigin.xPosition, imageData->SubtData.subtImageData->pageOrigin.yPosition, *isDefaultRegion) );
    }
    else if ( (imageData->SubtData.subtImageData->pageOrigin.xPosition != -1)
            && (imageData->SubtData.subtImageData->pageOrigin.yPosition != -1) )
    {
        /* Origin is specified as pixels in the input SMPTE XML file. Use it as it is. */
        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): Origin is given in pixels. imageData->SubtData.subtImageData->pageOrigin.xPosition = %d, imageData->SubtData.subtImageData->pageOrigin.yPosition = %d", imageData->SubtData.subtImageData->pageOrigin.xPosition, imageData->SubtData.subtImageData->pageOrigin.yPosition));
    }
    else
    {
        /* Origin(percentage or pixel values) is not specified in the input SMPTE XML file. Use player default origin values.
        Note: Below default values will be again modified in stdrawob.c while creating the image region. */
        imageData->SubtData.subtImageData->pageOrigin.xPosition = 0;
        imageData->SubtData.subtImageData->pageOrigin.yPosition = 0;
        *isDefaultRegion = true;

        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): Origin is not specified in the input SMPTE file as percentage or pixels. So, player default values will be used."));

    }

    CAPPRES_PRINT_I( ("Exiting CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(): imageData->SubtData.subtImageData->pageOrigin.xPosition = %d, imageData->SubtData.subtImageData->pageOrigin.yPosition = %d, imageData->SubtData.subtImageData->pageExtent.width = %d, imageData->SubtData.subtImageData->pageExtent.height = %d, isDefaultRegion = %d", imageData->SubtData.subtImageData->pageOrigin.xPosition, imageData->SubtData.subtImageData->pageOrigin.yPosition, imageData->SubtData.subtImageData->pageExtent.width, imageData->SubtData.subtImageData->pageExtent.height, *isDefaultRegion) ) ;

    CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_Update_DisplayArea"));

    return status;
}

//#define DBG_DUMP_IMAGE_DATA
#ifdef DBG_DUMP_IMAGE_DATA
void DBG_dumpImageDataToFile(uint8_t *imageData, uint32_t imageDataSize)
{
    FILE *fp;
    static int count = 0;
    char fileName[48];
    char fileNameExtn[8];

    CAPPRES_PRINT_I(("DBG_dumpImageDataToFile(): imageData[%p] imageDataSize[%p]\n", imageData, imageDataSize));
    strcpy(fileName, "/NDS/bin/images/dumpfile");
    sprintf(fileNameExtn, "%d.png", ++count);
    strcat(fileName, fileNameExtn);

    fp = fopen(fileName, "w");
    fwrite(imageData, 1, imageDataSize, fp);
    fclose(fp);
}
#endif

static SYSTEM_STATUS CAPPRES_HORI_SUBT_TTML_DrawTtmlImage(CAPPRES_TTML_Subtitle_DataTextImage imageData)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;
    bool isDefaultRegion = false;

    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_DrawTtmlImage"));

#ifdef DBG_DUMP_IMAGE_DATA
    DBG_dumpImageDataToFile(imageData->SubtData.subtImageData->imageData, imageData->SubtData.subtImageData->imageDataSize);
#endif

    /*Display region can be either in pixels or in percentage. */
    status = CAPPRES_HORI_SUBT_TTML_Update_DisplayArea(imageData, &isDefaultRegion);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        DrawTtmlImage((USHORT)(imageData->SubtData.subtImageData->pageOrigin.xPosition),
                        (USHORT)(imageData->SubtData.subtImageData->pageOrigin.yPosition),
                        (USHORT)(imageData->SubtData.subtImageData->pageExtent.width),
                        (USHORT)(imageData->SubtData.subtImageData->pageExtent.height),
                        isDefaultRegion,
                        imageData->SubtData.subtImageData->imageData,
                        imageData->SubtData.subtImageData->imageDataSize,
                        0/*imageData->SubtData.subtImageData->bgColor*/);/*keeping the code to fill background when image decode fails,
                                                                            uncomment, when bg color is used*/
    }
    else
    {
        CAPPRES_PRINT_E(("No region specified in the xml, and unable to read image width and height. Can't proceed with display!"));
    }

    CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_DrawTtmlImage"));

    return status;
}

void CAPPRES_HORI_SUBT_TTML_decoder_output( CAPPRES_HORI_SUBT_TTML_Decoder decoder)
{
    CAPPRES_TTML_Subtitle_DataTextImage imageData = NULL;
    CAPPRES_HORI_SUBT_Display  display = decoder->display;

    SYSTEMUTIL_DLIST_ListNode_t node  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_decoder_output"));

    decoder->num_bitmaps = 0;
    CAPPRES_HORI_SUBT_TTML_update_imageCount(decoder);
    CAPPRES_HORI_SUBT_TTML_decoder_prepare_bitmaps(decoder);

    CAPPRES_PRINT_I(("number of bitmaps[%d]",decoder->num_bitmaps));

    if (decoder->num_bitmaps)
    {
        node = SYSTEMUTIL_DLIST_First(decoder->pTTMLpage->imageList);
        while ( node != NULL)
        {
            imageData  = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(node);
            if (imageData->SubtDataType == TTML_SUBT_DATA_TYPE_TEXT)
            {
                CAPPRES_PRINT_E(("text data in image..serious problem?"));
            }
            else if (imageData->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE)
            {
                CAPPRES_PRINT_I(("SUBTITLE: DISPLAY-IMG: %u %u\n",
                    decoder->pTTMLpage->syncPTS.segment_starttimeInMilli.high,decoder->pTTMLpage->syncPTS.segment_starttimeInMilli.low));
                CAPPRES_HORI_SUBT_TTML_DrawTtmlImage(imageData);
            }
            else
            {
                CAPPRES_PRINT_I(("imageData -> SubtDataType is neither TTML_SUBT_DATA_TYPE_TEXT nor TTML_SUBT_DATA_TYPE_IMAGE "));
            }
            node = SYSTEMUTIL_DLIST_Next(decoder->pTTMLpage->imageList, node);
        }

        CAPPRES_HORI_SUBT_TTML_decoder_draw_bitmaps(decoder);
        display->disp_end( display->display );
    }
    destroy_ImageList(decoder->pTTMLpage);
    destroy_Textlist(decoder->pTTMLpage);
    CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_decoder_output"));
}


void CAPPRES_HORI_SUBT_TTML_reader_InsertTextSubtCache(CAPPRES_HORI_SUBT_TTML_Reader reader)
{
    SYSTEM_STATUS status;
    bool isTextListEmpty = false;

    CAPPRES_HORI_SUBT_TTML_Page page = reader->page;


    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_InsertTextSubtCache");

    status = SYSTEMUTIL_THR_MutexLock (&cappres_horizon_subt_reader_mutex);

    if (SYSTEM_STATUS_IS_OK (status))
    {
        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(page->textList,&isTextListEmpty)))
        {
            CAPPRES_PRINT_E(("error in getting Text List empty value"));
        }
        else if (isTextListEmpty == true)
        {
            CAPPRES_PRINT_I(("Text List is empty so, not inserting into CWB"));
            destroy_Textlist(page);
        }
        else
        {
            page->syncPTS.segment_starttimeInMilli = ((CAPPRES_HORI_SUBT_TTML_DecoderRec *)(reader->output))->segment_starttimeInMilli;
            CAPPRES_PRINT_I(("SUBTITLE: INSERT-TEXT: %u %u\n",
                ((CAPPRES_HORI_SUBT_TTML_DecoderRec *)(reader->output))->segment_starttimeInMilli.high,
                ((CAPPRES_HORI_SUBT_TTML_DecoderRec *)(reader->output))->segment_starttimeInMilli.low));

            CAPPRES_HORI_SUBT_TTML_reader_InsertCWB(reader);
        }

        (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizon_subt_reader_mutex);
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_InsertTextSubtCache");

}

void CAPPRES_HORI_SUBT_TTML_reader_InsertImageSubtCache(CAPPRES_HORI_SUBT_TTML_Reader reader)
{
    SYSTEM_STATUS status;
    bool isImageListEmpty = false;

    CAPPRES_HORI_SUBT_TTML_Page page = reader->page;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_InsertImageSubtCache");

    status = SYSTEMUTIL_THR_MutexLock (&cappres_horizon_subt_reader_mutex);

    if (SYSTEM_STATUS_IS_OK (status))
    {
        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(page->imageList,&isImageListEmpty)))
        {
            CAPPRES_PRINT_E(("error in getting Text List empty value"));
        }
        else if (isImageListEmpty == true)
        {
            CAPPRES_PRINT_I(("Text List is empty so, not inserting into CWB"));
            destroy_ImageList(page);
        }
        else
        {
            page->syncPTS.segment_starttimeInMilli = ((CAPPRES_HORI_SUBT_TTML_DecoderRec *)(reader->output))->segment_starttimeInMilli;
            CAPPRES_PRINT_I(("SUBTITLE: INSERT-IMAGE: %u %u\n",
                ((CAPPRES_HORI_SUBT_TTML_DecoderRec *)(reader->output))->segment_starttimeInMilli.high,
                ((CAPPRES_HORI_SUBT_TTML_DecoderRec *)(reader->output))->segment_starttimeInMilli.low));
            CAPPRES_HORI_SUBT_TTML_reader_InsertImageInCWB(reader);
        }

        (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizon_subt_reader_mutex);
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_InsertImageSubtCache");
}
static unsigned int convertByteArrayToInt32(uint8_t*buffer)
{
    unsigned int result = 0 ;

    if(is_big_endian() == TRUE)
        result = ((unsigned int)(buffer[3]<<24)  + (unsigned int)(buffer[2]<< 16) + (unsigned int)(buffer[1] << 8) + (unsigned int)(buffer[0]));
    else
        result = ((unsigned int)(buffer[0]<<24)  + (unsigned int)(buffer[1]<< 16) + (unsigned int)(buffer[2] << 8) + (unsigned int)(buffer[3]));

    return result;
}

/* returns the endianess of the system */
static bool is_big_endian(void)
{
    unsigned char  *val_8;
    unsigned short  val_16 = 0xFF00;
    bool big_endian = FALSE;

    val_8 = (unsigned char  *)&val_16;

    if (*val_8 == 0xFF)
    {
        CAPPRES_PRINT_I(("is_big_endian(): System is BIG Endian"));
        big_endian = TRUE;
    }
    else
    {
        CAPPRES_PRINT_I(("is_big_endian(): System is Little Endian"));
        big_endian = FALSE;
    }

    return big_endian;
}

static bool isImageTypePNG(uint8_t*data)
{
    bool result = false;
    if(!strncmp((const char*)data, (const char*)f_pngSignature, (size_t)PNG_SIGNATURE_LENGTH_IN_BYTES))
    {
        result = true;
    }
    return result;
}

#ifdef DBG_DUMP_IMAGE_DATA
void printfPageTime(CAPPRES_HORI_SUBT_TTML_Page page )
{
    uint32_t pageStartTimeInMilli = 0, pageEndTimeInMilli = 0;

    pageStartTimeInMilli = CAPPRES_ConvertPtsToMilliSeconds(page->page_start);
    pageEndTimeInMilli = CAPPRES_ConvertPtsToMilliSeconds(page->page_end);

    CAPPRES_PRINT_I(("New page( %d , %d )", pageStartTimeInMilli, pageEndTimeInMilli));
}

void printOverlappedPageStats(CAPPRES_HORI_SUBT_TTML_Page newPage , CAPPRES_HORI_SUBT_TTML_Page currentPage)
{
    uint32_t newPageStartTimeInMilli = 0, newPageEndTimeInMilli = 0;
    uint32_t currentPageStartTimeInMilli = 0, currentPageEndTimeInMilli = 0;
    CAPPRES_PRINT_I(("************************   There is overlap *****************************************"));

    newPageStartTimeInMilli = CAPPRES_ConvertPtsToMilliSeconds(newPage->page_start);
    newPageEndTimeInMilli = CAPPRES_ConvertPtsToMilliSeconds(newPage->page_end);
    currentPageStartTimeInMilli = CAPPRES_ConvertPtsToMilliSeconds(currentPage->page_start);
    currentPageEndTimeInMilli = CAPPRES_ConvertPtsToMilliSeconds(currentPage->page_end);

    CAPPRES_PRINT_I(("newPage( %d , %d ) currentPage( %d , %d )", newPageStartTimeInMilli, newPageEndTimeInMilli , 
                            currentPageStartTimeInMilli, currentPageEndTimeInMilli));
}
#endif

static bool areDuplicateImages(PNG_IDAT_CRC *idatCRC1, PNG_IDAT_CRC *idatCRC2)
{
    bool result = false;

    if( idatCRC1->pngImageCRCsCount &&
        (idatCRC1->pngImageCRCsCount == idatCRC2->pngImageCRCsCount))
    {
        int i = 0;
        result = true;
        for( i = 0 ; i < idatCRC1->pngImageCRCsCount ; i++)
        {
            if(idatCRC1->pngImageCRCs[i] != idatCRC2->pngImageCRCs[i])
            {
                result = false;
                break;
            }
        }
    }
    else
    {
        CAPPRES_PRINT_I(("areDuplicateImages(): idatCRC1 pngImageCRCsCount = %d, idatCRC1 pngImageCRCsCount = %d\n",idatCRC1->pngImageCRCsCount,
                                    idatCRC1->pngImageCRCsCount));
    }
    CAPPRES_PRINT_I(("areDuplicateImages(): %s", result ? "TRUE" : "FALSE"));
    return result;
}
/*
PNG image structure.

First 8 bytes holds PNG file signature.

    (decimal)           137 80  78  71  13  10  26  10
    (hexadecimal)       89  50  4e  47  0d  0a  1a  0a
    (ASCII C notation)  \211 P  N   G   \r  \n \032 \n

Remaining PNG image data is in chuncks (header, pallete, transparency, actual compressed image etc.)
      ___________________________________________________________________________________
     |              |             |                                       |             |
     | chunk length | chunk type  |<----------- chunck's data ----------->|  chunk CRC  |
     |              |             |                                       |             |
     |<--4 bytes--->|<--4 bytes-->|<----------- chunk length ------------>|<--4 bytes-->|
     ````````````````````````````````````````````````````````````````````````````````````
*/
static void extractAndUpdatePNGImageCRC(CAPPRES_TTML_Subtitle_DataTextImage imageData)
{
    uint8_t* imageDataBaseAddr = imageData->SubtData.subtImageData->imageData;
    uint8_t* imageDataCurrAddr = imageData->SubtData.subtImageData->imageData;
    uint32_t imageDataSize = imageData->SubtData.subtImageData->imageDataSize;
    uint32_t chunkType;
    uint32_t chunkLength;

    if(isImageTypePNG(imageDataCurrAddr) == false)
    {
        CAPPRES_PRINT_E(("extractAndUpdatePNGImageCRC(): imageData is not PNG!!!"));
        return;
    }
    imageData->SubtData.subtImageData->crc.pngImageCRCsCount = 0;
    imageDataCurrAddr += PNG_SIGNATURE_LENGTH_IN_BYTES; /*imageDataCurrAddr is point to first chunck's header signature*/
    for(;;)
    {
        BREAK_IF_CURR_ADDRESS_NOT_IN_RANGE(imageDataBaseAddr, imageDataCurrAddr, imageDataSize);
        chunkLength = convertByteArrayToInt32(imageDataCurrAddr);
        imageDataCurrAddr += PNG_CHUNK_LENGTH_IN_BYTES;
        BREAK_IF_CURR_ADDRESS_NOT_IN_RANGE(imageDataBaseAddr, imageDataCurrAddr, imageDataSize);
        chunkType = convertByteArrayToInt32(imageDataCurrAddr);
        imageDataCurrAddr += PNG_CHUNK_TYPE_LENGTH_IN_BYTES + chunkLength; /*imageDataCurrAddr is point to chunck's CRC*/
        if(chunkType == PNG_IEND)
            break;
        if(chunkType == PNG_IDAT) /*IDAT chunck represents image data*/
        {
            BREAK_IF_CURR_ADDRESS_NOT_IN_RANGE(imageDataBaseAddr, imageDataCurrAddr, imageDataSize);
            imageData->SubtData.subtImageData->crc.pngImageCRCs[imageData->SubtData.subtImageData->crc.pngImageCRCsCount] = convertByteArrayToInt32(imageDataCurrAddr);
            imageData->SubtData.subtImageData->crc.pngImageCRCsCount++;
            CAPPRES_PRINT_I(("\n %2d.CRC = %X\n", imageData->SubtData.subtImageData->crc.pngImageCRCsCount,
                                                    imageData->SubtData.subtImageData->crc.pngImageCRCs));
            if(imageData->SubtData.subtImageData->crc.pngImageCRCsCount == MAX_IMAGE_CRC_LIMIT)
                break;
        }
        imageDataCurrAddr += PNG_CHUNK_CRC_LENGTH_IN_BYTES; /*imageDataCurrAddr is point to next chunck's header signature*/
    }
    if(imageData->SubtData.subtImageData->crc.pngImageCRCsCount == 0)
    {
        CAPPRES_PRINT_E(("extractAndUpdatePNGImageCRC(): imageData does not contain PNG!!! not acceptable"));
    }
}
static bool hasValidpageId(CAPPRES_HORI_SUBT_TTML_Page page)
{
    bool result = true;
    
    if(page->is_page_id_present)
    {
        if(!strncmp((const char*)page->page_id, (const char*)"empty-id", (size_t)MAX_PAGE_ID_LENGTH))
        {
            //empty-id means no img, so not valid pageID
            result = false;
        }
    }
    else
    {
        //page-id isn't populated at all, so not valid pageID
        result = false;
    }
    return result;
}

static bool arePagesSame(CAPPRES_HORI_SUBT_TTML_Page page1 , CAPPRES_HORI_SUBT_TTML_Page page2)
{
    bool result = false;

    if ((page1 != NULL) && (page1->imageList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) &&
        (page2 != NULL) && (page2->imageList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
#ifdef DBG_DUMP_IMAGE_DATA
        printOverlappedPageStats(page1, page2);
#endif
        SYSTEMUTIL_DLIST_ListNode_t node1 = SYSTEMUTIL_DLIST_First(page1->imageList);
        SYSTEMUTIL_DLIST_ListNode_t node2 = SYSTEMUTIL_DLIST_First(page2->imageList);

        if(node1 && node2)
        {
            CAPPRES_TTML_Subtitle_DataTextImage imageData1 = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(node1);
            CAPPRES_TTML_Subtitle_DataTextImage imageData2 = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(node2);

            if(imageData1->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE &&
                imageData2->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE)
            {
                if((hasValidpageId(page1) == false) || (hasValidpageId(page2) == false))
                {
                    if((imageData1->SubtData.subtImageData != NULL) && (imageData2->SubtData.subtImageData != NULL))
                    {
                        result = areDuplicateImages(&imageData1->SubtData.subtImageData->crc,
                                                        &imageData2->SubtData.subtImageData->crc);
                        CAPPRES_PRINT_I(("arePagesSame():comparing image CRCs and they are %s", (result == true) ? "Same" : "Not Same"));
                    }
                    else
                    {
                        result = false;
                        CAPPRES_PRINT_I(("arePagesSame():one of images is empty, so pages are %s", (result == true) ? "Same" : "Not Same"));
                    }
                }
                else if(!strncmp((const char*)page1->page_id, (const char*)page2->page_id, (size_t)MAX_PAGE_ID_LENGTH))
                {
                    CAPPRES_PRINT_I(("arePagesSame():page_id are same: page_id = %s", (const char*)page1->page_id));
                    result = true;
                }
                else
                {
                    CAPPRES_PRINT_I(("arePagesSame():page_id are NOT same: 1page_id = %s 2page_id = %s", (const char*)page1->page_id,
                                                                        (const char*)page2->page_id));
                }
                CAPPRES_PRINT_E(("arePagesSame():INFO[NOT Error]:: arePagesSame(): %s", (result == true) ? " yes " : " no "));
            }
            else
            {
                CAPPRES_PRINT_E(("arePagesSame(): pages contain No images, 1SubtDataType[%d] 2SubtDataType[%d]", imageData1->SubtDataType,
                                                                            imageData2->SubtDataType));
            }
        }
        else
        {
            CAPPRES_PRINT_E(("arePagesSame(): pages contain Invalid node1 %X node2 %X", node1, node2));
        }
    }
    else
    {
        CAPPRES_PRINT_I(("arePagesSame():  Invalid pages page1 %X page2 %X", page1, page2));
        if(page1 == NULL) CAPPRES_PRINT_E(("arePagesSame():  Invalid page1->imageList = NULL"));
        if(page2 == NULL) CAPPRES_PRINT_E(("arePagesSame():  Invalid page2->imageList = NULL"));
    }
    return result;
}
static void updateSMPTEImageCRC(CAPPRES_HORI_SUBT_TTML_Page page)
{
    SYSTEMUTIL_DLIST_ListNode_t node  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    if ((page != NULL) && (page->imageList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        CAPPRES_TTML_Subtitle_DataTextImage imageData = NULL;
        node = SYSTEMUTIL_DLIST_First(page->imageList);
        if(node)
        {
            imageData  = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(node);
            if(imageData->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE)
            {
                extractAndUpdatePNGImageCRC(imageData);
            }
            else
            {
               CAPPRES_PRINT_E(("updateSMPTEImageCRC(): imageData->SubtDataType != TTML_SUBT_DATA_TYPE_IMAGE [%X]\n", imageData->SubtDataType));
            }
        }
        else
        {
            CAPPRES_PRINT_E(("updateSMPTEImageCRC(): node is NULL  node = %x!!!!!", node));
        }
    }
    else
    {
        if(page == NULL)
        {
            CAPPRES_PRINT_E(("updateSMPTEImageCRC(): ERROR:page is NULL!!!"));
        }
        else
        {
            CAPPRES_PRINT_E(("updateSMPTEImageCRC(): ERROR:page->imageList is NULL!!!"));
        }
    }
}
/*
Validates the page against
    1. page start time
    2. dummy pages where no images.

       observation: those dummy pages has disply duration as 10 milliseconds)
            instead of validating page against minimum page duration(<10 milli), better to validate whether it has image list.
*/
static SYSTEM_STATUS validatePageForDisplay(CAPPRES_HORI_SUBT_TTML_Page page, CAPPRES_HORI_SUBT_TTML_Decoder decoder)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;

    if ((page != NULL) && (page->imageList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_First(page->imageList);
        if(node)
        {
            page->delay = CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay(decoder, page->page_start);

            CAPPRES_PRINT_I(("validatePageForDisplay(): page->delay[0x%x] page->system_pts.high[0x%x] page->system_pts.low[0x%x] page->page_start.high[0x%x] page->page_start.low[0x%x] page->page_end.high[0x%x] page->page_end.low[0x%x]",
                                            page->delay,
                                            page->system_pts.high,
                                            page->system_pts.low,
                                            page->page_start.high,
                                            page->page_start.low,
                                            page->page_end.high,
                                            page->page_end.low));
            if((int)(page->delay) > 0)
            {
                status = CAPPRES_STATUS_OK;
                CAPPRES_PRINT_I(("validatePageForDisplay: valid page"));
            }
            else
            {
                CAPPRES_PRINT_E(("validatePageForDisplay():page has invalid delay"));
            }
        }
        else
        {
            CAPPRES_PRINT_E(("validatePageForDisplay():page's node is NULL status = %d !!!", status));
        }
    }
    else
    {
        if(page == NULL)
        {
            CAPPRES_PRINT_E(("validatePageForDisplay(): ERROR:page is NULL!!!"));
        }
        else
        {
            CAPPRES_PRINT_E(("validatePageForDisplay(): ERROR:page->imageList is NULL!!!"));
        }
    }
    return status;
}
static void removePageFromCWBArrayAndDestroy(CWB_ArrayId array,
                                                            int pageIndex,
                                                            CAPPRES_HORI_SUBT_TTML_Page page)
{
    destroy_ImageList(page);
    destroy_Textlist(page);/*This is not required, just freeing up if there is any unexcpected memory leak*/
    CWB_arrayRemoveElt(array,pageIndex);
}
/*===========================================================================================================================================================
                        The following 13 possible scenarios are in "relative timeline" between "2 pages" (current page and new page)

    starts before:               |           case1          |          case2           |          case3       |            case4           |            case5           |
                 current page -> |      |-----------|       |        |------------|    |      |-----------|   |        |-----------|       |           |-----------|    |
                 new page  -->   |  |-------------------|   |    |----------------|    |  |---------|         |   |----|                   |   |----|                   |
--------------------------------------------------------------------------------------------------------------------------------------------------------------------------

    starts at:                   |          case6           |         case7            |        case8         |
                 current page -> |  |--------------|        |   |-----------------|    |  |---------------|   |
                 new page  -->   |  |-------------------|   |   |-----------------|    |  |--------|          |
----------------------------------------------------------------------------------------------------------------

    starts after:                |          case9           |          case10          |        case11         |
                 current page -> |  |---------------|       |   |-----------------|    |  |----------------|   |
                 new page  -->   |      |--------------|    |       |-------------|    |       |-------|       |
-----------------------------------------------------------------------------------------------------------------

    starts after:                |            case12               |
                 current page -> |  |------------|                 |
                 new page  -->   |               |------------|    |
---------------------------------------------------------------------

    starts after end:            |           case13                |
                 current page -> |  |------------|                 |
                 new page  -->   |                    |--------|   |
---------------------------------------------------------------------
===============================================================================================================================================================
*/
static void CAPPRES_HORI_SUBT_TTML_reader_InsertImageInCWB(CAPPRES_HORI_SUBT_TTML_Reader reader)
{
    SYSTEM_STATUS status;
    CAPPRES_HORI_SUBT_TTML_Page curPage = NULL;
    CAPPRES_HORI_SUBT_TTML_Page newPage = reader->page;
    CAPPRES_HORI_SUBT_TTML_Decoder decoder = (CAPPRES_HORI_SUBT_TTML_Decoder) reader->output;
    CWB_Error errorCWB;

    int insertionIndex = -1;
    int curPageIndex = -1;
    bool insertNewPage = true;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_InsertImageInCWB");
#ifdef DBG_DUMP_IMAGE_DATA
    printfPageTime(newPage);
#endif
    insertionIndex = CAPPRES_HORI_SUBT_TTML_reader_PageGetInsertionIndex(reader->EventManager->subCache,newPage->page_start);

    CAPPRES_PRINT_I(("InsertImageInCWB(): CWB Array(SMPTE-TT) index[%d]\n", insertionIndex));
    /* dummy pages(pageduration < 10milli) are also considered in validatePageForDisplay() */
    if((insertionIndex < 0) || (validatePageForDisplay(newPage, decoder) != CAPPRES_STATUS_OK))
    {
      CAPPRES_PRINT_W(("InsertImageInCWB(): Exit : insertionIndex < 0(%d) newPage->delay == 0(%d). =>  newPage array can't include newPage PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]", insertionIndex,
                                            newPage->delay,/*updated inside validatePageForDisplay()*/
                                            newPage->page_start.low,
                                            newPage->page_start.high,
                                            newPage->page_end.low,
                                            newPage->page_end.high));
      destroy_Textlist(newPage); /*not required, but just incase*/
      destroy_ImageList(newPage); /*this is required*/
      return; /*no need to procees this page further*/
    }

    CAPPRES_PRINT_I(("InsertImageInCWB(): newPage:Before page PTS start_time.low %d  start_time.high %d and end_time.low %d end_time.high %d, insertionIndex %d\n",
                                            newPage->page_start.low,
                                            newPage->page_start.high,
                                            newPage->page_end.low,
                                            newPage->page_end.high,
                                            insertionIndex));
     /*insertionIndex => is the index in CWB array, where this newpage "can be" insterted,
       not definitly(considering overlapped subtitles)
       here, curPageIndex == is previous page index w.r.t to insertionIndex*/

    if (insertionIndex == 0)
        curPageIndex = 0;
    else
        curPageIndex = insertionIndex - 1;

    if((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,curPageIndex,(void **)&curPage)) == CWB_SUCCESS)
    {

        if((hasValidpageId(newPage) == false) || (hasValidpageId(curPage) == false))
        {
            /*Background: continuous or overlapped duplicate pages has to be handeled differntly.
                            They contain same PNG image, so decoding duplicate image should be avoided.
              duplicate image can be identified with the help of page_id field.
              At present, data plane is not providing proper page_id, so we decided to compare CRCs of images to identyfy duplicate images*/
            updateSMPTEImageCRC(newPage);
        }
        /* cases 12 & 13 are ideal/happy scenarios, idealy only these 2 cases should be handled,
           But it is said(also sad) that other cases can happen in trick mode(hmmm) or due to crazy xml data given by "data plane"
          , so handle those scenarios also... there are 13 scenarios/cases*/
        do{
            /*following "if" handles 8cases: 6 - 13*/
            if(starts_at(newPage, curPage) || /*--> 3cases 6,7,8*/
                starts_after(newPage, curPage) ) /*--> 5cases 9 - 13 */
            {
                CAPPRES_PRINT_I(("InsertImageInCWB(): cases:6-13: newPage (Starts After) curPage Start at curPageIndex = %d", curPageIndex));
                /* checking for Overlap */
                if(starts_before_end(newPage, curPage) || /*--> cases 6 - 11 */
                    starts_at_end(newPage, curPage))        /*--> case12 */
                {
                    CAPPRES_PRINT_I(("InsertImageInCWB(): cases:6-12: newPage (Starts After+Overlaps) With curPage at curPageIndex = %d", curPageIndex));
                    if(ends_after(newPage, curPage))/*--> cases:6,9,12 newPage is beyond curPage */
                    {
                        CAPPRES_PRINT_I(("InsertImageInCWB(): cases:6,9,12 newPage (Starts After+Overlaps+Ends After) curPage at curPageIndex = %d", curPageIndex));
                        if(arePagesSame(newPage, curPage) == true)
                        {
                            newPage->page_start = curPage->page_start;
                            CAPPRES_PRINT_I(("InsertImageInCWB(): cases:6,9,12: same pages: so discard curPage at curPageIndex = %d", curPageIndex));
                            removePageFromCWBArrayAndDestroy(reader->EventManager->subCache,curPageIndex, curPage);
                        }
                        else
                        {
                            newPage->page_start = curPage->page_end;
                            curPageIndex++;
                            CAPPRES_PRINT_I(("InsertImageInCWB(): cases:6,9,12: cropping newPage, since curPage has priority"));
                        }
                        /*continue comparing with next page*/
                        CAPPRES_PRINT_I(("InsertImageInCWB(): cases:6,9,12: continue comparing newPage with next page at index = %d(if it exists, otherwise add it as new page)\n", curPageIndex));
                    }
                    else /*--> cases:7,8,10,11 here newPage is complete subset of curPage, so discard newPage, since curPage has priority..*/
                    {
                        CAPPRES_PRINT_I(("InsertImageInCWB(): cases:7,8,10,11: here newPage is complete subset of curPage, so discard newPage\n"));
                        insertNewPage = false;
                        break;
                    }
                }
                /*No Overlap*/
                else/*--> case13: Not overlapping with current page, so check the same with next page if any, otherwise add newPage*/
                {
                    CAPPRES_PRINT_I(("InsertImageInCWB(): case:13: newPage (Starts After+no Overlap) curPage"));
                    curPageIndex++;
                    CAPPRES_PRINT_I(("InsertImageInCWB(): case:13: continue comparing newPage With next page at Index = %d", curPageIndex));
                }
            }
            else /*here else == if(starts_before(newPage, curPage))  Handles 5cases: 1 - 5*/
            {
                CAPPRES_PRINT_I(("InsertImageInCWB(): cases:1-5: newPage (Starts Before) curPage at curPageIndex = %d", curPageIndex));
                if(ll_lt(newPage->page_end,curPage->page_start))/*--> case5: No overlap */
                {
                    CAPPRES_PRINT_I(("InsertImageInCWB(): case:5: newPage (Starts Before+no Overlap) curPage "));
                    insertNewPage = true;/* it looks like opposite of ideal scenario(~case13), but it is a ideal scenario*/
                    CAPPRES_PRINT_I(("InsertImageInCWB(): case:5: insert newPage at page Index = %d", curPageIndex));
                    break;
                }
                else /* overlap  cases 1,2,3,4*/
                {
                    CAPPRES_PRINT_I(("InsertImageInCWB(): cases:1-4: newPage (Starts [Before+At]+Overlaps) With curPage at curPageIndex = %d", curPageIndex));
                    if(ends_at(newPage, curPage)|| /*--> case2 */
                        ends_before(newPage, curPage) ) /*--> case3, also includes case4*/
                    {
                        CAPPRES_PRINT_I(("InsertImageInCWB(): cases:2,3,4: newPage (Starts [Before+At]+Overlaps+Ends within) curPage at curPageIndex = %d", curPageIndex));
                        if(arePagesSame(newPage, curPage))
                        {
                            newPage->page_end = curPage->page_end;
                            CAPPRES_PRINT_I(("InsertImageInCWB(): cases:2,3,4: same pages: so discard curPage at curPageIndex = %d", curPageIndex));
                            removePageFromCWBArrayAndDestroy(reader->EventManager->subCache,curPageIndex, curPage);
                        }
                        else
                        {
                            if(ends_before(newPage, curPage))/*--> case3, case4 */
                            {
                                CAPPRES_PRINT_I(("InsertImageInCWB(): cases:3,4: newPage (Starts [Before+At]+Overlaps+Ends within) curPage at curPageIndex = %d", curPageIndex));
                                curPage->page_start = newPage->page_end;
                                /*here newPage gets priority, since it is starting before curPage, so
                                reduce the curPage start with new page end*/
                            }
                            else/*--> case2: curPage is subset of newPage, so discard curPage*/
                            {
                                CAPPRES_PRINT_I(("InsertImageInCWB(): case:2: newPage (Starts [Before+At]+Overlaps+Ends With) curPage at curPageIndex = %d", curPageIndex));
                                CAPPRES_PRINT_I(("InsertImageInCWB(): case:2: curPage is subset of newPage, so discard curPage at curPageIndex = %d", curPageIndex));
                                removePageFromCWBArrayAndDestroy(reader->EventManager->subCache,curPageIndex, curPage);
                            }
                        }
                        break;
                    }
                    else/* case1: beyond curPage, so check with next page if any, otherwise add newPage*/
                    {
                        /*Here also curPage is subset of newPage, but the nePage is beyond curPage and may overlap
                        with next page if any, so crop nePage and continue,
                        if there is no next page then it will be added*/
                        newPage->page_start = curPage->page_end;
                        CAPPRES_PRINT_I(("InsertImageInCWB(): cases:1: newPage (Starts Before+Overlaps+Ends After) curPage at curPageIndex = %d", curPageIndex));
                        curPageIndex++;
                        CAPPRES_PRINT_I(("InsertImageInCWB(): cases:1: newPage is beyond curPage: so crop it and continue to compare with next page at index %d(if it exists, otherwise add it as new page)", curPageIndex));
                    }
                }
            }
        }while((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,curPageIndex,(void **)&curPage)) == CWB_SUCCESS);
    }

    if(insertNewPage == true)
    {
        if(ll_lt(newPage->page_start, newPage->page_end))
        {
            newPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(newPage->page_end,newPage->page_start));

            if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,newPage)) != CWB_SUCCESS)
            {
                CAPPRES_PRINT_E(("InsertImageInCWB():insertNewPage(): page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                        newPage->page_start.low,
                                                        newPage->page_start.high,
                                                        newPage->page_end.low,
                                                        newPage->page_end.high,
                                                        errorCWB));
            }
            else
            {
                CAPPRES_PRINT_I(("InsertImageInCWB():insertNewPage: inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                        curPageIndex,
                                                        newPage->page_start.low,
                                                        newPage->page_start.high,
                                                        newPage->page_end.low,
                                                        newPage->page_end.high));
            }
        }
        /*is it a "first page": curPageIndex == 0 means first page*/
        if(curPageIndex == 0)
        {
            CAPPRES_Event event;
            event.data = reader->EventManager;
            event.key = SYSTEMALARM_HANDLE_ILLEGAL;
            event.type = (int)CAPPRES_HORI_PLAYER_EventFirstPage;
            status = CAPPRES_EVENTBUFFER_PostEvent(reader->EventManager->eventBuffer,&event); /*post firstpage event*/

            if(!SYSTEM_STATUS_IS_OK(status))
            {
               CAPPRES_PRINT_E(("InsertImageInCWB():insertNewPage: Can't Post FirstPage Event for page PTS page->page_start.low[0x%x] page->page_start.high[0x%x]and page->page_end.low[0x%x] page->page_end.high[0x%x] status[0x%x]",
                                                        newPage->page_start.low,
                                                        newPage->page_start.high,
                                                        newPage->page_end.low,
                                                        newPage->page_end.high,
                                                        status));
            }
            else
            {
               CAPPRES_PRINT_I(("InsertImageInCWB():insertNewPage: Post FirstPage Event for page PTS page->page_start.low[0x%x] page->page_start.high[0x%x]and page->page_end.low[0x%x] page->page_end.high[0x%x]",
                                                        newPage->page_start.low,
                                                        newPage->page_start.high,
                                                        newPage->page_end.low,
                                                        newPage->page_end.high));
            }
        }
    }
    else
    {
        CAPPRES_PRINT_I(("InsertImageInCWB():discardNewPage: Not inserting newPage, it could be a duplicate entry.or subset of existing pages"));
        destroy_ImageList(newPage);
        destroy_Textlist(newPage);/*This is not required, just freeing up if there is any unexcpected memory leak*/
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_InsertImageInCWB");
}

static bool areTextPagesSame(CAPPRES_HORI_SUBT_TTML_Page newPage, CAPPRES_HORI_SUBT_TTML_Page curPage)
{
    SYSTEMUTIL_DLIST_ListNode_t new_textNode  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t cur_textNode  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    SYSTEMUTIL_DLIST_ListNode_t new_regionNode  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t cur_regionNode  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    bool page_result = FALSE;

    CAPPRES_PRINT_I(("areTextPagesSame(): new_totalrows:[%d] Cur_totalrows:[%d]",newPage->totalRows,curPage->totalRows));

    if(newPage->totalRows == curPage->totalRows)
    {
        new_regionNode = SYSTEMUTIL_DLIST_First(newPage->textList);
        cur_regionNode = SYSTEMUTIL_DLIST_First(curPage->textList);

        while((new_regionNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)&&\
              (cur_regionNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE))
        {
            CAPPRES_TTML_Region_List  new_regionData = NULL,cur_regionData = NULL;

            new_regionData  = (CAPPRES_TTML_Region_List)SYSTEMUTIL_DLIST_NodeGet(new_regionNode);
            cur_regionData  = (CAPPRES_TTML_Region_List)SYSTEMUTIL_DLIST_NodeGet(cur_regionNode);

            if((new_regionData)&&(cur_regionData))
            {
                new_textNode = SYSTEMUTIL_DLIST_First(new_regionData->textList);
                cur_textNode = SYSTEMUTIL_DLIST_First(cur_regionData->textList);

                while((new_textNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)&&\
                        (cur_textNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE))
                {
                    CAPPRES_TTML_Subtitle_DataTextImage new_textData = NULL,cur_textData = NULL;

                    new_textData = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(new_textNode);
                    cur_textData = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(cur_textNode);

                    if((new_textData)&&(cur_textData))
                    {
                        CAPPRES_PRINT_I(("areTextPagesSame(): New.SubDataType:%d Cur.SubDataType:%d"
                                                    ,new_textData->SubtDataType,cur_textData->SubtDataType));

                        if((new_textData->SubtDataType == TTML_SUBT_DATA_TYPE_TEXT) && (cur_textData->SubtDataType == TTML_SUBT_DATA_TYPE_TEXT))
                        {
                            CAPPRES_PRINT_I(("areTextPagesSame():NEW: subtString:[%s] subtStringSize:[%d] isNewRow:[%d] No.ofEmptyLines:[%d]"
                                                ,new_textData->SubtData.subtTextData->subtString
                                                ,new_textData->SubtData.subtTextData->subtStringSize
                                                ,new_textData->SubtData.subtTextData->isNewRow
                                                ,new_textData->SubtData.subtTextData->noOfEmptyLinesBeforeSubtitle));

                            CAPPRES_PRINT_I(("areTextPagesSame():CUR: subtString:[%s] subtStringSize:[%d] isNewRow:[%d] No.ofEmptyLines:[%d]"
                                                ,cur_textData->SubtData.subtTextData->subtString
                                                ,cur_textData->SubtData.subtTextData->subtStringSize
                                                ,cur_textData->SubtData.subtTextData->isNewRow
                                                ,cur_textData->SubtData.subtTextData->noOfEmptyLinesBeforeSubtitle));

                            if((new_textData->SubtData.subtTextData->subtStringSize == cur_textData->SubtData.subtTextData->subtStringSize) &&\
                                !(strncmp(new_textData->SubtData.subtTextData->subtString,cur_textData->SubtData.subtTextData->subtString,new_textData->SubtData.subtTextData->subtStringSize)))
                            {
                                page_result = TRUE;
                            }
                            else
                            {
                                page_result = FALSE;
                                break;
                            }
                        }
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("areTextPagesSame(): textData is NULL"));
                    }

                    new_textNode = SYSTEMUTIL_DLIST_Next(new_regionData->textList,new_textNode);
                    cur_textNode = SYSTEMUTIL_DLIST_Next(cur_regionData->textList,cur_textNode);
                }

                if(FALSE == page_result)
                {
                    break;
                }
            }
            else
            {
                CAPPRES_PRINT_I(("areTextPagesSame(): regionData is NULL"));
            }

            new_regionNode = SYSTEMUTIL_DLIST_Next(newPage->textList,new_regionNode);
            cur_regionNode = SYSTEMUTIL_DLIST_Next(curPage->textList,cur_regionNode);
        }
    }

    return page_result;
}

static void CAPPRES_HORI_SUBT_TTML_reader_InsertCWB(CAPPRES_HORI_SUBT_TTML_Reader reader)
{
    SYSTEM_STATUS status;
    int  insertionIndex;

    CAPPRES_HORI_SUBT_TTML_Page newPage        = reader->page;
    CAPPRES_HORI_SUBT_TTML_Decoder decoder  = (CAPPRES_HORI_SUBT_TTML_Decoder) reader->output;
    CWB_Error                    errorCWB;

    CAPPRES_HORI_SUBT_TTML_Page curPage = NULL;
    CAPPRES_HORI_SUBT_TTML_PageRec copyPageCur;
    CAPPRES_HORI_SUBT_TTML_PageRec copyPageCur1;
    CAPPRES_HORI_SUBT_TTML_PageRec copyPageNew;
    CAPPRES_HORI_SUBT_TTML_PageRec copyPageNew1;

    int curPageIndex = -1;
#ifdef ENABLE_TTML_SUBTITLES
    bool delete_page = 0;
#endif


    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_InsertCWB");

    newPage->system_pts.high = (Int32)decoder->pts_hi;
    newPage->system_pts.low  = (Card32)decoder->pts_lo;
    CAPPRES_PRINT_I(("newPage->page_start.high[0x%x] newPage->page_start.low[0x%x] newPage->page_end.high[0x%x] newPage->page_end.low[0x%x] useSystemPTS[%d]",
                                    newPage->page_start.high,
                                    newPage->page_start.low,
                                    newPage->page_end.high,
                                    newPage->page_end.low,
                                    gTtmlUseSystemPts));

#if 0
    if(ll_eqz(newPage->system_pts))
    {
        int cwbLength = 0;

        cwbLength = CWB_ARRAY_LENGTH(reader->EventManager->subCache);

        if(cwbLength == 0)
        {
            newPage->page_start = ll_add(newPage->page_start, decoder->stc);
            newPage->page_end = ll_add(newPage->page_end, decoder->stc);

        }
        else
        {
            CAPPRES_HORI_SUBT_TTML_Page lastPage = NULL;

            if((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,cwbLength-1,(void **)&lastPage)) != CWB_SUCCESS)
            {
                CAPPRES_PRINT_E(("CWB_arrayGetElt failed"));

            }
            else
            {
                newPage->page_start = ll_add(newPage->page_start, lastPage->page_end);
                newPage->page_end = ll_add(newPage->page_end, lastPage->page_end);
            }
        }
    }

    else
#endif
    {
        /*  *** DASH and Smooth Streaming Subtitles - Modifying page start/end times using System PTS ***

        After comparing a few segments from http://172.19.78.133/Smoothstream/TTML/QC-1_subs/QC-1_subs.ism/manifest
        with ones from http://vm2.dashif.org/dash/vod/testpic_2s/multi_subs.mpd, the Smooth Streaming TTML documents
        reset to begin at zero in each segment while the DASH TTML documents continue to use the same start point so
        each segment begins at a new time based on the number of earlier segments.

        The first caption in each Smooth Streaming fragment is:
         Time 0s:   <p p4:begin="00:00:00:00" p4:end="00:00:08:00" xmlns:p4="http://www.w3.org/ns/ttml">English Subs 00:00:00 to 00:00:08</p>
         Time 60s:  <p p4:begin="00:00:00:00" p4:end="00:00:08:00" xmlns:p4="http://www.w3.org/ns/ttml">English Subs 00:01:00 to 00:01:08</p>
         Time 120s: <p p4:begin="00:00:00:00" p4:end="00:00:08:00" xmlns:p4="http://www.w3.org/ns/ttml">English Subs 00:02:00 to 00:02:08</p>

        While the DASH fragments start with:
         Seg 1: <p xml:id="sub00000" begin="00:00:00.000" end="00:00:01.000" ><span style="s1">eng : 00:00:00.000</span></p>
         Seg 2: <p xml:id="sub02000" begin="00:00:02.000" end="00:00:03.000" ><span style="s1">eng : 00:00:02.000</span></p>
         Seg 3: <p xml:id="sub04000" begin="00:00:04.000" end="00:00:05.000" ><span style="s1">eng : 00:00:04.000</span></p>

        Because Smooth Streaming resets to zero, in each segment, it is necessary to use the System PTS value when
        calculating the start and end times for each subtitle page.
        However, DASH provides the real start and end times so adding the System PTS value is wrong.

        In platforms which do not support Smooth Streaming the addition of the System PTS is not carried out.
        The page start and end times are used without modification.

        In platform which need to support Smooth Streaming and DASH it is necessary to do so special handling:
        1) If start time is zero (SS and DASH), then always add the System PTS to both start and end times.
           This is needed to ensure that Smooth Streaming subtitles play correctly.
           However, for DASH subtitles this will introduce a small delay to the start and times of the first
           page of subtitles.
        2) If start time is not zero (DASH only):
           a) Get the first page of subtitles from the cache, if it still exists.
              [The cache is sorted in order of display, from first to last. We are only interested in a page which
              has had a PTS value added which, for DASH, can only be the first page.]
           b) If it does not exist, use the new page's start and end times without modification.
           c) If it does exist, and if system_pts_applied is set, we have found the first page which has had its
              start and end times modified (see step 1).
           d) If the first page, in the cache, has been modified then it is possible that the
              new page's page_start value is before the first page's end time. If this occurs
              modify the new page's start to be when the first page ends. (If this is not done, the
              two pages of subtitles may be shown simulatenously while their start/end times overlap.

        Note: If configuration option gTtmlUseSystemPts is FALSE, then the PTS value will not be considered
        and the page start and end times values will be as taken from the TTML. */
        if (gTtmlUseSystemPts)
        {
            if (ll_eqz(newPage->page_start))
            {
                /* Smooth Streaming subtitles always start with page_start at zero.
                   DASH subtitles will only have page_start at zero if there are subtitles at the very beginning of the stream. */
                CAPPRES_PRINT_I(("Adding PTS to newPage start and end times"));
                newPage->page_start = ll_add(newPage->page_start, newPage->system_pts);
                newPage->page_end   = ll_add(newPage->page_end,   newPage->system_pts);
                newPage->system_pts_applied = true;
            }
            else
            {
                /* DASH only */
                /* Get first page from cache, if it still exists. */
                errorCWB = CWB_arrayGetElt(reader->EventManager->subCache, 0, (void **)&curPage);
                if (errorCWB == CWB_SUCCESS)
                {
                    /* Check if page had its start and end times modified with PTS value and that
                       the newPage starts before the first page finishes. */
                    if (curPage->system_pts_applied && !starts_after_end(newPage, curPage))
                    {
                        CAPPRES_PRINT_I(("Modified first page start and end times detected"));
                        /* If possible, modify new page start time so it is starts later by setting it
                           to the first page's end time. */
                        if (ll_lt(curPage->page_end, newPage->page_end))
                        {
                            CAPPRES_PRINT_I(("Setting newPage->page_start to curPage->page_end"));
                            newPage->page_start = curPage->page_end;
                            newPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(newPage->page_end, newPage->page_start));
                        }
                    }
                }
            }
        }
    }

    newPage->delay = CAPPRES_HORI_SUBT_TTML_reader_ComputePresentationDelay(((CAPPRES_HORI_SUBT_TTML_Decoder)reader->output), newPage->page_start);

    CAPPRES_PRINT_I(("newPage->delay[0x%x] newPage->system_pts.high[0x%x] newPage->system_pts.low[0x%x] newPage->page_start.high[0x%x] newPage->page_start.low[0x%x] newPage->page_end.high[0x%x] newPage->page_end.low[0x%x]",
                                    newPage->delay,
                                    newPage->system_pts.high,
                                    newPage->system_pts.low,
                                    newPage->page_start.high,
                                    newPage->page_start.low,
                                    newPage->page_end.high,
                                    newPage->page_end.low));

    insertionIndex = CAPPRES_HORI_SUBT_TTML_reader_PageGetInsertionIndex(reader->EventManager->subCache,newPage->page_start);

    CAPPRES_PRINT_I(("CWB Array index[%d]\n", insertionIndex));

#ifndef ENABLE_TTML_SUBTITLES
    if(insertionIndex < 0)
#else
    if((insertionIndex < 0) || (newPage->delay == 0))
#endif
    {
      CAPPRES_PRINT_W(("insertionIndex < 0 OR newPage->delay == 0. So, not adding this entry to CWB array. deleting... =>  newPage array can't include newPage PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                        newPage->page_start.low,
                                                                        newPage->page_start.high,
                                                                        newPage->page_end.low,
                                                                        newPage->page_end.high));
#ifdef ENABLE_TTML_SUBTITLES
      destroy_Textlist(newPage);
      destroy_ImageList(newPage);
#endif
    }
    else
    {
        CAPPRES_PRINT_I(("insertionIndex =%d ",insertionIndex));

        if (insertionIndex == 0)
        {
            curPageIndex = 0;
        }
        else
        {
            curPageIndex = insertionIndex-1;
        }

        while((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,curPageIndex,(void **)&curPage)) == CWB_SUCCESS)
        {
#ifdef ENABLE_TTML_SUBTITLES
            /* Repetition of same string in adjascent data chunks is seen in one particular test stream.
               Below code is added to prevent string duplication in such scenarios. Currently it is handled
               with page id and PTS checks. Enhance this further, if needed. */
            if((true == curPage->is_page_id_present) && (true == newPage->is_page_id_present))
            {
                CAPPRES_PRINT_I(("curPage->page_id = %s", curPage->page_id));
                if(!strncmp((const char*)curPage->page_id, (const char*)newPage->page_id, (size_t)MAX_PAGE_ID_LENGTH))
                {
                    CAPPRES_PRINT_I(("newPage->page_id == curPage->page_id."));
                    if( (newPage->page_start.high == curPage->page_start.high)
                            && (newPage->page_start.low == curPage->page_start.low)
                            && (newPage->page_end.high == curPage->page_end.high)
                            && (newPage->page_end.low == curPage->page_end.low)
                            )
                    {
                        /* TODO: Is it required to check string also ? */
                        CAPPRES_PRINT_W(("newPage->page_id == curPage->page_id AND PTS also same. So, Do not insert this page to CWB array"));
                        delete_page = 1;
                        break;
                    }
                }
            }
            else if( (newPage->page_start.high == curPage->page_start.high)
                  && (newPage->page_start.low == curPage->page_start.low)
                  && (newPage->page_end.high == curPage->page_end.high)
                  && (newPage->page_end.low == curPage->page_end.low))
            {
                if( areTextPagesSame(newPage, curPage) )
                {
                    CAPPRES_PRINT_W(("Same subtitle page with same PTS. Not inserting this duplictae page to CWB array"));
                    delete_page = 1;
                    break;
                }
            }
#endif
            if(starts_after_end(newPage,curPage))
            {
                if( (ll_eq( newPage->page_start, curPage->page_end))
                        && ((true == curPage->is_page_id_present) && (true == newPage->is_page_id_present))
                        && (!strncmp((const char*)curPage->page_id, (const char*)newPage->page_id, (size_t)MAX_PAGE_ID_LENGTH)) )
                {
                    CAPPRES_PRINT_I(("\ncurPage->page_id = %s, newPage->page_id = %s, curPageIndex = %d\n", curPage->page_id, newPage->page_id, curPageIndex));
                    /* Below code is to merge the pages if the end time of current page is equal to start time of next page
                       and ids of both pages are same. This is to avod flickering of such strings.
                       Note1: We are not doing comparison of actual string here.
                       Note2: If the new page is delivered from network after the current page has taken to display, it will still flicker. */
                     delete_page = 1;

                    //just update PTS of current page
                    curPage->page_end = newPage->page_end;
                    curPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(curPage->page_end,curPage->page_start));

                    //Since curPage->page_end time is updated, do Break here, otherwise it wil result in string duplication due to merging of pages in below else if cases
                    break;
                }
                else
                {
                    ++curPageIndex;
                }

            }
            else if(starts_before(newPage,curPage))
            {
                if(ends_before_start(newPage,curPage))
                {
                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,newPage)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        newPage->page_start.low,
                                                                        newPage->page_start.high,
                                                                        newPage->page_end.low,
                                                                        newPage->page_end.high,
                                                                        errorCWB));
                        newPage->page_start = newPage->page_end;
                        break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("1.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                                    insertionIndex,
                                                                                    newPage->page_start.low,
                                                                                    newPage->page_start.high,
                                                                                    newPage->page_end.low,
                                                                                    newPage->page_end.high));
                    }

                    newPage->page_start = newPage->page_end;

                    break;
                }
                else if(ends_before(newPage,curPage))
                {
                    Int64 temp_new_end = newPage->page_end;
                    Int64 temp_cur_end = curPage->page_end;



                    if((status = page_clone(&copyPageCur,curPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page clone failed for curpage"));
                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    if((status = page_clone(&copyPageNew,newPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page clone failed for newpage"));

                        destroy_Textlist(&copyPageCur);
                        destroy_ImageList(&copyPageCur);

                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    newPage->page_start = newPage->page_start;
                    newPage->page_end = curPage->page_start;
                    newPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(newPage->page_end,newPage->page_start));


                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,newPage)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        newPage->page_start.low,
                                                                        newPage->page_start.high,
                                                                        newPage->page_end.low,
                                                                        newPage->page_end.high,
                                                                        errorCWB));
                        destroy_Textlist(&copyPageCur);
                        destroy_ImageList(&copyPageCur);

                        destroy_Textlist(&copyPageNew);
                        destroy_ImageList(&copyPageNew);

                        newPage->page_start = newPage->page_end;
                        break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("2.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                                insertionIndex,
                                                                                newPage->page_start.low,
                                                                                newPage->page_start.high,
                                                                                newPage->page_end.low,
                                                                                newPage->page_end.high));
                    }

                    ++curPageIndex;

                    if((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,curPageIndex,(void **)&curPage)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("CWB_arrayGetElt failed status[0x%x]",errorCWB));

                        destroy_Textlist(&copyPageCur);
                        destroy_ImageList(&copyPageCur);

                        destroy_Textlist(&copyPageNew);
                        destroy_ImageList(&copyPageNew);

                        newPage->page_start = newPage->page_end;
                        break;
                    }


                    curPage->page_start = curPage->page_start;
                    curPage->page_end = temp_new_end;
                    curPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(curPage->page_end,curPage->page_start));


                    /*merge content from copynewpage to curPage*/
                    merge_TextPages(curPage,&copyPageNew);
                    merge_ImagePages(curPage,&copyPageNew);

                    copyPageCur.page_start = curPage->page_end;
                    copyPageCur.page_end = temp_cur_end;
                    copyPageCur.page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(copyPageCur.page_end,copyPageCur.page_start));

                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex+1,&copyPageCur)) != CWB_SUCCESS)
                    {
                         CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                    copyPageCur.page_start.low,
                                                                    copyPageCur.page_start.high,
                                                                    copyPageCur.page_end.low,
                                                                    copyPageCur.page_end.high,
                                                                    errorCWB));
                         destroy_Textlist(&copyPageCur);
                         destroy_ImageList(&copyPageCur);

                         newPage->page_start = newPage->page_end;
                         break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("3.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                            insertionIndex,
                                                                            copyPageCur.page_start.low,
                                                                            copyPageCur.page_start.high,
                                                                            copyPageCur.page_end.low,
                                                                            copyPageCur.page_end.high));
                    }

                    newPage->page_start = newPage->page_end;

                    break;
                }
                else if(ends_at(newPage,curPage))
                {
                    newPage->page_start = newPage->page_start;
                    newPage->page_end = curPage->page_start;
                    newPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(newPage->page_end,newPage->page_start));

                    if((status = page_clone(&copyPageNew,newPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page_clone failed for newpage"));
                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,newPage)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        newPage->page_start.low,
                                                                        newPage->page_start.high,
                                                                        newPage->page_end.low,
                                                                        newPage->page_end.high,
                                                                        errorCWB));
                        destroy_Textlist(&copyPageNew);
                        destroy_ImageList(&copyPageNew);

                        newPage->page_start = newPage->page_end;
                        break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("4.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                                    insertionIndex,
                                                                                    newPage->page_start.low,
                                                                                    newPage->page_start.high,
                                                                                    newPage->page_end.low,
                                                                                    newPage->page_end.high));
                    }

                    ++curPageIndex;

                    if((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,curPageIndex,(void **)&curPage)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("CWB_arrayGetElt failed status[0x%x]",errorCWB));

                        destroy_Textlist(&copyPageNew);
                        destroy_ImageList(&copyPageNew);

                        newPage->page_start = newPage->page_end;
                        break;
                    }


                    /*merge newpage to cupage*/
                    merge_TextPages(curPage,&copyPageNew);
                    merge_ImagePages(curPage,&copyPageNew);


                    newPage->page_start = newPage->page_end;

                    break;
                }
                else if(ends_after(newPage,curPage))
                {
                    Int64 temp_new_end = newPage->page_end;

                    if((status = page_clone(&copyPageNew,newPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page_clone failed for newpage"));
                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    if((status = page_clone(&copyPageNew1,newPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page_clone failed for newpage1"));

                        destroy_Textlist(&copyPageNew);
                        destroy_ImageList(&copyPageNew);

                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    copyPageNew.page_start = newPage->page_start;
                    copyPageNew.page_end = curPage->page_start;
                    copyPageNew.page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(copyPageNew.page_end,copyPageNew.page_start));

                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,&copyPageNew)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        copyPageNew.page_start.low,
                                                                        copyPageNew.page_start.high,
                                                                        copyPageNew.page_end.low,
                                                                        copyPageNew.page_end.high,
                                                                        errorCWB));
                        destroy_Textlist(&copyPageNew);
                        destroy_ImageList(&copyPageNew);

                        destroy_Textlist(&copyPageNew1);
                        destroy_ImageList(&copyPageNew1);

                        newPage->page_start = newPage->page_end;
                        break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("5.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                                    insertionIndex,
                                                                                    copyPageNew.page_start.low,
                                                                                    copyPageNew.page_start.high,
                                                                                    copyPageNew.page_end.low,
                                                                                    copyPageNew.page_end.high));
                    }
                        ++curPageIndex;

                    if((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,curPageIndex,(void **)&curPage)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("CWB_arrayGetElt failed status[0x%x]",errorCWB));

                        destroy_Textlist(&copyPageNew1);
                        destroy_ImageList(&copyPageNew1);

                        newPage->page_start = newPage->page_end;
                       break;
                    }

                    /*merge copynewpage1 to cupage*/
                    merge_TextPages(curPage,&copyPageNew1);
                    merge_ImagePages(curPage,&copyPageNew1);


                    newPage->page_start = curPage->page_end;
                    newPage->page_end = temp_new_end;
                    newPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(newPage->page_end,newPage->page_start));

                    ++curPageIndex;
                }
                else
                {
                    /*misra*/
                }

            }
            else if(starts_at(newPage,curPage))
            {
                if(ends_before_start(newPage,curPage))
                {
                    CAPPRES_PRINT_E(("should not happen?"));
                    break;
                }
                else if(ends_before(newPage,curPage))
                {
                    Int64 temp_cur_end = curPage->page_end;

                    if((status = page_clone(&copyPageCur,curPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page clone failed for copyPageCur"));
                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    curPage->page_start = curPage->page_start;
                    curPage->page_end = newPage->page_end;
                    curPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(curPage->page_end,curPage->page_start));

                    copyPageCur.page_start = curPage->page_end;
                    copyPageCur.page_end = temp_cur_end;
                    copyPageCur.page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(copyPageCur.page_end,copyPageCur.page_start));


                    /* merge newpage to curPage*/
                    merge_TextPages(curPage,newPage);
                    merge_ImagePages(curPage,newPage);

                    ++curPageIndex;

                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,&copyPageCur)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        copyPageCur.page_start.low,
                                                                        copyPageCur.page_start.high,
                                                                        copyPageCur.page_end.low,
                                                                        copyPageCur.page_end.high,
                                                                        errorCWB));
                        destroy_Textlist(&copyPageCur);
                        destroy_ImageList(&copyPageCur);

                        newPage->page_start = newPage->page_end;
                        break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("6.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                            insertionIndex,
                                                                            copyPageCur.page_start.low,
                                                                            copyPageCur.page_start.high,
                                                                            copyPageCur.page_end.low,
                                                                            copyPageCur.page_end.high));
                    }

                    newPage->page_start = newPage->page_end;

                    break;
                }
                else if(ends_at(newPage,curPage))
                {
                    /*merge new page to curpage*/
                    merge_TextPages(curPage,newPage);
                    merge_ImagePages(curPage,newPage);

                    newPage->page_start = newPage->page_end;
                    break;
                }
                else if(ends_after(newPage,curPage))
                {

                    if((status = page_clone(&copyPageNew,newPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page clone failed for newpage"));

                        newPage->page_start = newPage->page_end;
                        break;
                    }


                    /*merge copypagenew to cur page*/
                    merge_TextPages(curPage,&copyPageNew);
                    merge_ImagePages(curPage,&copyPageNew);

                    newPage->page_start = curPage->page_end;
                    newPage->page_end =  newPage->page_end;

                    newPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(newPage->page_end,newPage->page_start));

                    ++curPageIndex;
                }
                else
                {
                    /*misra*/
                }
            }
            else if(starts_after(newPage,curPage))
            {
                if(ends_before_start(newPage,curPage))
                {
                    CAPPRES_PRINT_E(("should not happen?"));
                    break;
                }
                else if(ends_before(newPage,curPage))
                {

                    Int64 temp_cur_end = curPage->page_end;

                    if((status = page_clone(&copyPageCur,curPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page clone failed for curpage"));

                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    if((status = page_clone(&copyPageCur1,curPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page clone failed for curpage"));

                        destroy_Textlist(&copyPageCur);
                        destroy_ImageList(&copyPageCur);

                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    copyPageCur.page_start = curPage->page_start;
                    copyPageCur.page_end = newPage->page_start;
                    copyPageCur.page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(copyPageCur.page_end,copyPageCur.page_start));


                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,&copyPageCur)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        copyPageCur.page_start.low,
                                                                        copyPageCur.page_start.high,
                                                                        copyPageCur.page_end.low,
                                                                        copyPageCur.page_end.high,
                                                                        errorCWB));

                        destroy_Textlist(&copyPageCur);
                        destroy_ImageList(&copyPageCur);

                        destroy_Textlist(&copyPageCur1);
                        destroy_ImageList(&copyPageCur1);

                        newPage->page_start = newPage->page_end;

                        break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("7.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                            insertionIndex,
                                                                            copyPageCur.page_start.low,
                                                                            copyPageCur.page_start.high,
                                                                            copyPageCur.page_end.low,
                                                                            copyPageCur.page_end.high));
                    }

                    ++curPageIndex;

                    if((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,curPageIndex,(void **)&curPage)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("CWB_arrayGetElt failed status[0x%x]",errorCWB));

                        destroy_Textlist(&copyPageCur1);
                        destroy_ImageList(&copyPageCur1);

                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    curPage->page_start = newPage->page_start;
                    curPage->page_end = newPage->page_end;
                    curPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(curPage->page_end,curPage->page_start));


                    /* merge newpage  to curPage*/
                    merge_TextPages(curPage,newPage);
                    merge_ImagePages(curPage,newPage);


                    copyPageCur1.page_start = curPage->page_end;
                    copyPageCur1.page_end = temp_cur_end;
                    copyPageCur1.page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(copyPageCur1.page_end,copyPageCur1.page_start));

                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex+1,&copyPageCur1)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        copyPageCur1.page_start.low,
                                                                        copyPageCur1.page_start.high,
                                                                        copyPageCur1.page_end.low,
                                                                        copyPageCur1.page_end.high,
                                                                        errorCWB));

                        destroy_Textlist(&copyPageCur1);
                        destroy_ImageList(&copyPageCur1);

                        newPage->page_start = newPage->page_end;
                        break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("8.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                                    insertionIndex,
                                                                                    copyPageCur1.page_start.low,
                                                                                    copyPageCur1.page_start.high,
                                                                                    copyPageCur1.page_end.low,
                                                                                    copyPageCur1.page_end.high));

                    }
                    newPage->page_start = newPage->page_end;

                    break;
                }
                else if(ends_at(newPage,curPage))
                {
                    if((status = page_clone(&copyPageCur,curPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page_clone failed for curpage"));

                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    copyPageCur.page_start = curPage->page_start;
                    copyPageCur.page_end = newPage->page_start;
                    copyPageCur.page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(copyPageCur.page_end,copyPageCur.page_start));

                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,&copyPageCur)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        copyPageCur.page_start.low,
                                                                        copyPageCur.page_start.high,
                                                                        copyPageCur.page_end.low,
                                                                        copyPageCur.page_end.high,
                                                                        errorCWB));

                        destroy_Textlist(&copyPageCur);
                        destroy_ImageList(&copyPageCur);

                        newPage->page_start = newPage->page_end;
                        break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("9.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                            insertionIndex,
                                                                            copyPageCur.page_start.low,
                                                                            copyPageCur.page_start.high,
                                                                            copyPageCur.page_end.low,
                                                                            copyPageCur.page_end.high));
                    }

                    ++curPageIndex;

                    if((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,curPageIndex,(void **)&curPage)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("CWB_arrayGetElt status[0x%x]",errorCWB));
                        newPage->page_start = newPage->page_end;
                        break;
                    }

                    curPage->page_start = newPage->page_start;
                    curPage->page_end = curPage->page_end;
                    curPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(curPage->page_end,curPage->page_start));


                    /*merge newpage  to curPage*/
                    merge_TextPages(curPage,newPage);
                    merge_ImagePages(curPage,newPage);


                    newPage->page_start = newPage->page_end;

                    break;
                }
                else if(ends_after(newPage,curPage))
                {
                    if((status = page_clone(&copyPageCur,curPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page clone failed for curpage"));

                        newPage->page_start = newPage->page_end;

                        break;
                    }

                    if((status = page_clone(&copyPageNew,newPage)) != CAPPRES_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("page clone failed for curpage"));

                        destroy_Textlist(&copyPageCur);
                        destroy_ImageList(&copyPageCur);

                        newPage->page_start = newPage->page_end;

                        break;
                    }

                    copyPageCur.page_start = curPage->page_start;
                    copyPageCur.page_end = newPage->page_start;
                    copyPageCur.page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(copyPageCur.page_end,copyPageCur.page_start));


                    if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,&copyPageCur)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        copyPageCur.page_start.low,
                                                                        copyPageCur.page_start.high,
                                                                        copyPageCur.page_end.low,
                                                                        copyPageCur.page_end.high,
                                                                        errorCWB));

                        destroy_Textlist(&copyPageCur);
                        destroy_ImageList(&copyPageCur);

                        destroy_Textlist(&copyPageNew);
                        destroy_ImageList(&copyPageNew);

                        newPage->page_start = newPage->page_end;
                        break;
                    }
                    else
                    {
                        CAPPRES_PRINT_I(("10.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                            insertionIndex,
                                                                            copyPageCur.page_start.low,
                                                                            copyPageCur.page_start.high,
                                                                            copyPageCur.page_end.low,
                                                                            copyPageCur.page_end.high));
                    }

                    ++curPageIndex;

                    if((errorCWB = CWB_arrayGetElt(reader->EventManager->subCache,curPageIndex,(void **)&curPage)) != CWB_SUCCESS)
                    {
                        CAPPRES_PRINT_E(("CWB_arrayGetElt failed status[0x%x]",errorCWB));

                        destroy_Textlist(&copyPageNew);
                        destroy_ImageList(&copyPageNew);

                        break;
                    }

                    curPage->page_start = newPage->page_start;
                    curPage->page_end = curPage->page_end;
                    curPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(curPage->page_end,curPage->page_start));


                    /*merge newpage to curPage*/
                    merge_TextPages(curPage,&copyPageNew);
                    merge_ImagePages(curPage,&copyPageNew);

                    newPage->page_start = curPage->page_end;
                    newPage->page_end =  newPage->page_end;

                    newPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(newPage->page_end,newPage->page_start));


                    ++curPageIndex;
                }
                else
                {
                    /*MISRA*/
                }
            }
            else
            {
                /*MISRA*/
            }
        }

        if(delete_page == 0) /* When first page comes, there will not be any element in CWB array. so it will not enter the above while loop. So delete_page will be 0 itself */
        {
            if(ll_lt(newPage->page_start, newPage->page_end))
            {
                newPage->page_displayDuration = (int)CAPPRES_ConvertPtsToMilliSeconds(ll_sub(newPage->page_end,newPage->page_start));

                if((errorCWB = CWB_arrayInsertElt(reader->EventManager->subCache,curPageIndex,newPage)) != CWB_SUCCESS)
                {
                    CAPPRES_PRINT_E(("page array can't include page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x] status[0x%x]",
                                                                        newPage->page_start.low,
                                                                        newPage->page_start.high,
                                                                        newPage->page_end.low,
                                                                        newPage->page_end.high,
                                                                        errorCWB));
                }
                else
                {
                    CAPPRES_PRINT_I(("11.Horizontal string inserted at index:[%d] for page PTS start_time.low[0x%x] start_time.high[0x%x]and end_time.low[0x%x] end_time.high[0x%x]",
                                                                        insertionIndex,
                                                                        newPage->page_start.low,
                                                                        newPage->page_start.high,
                                                                        newPage->page_end.low,
                                                                        newPage->page_end.high));
                }
            }

            if(insertionIndex == 0)
            {
                CAPPRES_Event   event;
                event.data      =    reader->EventManager;
                event.key       =    SYSTEMALARM_HANDLE_ILLEGAL;
                event.type      =     (int)CAPPRES_HORI_PLAYER_EventFirstPage;
                status = CAPPRES_EVENTBUFFER_PostEvent(reader->EventManager->eventBuffer,&event); /*post firstpage event*/

                if(!SYSTEM_STATUS_IS_OK(status))
                {
               CAPPRES_PRINT_E((" Can't Post FirstPage Event for page PTS page->page_start.low[0x%x] page->page_start.high[0x%x]and page->page_end.low[0x%x] page->page_end.high[0x%x] status[0x%x]",
                                                                    newPage->page_start.low,
                                                                    newPage->page_start.high,
                                                                    newPage->page_end.low,
                                                                    newPage->page_end.high,
                                                                    status));

                }
                else
                {
                   CAPPRES_PRINT_I((" Post FirstPage Event for page PTS page->page_start.low[0x%x] page->page_start.high[0x%x]and page->page_end.low[0x%x] page->page_end.high[0x%x]",
                                                                    newPage->page_start.low,
                                                                    newPage->page_start.high,
                                                                    newPage->page_end.low,
                                                                    newPage->page_end.high));

                }
            }
        }//if(delete_page == 0)
        else
        {
            CAPPRES_PRINT_I(("Not inserting since it is duplicate entry. destroying page"));
            destroy_Textlist(newPage);
            destroy_ImageList(newPage);
        }

    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_InsertCWB");
}


/**************************************************************************************/
void CAPPRES_HORI_SUBT_TTML_reader_init( CAPPRES_HORI_SUBT_TTML_Reader reader,
                             void* output,
                             CAPPRES_HORI_SUBT_Reader_OutputFunc  output_func )
{
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_init");
  memset(reader, 0, sizeof(CAPPRES_HORI_SUBT_TTML_ReaderRec));
  reader->output              = output;
  reader->output_func         = output_func;
  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_init");
}

CAPPRES_HORI_SUBT_TTML_Decoder CAPPRES_HORI_SUBT_TTML_decoder_new(void)
{
  CAPPRES_HORI_SUBT_TTML_Decoder  decoder = NULL;

  CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_decoder_new"));
  decoder = (CAPPRES_HORI_SUBT_TTML_Decoder)cappres_Malloc( sizeof (*decoder) );
  if (decoder)
  {
    memset( decoder, 0, sizeof(*decoder) );

    decoder->pes_buffer_size = PES_BUFFER_SIZE;
    decoder->current_pes_buffer_offest = 0u;
    decoder->pes_buffer = NULL;

    decoder->pes_buffer = (unsigned char*)cappres_Malloc(decoder->pes_buffer_size);
    if(decoder->pes_buffer == NULL)
    {
        CAPPRES_PRINT_E(("CAPPRES_Malloc failed for decoder->pes_buffer"));
        (void)cappres_Free(decoder);
        decoder = NULL;
    }
    else
    {
        memset(decoder->pes_buffer, 0, decoder->pes_buffer_size);
        CAPPRES_HORI_SUBT_TTML_reader_init(decoder->reader,
                                           decoder,
                                           (CAPPRES_HORI_SUBT_Reader_OutputFunc) CAPPRES_HORI_SUBT_TTML_decoder_output);
    }

  }

  CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_decoder_new"));
  return decoder;
}

void CAPPRES_HORI_SUBT_TTML_decoder_free(void*  decoder)
{
    CAPPRES_HORI_SUBT_TTML_Decoder TTMLDecoder = (CAPPRES_HORI_SUBT_TTML_Decoder)decoder;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_decoder_free");

    if(TTMLDecoder)
    {
        if(TTMLDecoder->pes_buffer)
        {
            (void)cappres_Free(TTMLDecoder->pes_buffer);
        }

        (void)cappres_Free( TTMLDecoder );
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_decoder_free");
}

static int CAPPRES_HORI_SUBT_TTML_reader_PageGetInsertionIndex(CWB_ArrayId aHorizontalSubtArray, Int64 start_time)
{
    CWB_Error                       errorCWB;
    CAPPRES_HORI_SUBT_TTML_Page     horizontalSubtData = NULL;
    int                             insertionIndex = (int) CWB_ARRAY_LENGTH(aHorizontalSubtArray);
    int iTempInsertionIndex     = insertionIndex;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_reader_PageGetInsertionIndex");

    CAPPRES_PRINT_I(("CWB_ARRAY_LENGTH=%d",insertionIndex));

    if(insertionIndex >= TTML_NB_MAX_PAGES_BUFFER-1)
    {
        CAPPRES_PRINT_W(("Dropping Subtitle entry as buffer overflow insertionIndex=%d > %d => return -1", insertionIndex, TTML_NB_MAX_PAGES_BUFFER));
        insertionIndex = -1;
    }
    else
    {
    /*predicate:- insert into the index where start_time>= value[index]*/

    /*if received page has no PTS value, add in the last*/
    if( ll_eqz(start_time))
    {
        CAPPRES_PRINT_I(("start is Zero, Append the page at last"));
    }
    else
    {
        while(insertionIndex > 0)
        {
            errorCWB = CWB_arrayGetElt(aHorizontalSubtArray, (Int32)insertionIndex - (Int32)1, (void **)&horizontalSubtData);
            if(errorCWB == CWB_SUCCESS)
            {
                if (ll_eqz(horizontalSubtData->page_start))
                {
                    /* do nothing: compare only when the read page Pts is non zero */
                }
                else if (ll_ge(start_time,horizontalSubtData->page_start))
                {
                    /* Insertion index is good */
                    break;
                }
                else
                {
                    iTempInsertionIndex = insertionIndex - 1;
                }
            }
            insertionIndex--;
        }
    }

  insertionIndex = iTempInsertionIndex;
    }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_reader_PageGetInsertionIndex");

  return insertionIndex;
}


/*This function calls XML parser to get xml tree */
static void CAPPRES_HORI_SUBT_TTML_reader_send_packet(CAPPRES_HORI_SUBT_TTML_Decoder decoder,
                                                                      const unsigned char* data,
                                                                      uint32_t prefixlen)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    SYSTEMUTIL_XML_Document_t Xml_Document  = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

    /*TODO: need to check for NULL value of decoder?*/
    uint8_t *tempStr = decoder->pes_buffer;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_reader_send_packet");

    CAPPRES_PRINT_I(("SUBTITLE: DELIVERY: %u %u\n",decoder->segment_starttimeInMilli.high,decoder->segment_starttimeInMilli.low));

    if(tempStr == NULL)
    {
        CAPPRES_PRINT_E(("tempStr is NULL"));
        return;
    }
    else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_Init()))
    {
        CAPPRES_PRINT_E(("SYSTEMUTIL_XML_Init failed"));
    }
    else if((status = SYSTEMUTIL_XML_ParseBuffer((uint8_t *)tempStr, &Xml_Document, cappres_player_systemutil_context)) != SYSTEMUTIL_STATUS_OK)
    {
        CAPPRES_PRINT_E(("Error in SYSTEMUTIL_XML_ParseBuffer status =0x%x",status));

        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_Term()))
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_XML_Term() Failed"));
        }

        return;
    }
    else if((status = CAPPRES_HORI_SUBT_process_TTML_Namespace(Xml_Document,
                                                                (const char *)tempStr ) != CAPPRES_STATUS_OK))
    {

        CAPPRES_PRINT_E(("Error in parsing of namespace by using the expat parser =0x%x",status));

        SYSTEMUTIL_XML_Document_free(Xml_Document);

        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_Term()))
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_XML_Term() Failed"));
        }
    }
    else
    {
        /*process xml tree*/
        CAPPRES_HORI_SUBT_process_TTML_doc(decoder->reader,Xml_Document);

        SYSTEMUTIL_XML_Document_free(Xml_Document);

        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_Term()))
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_XML_Term() Failed"));
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_reader_send_packet");

}

SYSTEM_STATUS CAPPRES_HORI_SUBT_TTML_Reader_SetEventManager(CAPPRES_HORI_SUBT_TTML_Reader TTMLReader)
{
    SYSTEM_STATUS                     status = CAPPRES_SUBT_TRACK_STATUS_OK;
    CAPPRES_HORI_SUBT_EventManager TTML_EventManager = TTMLReader->EventManager;
    CWB_Error                 errorCWB;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_Reader_SetEventManager");

   /*TODO - ADD structure to initalise array and ftn pointer*/

    errorCWB = CWB_arrayInitialize ((CWB_ArrayId) TTML_EventManager->subCache, sizeof (CAPPRES_HORI_SUBT_TTML_PageRec), TTML_NB_MAX_PAGES_BUFFER);
    if(errorCWB != CWB_SUCCESS)
    {
      CAPPRES_PRINT_E(("Can't initialize reader subCache"));
      status = CAPPRES_STATUS_ERROR;
    }
    else
    {
        TTML_EventManager->readerHandleFirstPageEvent  = CAPPRES_HORI_SUBT_TTML_reader_HandleFirstPageEvent;
        TTML_EventManager->readerHandleTimerCBEvent    = CAPPRES_HORI_SUBT_TTML_reader_HandleTimerCBEvent;
        TTML_EventManager->readerHandleTimeOutCBEvent  = CAPPRES_HORI_SUBT_TTML_reader_HandleTimeOutCBEvent;
        /* Below function is added for subtitle pause resume support */
        TTML_EventManager->readerHandlePauseResumeSubtitles  = CAPPRES_HORI_SUBT_TTML_reader_HandlePauseResumeSubtitles;
        TTML_EventManager->reader = TTMLReader;
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_Reader_SetEventManager");

    return status;
}

static void prepend(unsigned char* existing, const char* newStr,uint32_t offset)
{
    size_t len = strlen(newStr);
    size_t i;

    memmove(existing + len, existing, offset);

    for (i = 0u; i < len; ++i)
    {
        existing[i] = (unsigned char)newStr[i];
    }
}


void CAPPRES_HORI_SUBT_TTML_send_packet( void* decoder,const unsigned char* data,uint32_t prefixlen,size_t pts_hi, size_t pts_lo,ClockValue stc)
{
    CAPPRES_HORI_SUBT_TTML_Decoder  TTML_Decoder = (CAPPRES_HORI_SUBT_TTML_Decoder)decoder;

    bool val = false;

    static const char *xmlDeclarationTag = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>";
    static size_t xmlDeclSize;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_send_packet");

    xmlDeclSize = strlen("<?xml version=\"1.0\" encoding=\"UTF-8\"?>");

    CAPPRES_PRINT_I(("at %d",__LINE__));

    if(TTML_Decoder)
    {
        /* If the subtitle data is very big, it will be delivered to CAPPRESS as multiple PES packets and only the first PES will come with PTS in header.
           In this case segment timeline has to be extracted from the first packet itself.
           This function will be called with INVALID pts_hi and lo except for first packet. */
        if( !( (pts_hi == INVALID_SYNC_PTS) && (pts_lo == INVALID_SYNC_PTS) ) )
        {
            Int64 pesPTS = {pts_hi,pts_lo};

            if(GetSegmentTimelineFromPts(pesPTS,&TTML_Decoder->segment_starttimeInMilli) != OK)
            {
                TTML_Decoder->segment_starttimeInMilli.high = INVALID_SYNC_PTS;
                TTML_Decoder->segment_starttimeInMilli.low = INVALID_SYNC_PTS;
            }

            TTML_Decoder->pts_hi =pts_hi;
            TTML_Decoder->pts_lo = pts_lo;
            TTML_Decoder->stc = stc;
        }

        CAPPRES_PRINT_I(("at %d",__LINE__));

         CAPPRES_PRINT_I(("TTML_Decoder->pts_hi[0x%x] TTML_Decoder->pts_lo[0x%x]TTML_Decoder->stc.high[0x%x] TTML_Decoder->stc.low[0x%x], TTML_Decoder->segment_starttimeInMilli = %u %u",
                                TTML_Decoder->pts_hi,
                                TTML_Decoder->pts_lo,
                                TTML_Decoder->stc.high,
                                TTML_Decoder->stc.low,
                                TTML_Decoder->segment_starttimeInMilli.high,
                                TTML_Decoder->segment_starttimeInMilli.low));


        if((TTML_Decoder->current_pes_buffer_offest + prefixlen) < PES_BUFFER_SIZE)
        {
            memcpy(TTML_Decoder->pes_buffer+TTML_Decoder->current_pes_buffer_offest,data,prefixlen);
            TTML_Decoder->current_pes_buffer_offest += prefixlen;

            val = check_for_TTML_instance_complete(TTML_Decoder);
            if(val == true)
            {
                static const char *regex = "<\?xml\\s*\\r*\\n*version\\s?=\\s?('1\\.[0123456789]+'|\"1\\.[0123456789]+\")\\s*\\r*\\n*(encoding\\s?=\\s?('[^']*'|\"[^\"]*\"))?\\s*\\r*\\n*(standalone=('(yes|no)'|\"(yes|no)\"))?\\s*\\r*\\n*[\?]>";
                const char version[10]={0};
                const char encoding[20]={0};
                const char encodeName[20]={0};
                const char standalone[20]={0};
                const char standAloneValue[20]={0};
                const char singleQSD[10]={0};
                const char doubleQSD[10]={0};

                if(slre_match(SLRE_CASE_INSENSITIVE, regex, (const char *)TTML_Decoder->pes_buffer, (int)(strlen((const char *)TTML_Decoder->pes_buffer)),
                                        SLRE_STRING, sizeof(version), version,
                                        SLRE_STRING, sizeof(encoding), encoding,
                                        SLRE_STRING, sizeof(encodeName), encodeName,
                                        SLRE_STRING, sizeof(standalone), standalone,
                                        SLRE_STRING, sizeof(standAloneValue), standAloneValue,
                                        SLRE_STRING, sizeof(singleQSD), singleQSD,
                                        SLRE_STRING, sizeof(doubleQSD), doubleQSD) == NULL)
                {
                    CAPPRES_PRINT_I(("XML Declaration tag found \n"));
                    CAPPRES_HORI_SUBT_TTML_reader_send_packet(TTML_Decoder,(const unsigned char *)TTML_Decoder->pes_buffer,TTML_Decoder->pes_buffer_size);
                }
                else if((TTML_Decoder->current_pes_buffer_offest + xmlDeclSize) < PES_BUFFER_SIZE)
                {
                    CAPPRES_PRINT_W(("XML Declaration tag NOT found so inserting it\n"));
                    prepend(TTML_Decoder->pes_buffer,xmlDeclarationTag,TTML_Decoder->current_pes_buffer_offest);
                    TTML_Decoder->current_pes_buffer_offest += xmlDeclSize;
                    CAPPRES_HORI_SUBT_TTML_reader_send_packet(TTML_Decoder,(const unsigned char *)TTML_Decoder->pes_buffer,TTML_Decoder->pes_buffer_size);
                }
                else
                {
                    CAPPRES_PRINT_W(("After inserting xml declaration, size is more than allocated buffer\n "));
                    CAPPRES_PRINT_W(("<< PES data discarded - Crossing PES buffer limit after inserting the XML Declaration Tag>> Buffer_offset:[%u] Pes_data_size:[%u]"
                                                                                       ,TTML_Decoder->current_pes_buffer_offest, prefixlen ));
                }

                memset(TTML_Decoder->pes_buffer,0,TTML_Decoder->pes_buffer_size);
                TTML_Decoder->current_pes_buffer_offest = 0u;
            }
        }
        else
        {
            CAPPRES_PRINT_W(("<< PES data discarded - Crossing PES buffer limit >> Buffer_offset:[%u] Pes_data_size:[%u]"
                                                                    ,TTML_Decoder->current_pes_buffer_offest, prefixlen ));

            memset(TTML_Decoder->pes_buffer,0,TTML_Decoder->pes_buffer_size);
            TTML_Decoder->current_pes_buffer_offest = 0u;

            CAPPRES_PRINT_I(("PES DATA discontinuity - so FLUSHING PES_BUFFER"));
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_send_packet");
}

void CAPPRES_HORI_SUBT_TTML_decoder_set_display( CAPPRES_HORI_SUBT_TTML_Decoder  decoder,
                                 CAPPRES_HORI_SUBT_Display  display )
{
  decoder->display[0] = *display;
  display = display;
}

SYSTEM_STATUS CAPPRES_HORI_SUBT_TTML_CreateResource(void)
{
    SYSTEM_STATUS                     status = CAPPRES_SUBT_TRACK_STATUS_OK;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_CreateResource");


    TTML_gBitmapInfo_p= (CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P)cappres_Malloc((size_t)INITIAL_BITMAP_STORAGE_SIZE_TTML);
    if (TTML_gBitmapInfo_p== NULL)
    {
        CAPPRES_PRINT_E (("Memory Allocation to store Bitmap Info fails\n"));
        status = CAPPRES_SUBT_TRACK_STATUS_NO_MEMORY;
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_CreateResource");
    return status;
}

static bool check_for_TTML_instance_complete(CAPPRES_HORI_SUBT_TTML_Decoder decoder)
{
    bool status=false;
    const char *ttml_buffer = NULL;
    const char *offset_buffer = NULL;
    uint32_t buffer_len = 0U;
    static const char *regex =  "\\s*\\S*</tt\\s*\\r*\\n*>";

    CAPPRES_PRINT_FN_ENTRY(("check_for_TTML_instance_complete"));

    (void)decoder; /*misra*/

    if(decoder->current_pes_buffer_offest != 0u) /*todo >=5?*/
    {
        ttml_buffer = (const char *)decoder->pes_buffer;

        buffer_len = decoder->current_pes_buffer_offest;

        if(buffer_len > TTML_INSTANCE_COMPLETE_BUFFER_OFFSET)
        {
            offset_buffer =  ttml_buffer + buffer_len - TTML_INSTANCE_COMPLETE_BUFFER_OFFSET;
        }
        else
        {
            offset_buffer = ttml_buffer;
        }


        if(slre_match(SLRE_CASE_INSENSITIVE, regex, offset_buffer, (int)(strlen(offset_buffer)))  == NULL)
        {
            CAPPRES_PRINT_I(("End tag is present"));
            status = true;
        }
        else
        {
            status = false;
        }
    }
    CAPPRES_PRINT_FN_EXIT(("check_for_TTML_instance_complete"));
    return status;
}



void CAPPRES_HORI_SUBT_TTML_DestroyResource(void)
{
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_DestroyResource");

    (void) cappres_Free(TTML_gBitmapInfo_p);

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_DestroyResource");
}

void CAPPRES_HORI_SUBT_TTML_CWB_Delete(CAPPRES_HORI_SUBT_EventManager EventManager)
{
    CAPPRES_HORI_SUBT_TTML_Page   TTMLPage   = NULL;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_CWB_Delete");

    while((CWB_arrayGetElt(EventManager->subCache,0,(void **)&TTMLPage)) ==  CWB_SUCCESS)
    {
        destroy_Textlist(TTMLPage);
        destroy_ImageList(TTMLPage);

        CWB_arrayRemoveElt(EventManager->subCache,0);
    }

    CAPPRES_PRINT_I(("cwb_array_length=0x%x",CWB_ARRAY_LENGTH(EventManager->subCache)));

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_CWB_Delete");
}

void CAPPRES_HORI_SUBT_TTML_PESBuffer_Reset(CAPPRES_HORI_SUBT_EventManager EventManager)
{
    CAPPRES_HORI_SUBT_TTML_Reader reader = NULL;
    CAPPRES_HORI_SUBT_TTML_Decoder TTML_Decoder = NULL;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_PESBuffer_Reset");

    if(NULL != EventManager)
    {
        reader = (CAPPRES_HORI_SUBT_TTML_Reader) EventManager->reader;

        if(NULL != reader)
        {
            TTML_Decoder = (CAPPRES_HORI_SUBT_TTML_Decoder)reader->output;

            CAPPRES_PRINT_I(("Clearing PES buffer in CAPPRESS: TTML_Decoder->current_pes_buffer_offest = %d", TTML_Decoder->current_pes_buffer_offest));

            memset(TTML_Decoder->pes_buffer,0,TTML_Decoder->pes_buffer_size);
            TTML_Decoder->current_pes_buffer_offest = 0u;
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_PESBuffer_Reset");
}

static SYSTEM_STATUS page_clone(CAPPRES_HORI_SUBT_TTML_Page clonePage, CAPPRES_HORI_SUBT_TTML_Page sourcePage)
{
    SYSTEMUTIL_DLIST_ListNode_t textList  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t imageList  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t regionList  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CAPPRES_TTML_Region_List     sourceRegionNode = NULL;
    CAPPRES_TTML_Region_List     cloneRegionNode = NULL;

    CAPPRES_TTML_Subtitle_DataTextImage sourceTextNode = NULL;
    CAPPRES_TTML_Subtitle_DataTextImage cloneTextNode = NULL;

    CAPPRES_TTML_Subtitle_DataTextImage sourceImageNode = NULL;
    CAPPRES_TTML_Subtitle_DataTextImage cloneImageNode = NULL;

    SYSTEMUTIL_DLIST_ListNode_t lnode = NULL;
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;

    CAPPRES_PRINT_FN_ENTRY("page_clone");

    if(sourcePage != NULL && clonePage != NULL)
    {
        memset(clonePage,0,sizeof(CAPPRES_HORI_SUBT_TTML_PageRec));

        /* Start to make the copy of the source page*/
        clonePage->page_start           = sourcePage->page_start;
        clonePage->page_end             = sourcePage->page_end;
        clonePage->page_displayDuration = sourcePage->page_displayDuration;
        clonePage->delay                = sourcePage->delay;
        clonePage->system_pts           = sourcePage->system_pts;
        clonePage->system_pts_applied   = sourcePage->system_pts_applied;
        clonePage->totalRows            = sourcePage->totalRows;

        /* Region list in the source page is not null, hence we need to create the List*/
        if (sourcePage->textList != NULL)
        {
            /*Page contains the Region List, So Dlist is created to maintain the list of regions*/

            if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&clonePage->textList,cappres_player_systemutil_context, SYSTEMUTIL_DLIST_COUNT_T_MAX)))
            {
                CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Create failed, Not able to create the clone region list"));
                status = CAPPRES_STATUS_ERROR;
            }
            else
            {
                regionList = SYSTEMUTIL_DLIST_First(sourcePage->textList);

                while ((regionList != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) && (status == CAPPRES_STATUS_OK))
                {
                    sourceRegionNode = (CAPPRES_TTML_Region_List)SYSTEMUTIL_DLIST_NodeGet(regionList);

                    if(sourceRegionNode != NULL)
                    {
                        /*Create the clone region node*/
                        cloneRegionNode = (CAPPRES_TTML_Region_List)cappres_Malloc(sizeof(CAPPRES_TTML_Region_ListRec));

                        if(cloneRegionNode == NULL)
                        {
                            CAPPRES_PRINT_E(("cappres_Malloc failed"));
                            status = CAPPRES_STATUS_ERROR;
                        }
                        else
                        {
                            memset(cloneRegionNode,0,sizeof(CAPPRES_TTML_Region_ListRec));

                            /*extent and origin*/
                            cloneRegionNode->pageExtent = sourceRegionNode->pageExtent;
                            cloneRegionNode->pageOrigin = sourceRegionNode->pageOrigin;

                            cloneRegionNode->regionName = (char *)cappres_Malloc(strlen(sourceRegionNode->regionName)+1U);

                            if(cloneRegionNode->regionName == NULL)
                            {
                                CAPPRES_PRINT_E(("Failed to allocate the memory for region name"));
                                cappres_Free(cloneRegionNode);
                                status = CAPPRES_STATUS_ERROR;
                            }
                            else
                            {
                                memset(cloneRegionNode->regionName, 0, strlen(sourceRegionNode->regionName)+1U );
                                /*region name*/
                                strncpy(cloneRegionNode->regionName, sourceRegionNode->regionName, strlen(sourceRegionNode->regionName));
                                cloneRegionNode->regionName[strlen(sourceRegionNode->regionName)] = '\0';

                                /*textList*/
                                if (sourceRegionNode->textList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                                {
                                    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&cloneRegionNode->textList,cappres_player_systemutil_context, SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                                    {
                                        CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Create failed"));
                                        status = CAPPRES_STATUS_ERROR;
                                    }
                                    else
                                    {
                                        textList = SYSTEMUTIL_DLIST_First(sourceRegionNode->textList);

                                        while((textList != NULL) && (status == CAPPRES_STATUS_OK))
                                        {
                                            sourceTextNode = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(textList);

                                            if (sourceTextNode != NULL)
                                            {
                                                 if (sourceTextNode->SubtDataType == TTML_SUBT_DATA_TYPE_TEXT)
                                                 {
                                                     cloneTextNode = (CAPPRES_TTML_Subtitle_DataTextImage)cappres_Malloc(sizeof(CAPPRES_TTML_Subtitle_DataTextImageRec));

                                                     if(cloneTextNode == NULL)
                                                     {
                                                        CAPPRES_PRINT_E(("cappres_Malloc failed"));
                                                        cappres_Free(cloneRegionNode->regionName);
                                                        cappres_Free(cloneRegionNode);
                                                        status = CAPPRES_STATUS_ERROR;
                                                     }
                                                     else
                                                     {
                                                        memset(cloneTextNode, 0, sizeof(CAPPRES_TTML_Subtitle_DataTextImageRec));
                                                        cloneTextNode->SubtDataType = sourceTextNode->SubtDataType;
                                                        cloneTextNode->SubtData.subtTextData = (CAPPRES_HORI_SUBT_TTML_Text_List)cappres_Malloc(sizeof(CAPPRES_HORI_SUBT_TTML_Text_ListRec));

                                                        if (cloneTextNode->SubtData.subtTextData == NULL)
                                                        {
                                                            CAPPRES_PRINT_E(("cappres_Malloc failed"));
                                                            cappres_Free(cloneTextNode);
                                                            cappres_Free(cloneRegionNode->regionName);
                                                            cappres_Free(cloneRegionNode);

                                                            status = CAPPRES_STATUS_ERROR;
                                                        }
                                                        else
                                                        {
                                                            /*isnewrow, text align, style*/
                                                            cloneTextNode->SubtData.subtTextData->isNewRow = sourceTextNode->SubtData.subtTextData->isNewRow;
                                                            cloneTextNode->SubtData.subtTextData->pageTextAlign = sourceTextNode->SubtData.subtTextData->pageTextAlign;
                                                            cloneTextNode->SubtData.subtTextData->style = sourceTextNode->SubtData.subtTextData->style;
                                                            cloneTextNode->SubtData.subtTextData->subtStringSize = sourceTextNode->SubtData.subtTextData->subtStringSize;

                                                            cloneTextNode->SubtData.subtTextData->subtString = (unsigned char *)cappres_Malloc(sourceTextNode->SubtData.subtTextData->subtStringSize);

                                                            if(cloneTextNode->SubtData.subtTextData->subtString == NULL)
                                                            {
                                                                CAPPRES_PRINT_E(("cappres_Malloc failed"));
                                                                cappres_Free(cloneTextNode->SubtData.subtTextData);
                                                                cappres_Free(cloneTextNode);
                                                                cappres_Free(cloneRegionNode->regionName);
                                                                cappres_Free(cloneRegionNode);

                                                                status = CAPPRES_STATUS_ERROR;
                                                            }
                                                            else
                                                            {
                                                                memset(cloneTextNode->SubtData.subtTextData->subtString, 0, sourceTextNode->SubtData.subtTextData->subtStringSize);
                                                                /*substring*/
                                                                memcpy(cloneTextNode->SubtData.subtTextData->subtString, sourceTextNode->SubtData.subtTextData->subtString, cloneTextNode->SubtData.subtTextData->subtStringSize);

                                                                /*textlist node*/
                                                                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&lnode, cappres_player_systemutil_context, (void *)cloneTextNode)))
                                                                {
                                                                    CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                                                                    status = CAPPRES_STATUS_ERROR;
                                                                }
                                                                else
                                                                {
                                                                    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(cloneRegionNode->textList,lnode)))
                                                                    {
                                                                         CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Append failed"));
                                                                         status=CAPPRES_STATUS_ERROR;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                 }
                                            }
                                            textList = (SYSTEMUTIL_DLIST_ListNode_t)SYSTEMUTIL_DLIST_Next(sourceRegionNode->textList, textList);
                                        }

                                        if(status == CAPPRES_STATUS_OK)
                                        {
                                            /*textlist node*/
                                            if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&lnode, cappres_player_systemutil_context, (void *)cloneRegionNode)))
                                            {
                                                CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                                                status = CAPPRES_STATUS_ERROR;
                                            }
                                            else
                                            {
                                                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(clonePage->textList,lnode)))
                                                {
                                                     CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Append failed"));
                                                     status=CAPPRES_STATUS_ERROR;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    regionList = SYSTEMUTIL_DLIST_Next(sourcePage->textList, regionList);
                }
            }
        }

        if(status != CAPPRES_STATUS_OK)
        {
            destroy_Textlist(clonePage);
        }
        else if (sourcePage->imageList != NULL)
        {
            if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&clonePage->imageList,cappres_player_systemutil_context, SYSTEMUTIL_DLIST_COUNT_T_MAX)))
            {
                CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Create failed"));
                status = CAPPRES_STATUS_ERROR;
            }
            else
            {
                imageList = SYSTEMUTIL_DLIST_First(sourcePage->imageList);

                while((imageList != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) && (status == CAPPRES_STATUS_OK))
                {
                    sourceImageNode = (CAPPRES_TTML_Subtitle_DataTextImage)SYSTEMUTIL_DLIST_NodeGet(imageList);

                    if(sourceImageNode != NULL)
                    {
                        /*Create the clone text node*/
                        cloneImageNode = (CAPPRES_TTML_Subtitle_DataTextImage)cappres_Malloc(sizeof(CAPPRES_TTML_Subtitle_DataTextImageRec));

                        if(cloneImageNode == NULL)
                        {
                            CAPPRES_PRINT_E(("cappres_Malloc failed"));
                            status =CAPPRES_STATUS_ERROR;
                        }
                        else
                        {
                            memset(cloneImageNode, 0, sizeof(CAPPRES_TTML_Subtitle_DataTextImageRec));
                            cloneImageNode->SubtDataType = sourceImageNode->SubtDataType;

                            if ( sourceImageNode->SubtData.subtImageData != NULL)
                            {
                                cloneImageNode->SubtData.subtImageData = (CAPPRES_HORI_SUBT_TTML_Image_List)cappres_Malloc(sizeof(CAPPRES_HORI_SUBT_TTML_Image_ListRec));

                                if (cloneImageNode->SubtData.subtImageData == NULL)
                                {
                                    CAPPRES_PRINT_E(("cappres_Malloc failed"));
                                    cappres_Free(cloneImageNode);
                                    status =CAPPRES_STATUS_ERROR;
                                }
                                else
                                {
                                    memset(cloneImageNode->SubtData.subtImageData, 0, sizeof(CAPPRES_HORI_SUBT_TTML_Image_ListRec));

                                    /*image size*/
                                    cloneImageNode->SubtData.subtImageData->imageDataSize = sourceImageNode->SubtData.subtImageData->imageDataSize;

                                    cloneImageNode->SubtData.subtImageData->imageData = (uint8_t *)cappres_Malloc(cloneImageNode->SubtData.subtImageData->imageDataSize);

                                    if(cloneImageNode->SubtData.subtImageData->imageData == NULL)
                                    {
                                        CAPPRES_PRINT_E(("cappres_Malloc failed"));
                                        cappres_Free(cloneImageNode->SubtData.subtImageData);
                                        cappres_Free(cloneImageNode);
                                        status = CAPPRES_STATUS_ERROR;
                                    }
                                    else
                                    {
                                        memset(cloneImageNode->SubtData.subtImageData->imageData, 0, cloneImageNode->SubtData.subtImageData->imageDataSize);
                                        memcpy(cloneImageNode->SubtData.subtImageData->imageData,sourceImageNode->SubtData.subtImageData->imageData, cloneImageNode->SubtData.subtImageData->imageDataSize);

                                        cloneImageNode->SubtData.subtImageData->pageTextAlign     = sourceImageNode->SubtData.subtImageData->pageTextAlign;
                                        cloneImageNode->SubtData.subtImageData->pageExtent        = sourceImageNode->SubtData.subtImageData->pageExtent;
                                        cloneImageNode->SubtData.subtImageData->pageOrigin        = sourceImageNode->SubtData.subtImageData->pageOrigin;
                                        cloneImageNode->SubtData.subtImageData->pageImagePosition = sourceImageNode->SubtData.subtImageData->pageImagePosition;
                                        cloneImageNode->SubtData.subtImageData->regionAreaInPercent = sourceImageNode->SubtData.subtImageData->regionAreaInPercent;
                                        /*Create image node in the Image DLIST*/

                                        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&lnode, cappres_player_systemutil_context, (void *)cloneImageNode)))
                                        {
                                            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                                            status = CAPPRES_STATUS_ERROR;
                                        }
                                        else
                                        {
                                            if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(clonePage->imageList,lnode)))
                                            {
                                                CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Append failed"));
                                                status = CAPPRES_STATUS_ERROR;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    imageList = SYSTEMUTIL_DLIST_Next(sourcePage->imageList,imageList);
                }
            }

            if(status != CAPPRES_STATUS_OK)
            {
                destroy_Textlist(clonePage);
                destroy_ImageList(clonePage);
            }
        }
        else
        {
            /*MISRA*/
        }
    }
    else
    {
        CAPPRES_PRINT_I(("either source/clone page is NULL source[%p] clone[%p]",sourcePage,clonePage));
    }

    CAPPRES_PRINT_FN_EXIT("page_clone");

    return status;
}

