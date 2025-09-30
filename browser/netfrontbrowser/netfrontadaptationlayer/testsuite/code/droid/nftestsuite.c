/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Wave Peer
*  File Name           :  nftestsuite.c
*  Author              :  shivkumara
*
*  Description         :  This file contains API's which is having functionality
*						  like, creating and writing data into a XML file for
*						  automation testing
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

#include "appmgr.h"
#include "davinciapi.h"
#include "api_dvci.h"


#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "NetFrontP.h"
#include "netappdef.h"
#include "netfunctdec.h"

#include "netfrontpanel.h"
#include "nfwavepeer.h"
#include "nftestsuite.h"
#include "nffile.h"
#include "netfrontdebug.h"

#ifdef ENABLE_NF_TESTSUITE
#ifdef NF_DEBUG
    #define NF_DBG(params)      NF_TESTSUITE_DBG(params)
#else
    #define NF_DBG(params)
#endif

/* TODO: all this length need to check */
/* as of now we are sending small text line, so max length of a buffer
   is 400 approx, need to calculate exact one */
#define MAX_LEN_OF_BUFFER               (512)
#define MAX_LEN_TEXT_STRING             (100)
#define MAX_LEN_FONT_FAMILY             (150)
#define MAX_LEN_FILE_PATH               (50)
#define MAX_LEN_OF_RES_DATA             (40)
#define SCENARIO_ALERT_STR_LEN          (2)
#define URL_ALERT_STR_LEN               (3)
#define COMPLETED_ALERT_STR_LEN         (4)
#define TEXT_ALERT_STR_LEN              (4)
#define LINE_ALERT_STR_LEN              (4)
#define RESULT_PAGE_ALERT_STR_LEN       (6)
#define LEN_OF_SCENARIO_STR             (5)
#define XML_RES_ALERT_STR_LEN           (9)
#define LEN_OF_RES_STR                  (7)
#define SCENARIO_ALERT                  ("tc")
#define URL_ALERT                       ("url")
#define COMPLETED_ALERT                 ("done")
#define RESULT_PAGE_ALERT               ("result")
#define XML_RES_ALERT                   ("EndSummary")
#define XML_TAG_DATA                    ("data")
#define XML_TAG_TEXT                    ("text")
#define XML_TAG_STRING                  ("string")
#define XML_TAG_COLOR                   ("color")
#define XML_TAG_FONT                    ("font-family")
#define XML_TAG_CHARSET                 ("charset")
#define XML_TAG_SIZE                    ("font-size")
#define XML_TAG_LEN                     ("length")
#define XML_TAG_POSITION                ("position")
#define XML_TAG_URL                     ("url")
#define XML_TAG_VALUE                   ("value")
#define XML_TAG_POSITION_LEFT           ("left")
#define XML_TAG_POSITION_TOP            ("top")
#define XML_TAG_POSITION_WIDTH          ("width")
#define XML_TAG_POSITION_HEIGHT         ("height")
#define XML_TAG_RECT_POSITION_LEFT      ("rect_left")
#define XML_TAG_RECT_POSITION_TOP       ("rect_top")
#define XML_TAG_RECT_POSITION_WIDTH     ("rect_width")
#define XML_TAG_RECT_POSITION_HEIGHT    ("rect_height")
#define XML_TAG_RECT_COLOR              ("rect_color")
#define XML_TAG_RECT_POSITION           ("rect_position")
#define XML_TAG_ARC                     ("arcs")
#define XML_TAG_ARC_IN_ANGLE            ("arc_angle")
#define XML_TAG_ARC_IN_ANGLE_RELATIVE   ("arc_angle_relative")
#define XML_TAG_ARC_IN_RECT             ("arc_in_rect")
#define XML_TAG_ARC_IN_RECT_LEFT        ("arc_in_rect_left")
#define XML_TAG_ARC_IN_RECT_TOP         ("arc_in_rect_top")
#define XML_TAG_ARC_IN_RECT_WIDTH       ("arc_in_rect_width")
#define XML_TAG_ARC_IN_RECT_HEIGHT      ("arc_in_rect_height")
#define XML_TAG_LINE                    ("line")
#define XML_TAG_RECT                    ("rect")
#define XML_TAG_RES                     ("res")
#define FILE_EXTENSION                  (".xml")
#define FILE_EXTN_FOR_BIN               (".bin")
#define XML_FILE_START_DATA             ("<?xml version=\"1.0\" encoding=\"UTF-8\" ?>")

/*****************************************Static Declarations*******************************************************************/

static FILE *fptr = NULL;
static UBYTE scenario[LEN_OF_SCENARIO_STR] = {'\0'};
static FILE *bin_fptr = NULL;
static FILE *xml_fptr = NULL;
static BOOLEAN bin_need_to_close = FALSE;
static void WriteXMLResultInFile(UBYTE* res_buffer);
static void WriteBinaryCompResultInFile(USHORT comp_res);
static void CreateXmlDataFromAlertMsg(slim_char* msg, UBYTE *buffer, BOOLEAN *file_to_close);

/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteDataIntoXML
* Description   :   This function creates the xml file and writes all the XML details in it.
*
* Parameters    :   UBYTE* msg - Alert Message to be written in xml file.
*
* Returns       :   None
*****************************************************************************/
void NFTESTSUITE_WriteDataIntoXML(UBYTE* msg)
{
    UBYTE temp_buffer[MAX_LEN_OF_BUFFER]= {'\0'};
    UBYTE file_path[MAX_LEN_FILE_PATH]  = {'\0'};
    BOOLEAN file_to_close = FALSE;

    NF_ENTRY_DBG(("NFTESTSUITE_WriteDataIntoXML"));
    if(NULL != msg)
    {
        if ((NULL == fptr) && (0 == strncmp(SCENARIO_ALERT, msg, SCENARIO_ALERT_STR_LEN)))
        {
            sprintf(file_path, "%s/%s%s", NETFRONT_FILE_START_PATH, msg, FILE_EXTENSION);
            fptr = fopen(file_path, "w+");
            memset (scenario, 0x00, LEN_OF_SCENARIO_STR);
            sprintf (scenario, "%s" , msg);
            if(NULL != fptr)
            {
                fwrite((const void*)XML_FILE_START_DATA, strlen(XML_FILE_START_DATA), 1, fptr);
            }
        }
        CreateXmlDataFromAlertMsg(msg, temp_buffer, &file_to_close);
        if (NULL != fptr)
        {
            fwrite((const void*)temp_buffer, strlen(temp_buffer), 1, fptr);
            if (TRUE == file_to_close)
            {
                fclose(fptr);
                fptr =NULL;
                NF_DBG(("NFTESTSUITE_WriteDataIntoXML: xml file closed"));
            }
        }
        else
        {
           NF_ERROR_DBG(("NFTESTSUITE_WriteDataIntoXML: fptr is NULL"));
        }
    }
    NF_EXIT_DBG(("NFTESTSUITE_WriteDataIntoXML"));
}

/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteArcInfo()
* Description   :   Interface for writing arc details
*
* parameters    :   in_angle_from
*                    Angle from which drawing starts (0–360)
*                   in_angle_relative
*                    Angle at which drawing ends (angle relative to start angle)
*
* Returns       :   None
*****************************************************************************/

void NFTESTSUITE_WriteArcInfo(TRect *in_rect ,slim_int in_angle_from, slim_int in_angle_relative)
{
    UBYTE buffer[MAX_LEN_OF_BUFFER] = {'\0'};

    NF_ENTRY_DBG(("NFTESTSUITE_WriteArcInfo()"));

    sprintf(buffer, "%s:\n<%s>\n"
                 "<%s %s=\"%d\" %s=\"%d\"> </%s>\n"
                 "<%s %s=\"%d\" %s=\"%d\" %s=\"%d\" %s=\"%d\"> </%s>\n"
                 "</%s>\n\n",
        XML_TAG_ARC, XML_TAG_ARC,
        XML_TAG_ARC_IN_ANGLE, XML_TAG_ARC_IN_ANGLE, in_angle_from, XML_TAG_ARC_IN_ANGLE_RELATIVE, in_angle_relative, XML_TAG_ARC_IN_ANGLE,
        XML_TAG_ARC_IN_RECT, XML_TAG_ARC_IN_RECT_LEFT, in_rect->fX, XML_TAG_ARC_IN_RECT_TOP, in_rect->fY, XML_TAG_ARC_IN_RECT_WIDTH, in_rect->fWidth,
        XML_TAG_ARC_IN_RECT_HEIGHT, in_rect->fHeight, XML_TAG_ARC_IN_RECT, XML_TAG_ARC);
    NF_DBG(("NFTESTSUITE_WriteArcInfo(): buffer:[%s]", buffer));
    NFTESTSUITE_WriteDataIntoXML(buffer);
    NF_EXIT_DBG(("NFTESTSUITE_WriteArcInfo()"));
}

/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteRectInfo()
* Description   :   Interface for writing rect details
*
* parameters[in]:   in_rect
*                    Pointer to rectangle used to draw
*                   in_color
*                    Color for filling (32-bit color)
*
* Returns       :   None
*****************************************************************************/
void NFTESTSUITE_WriteRectInfo(TRect *in_rect, TColor in_color)
{
    UBYTE temp_buf[MAX_LEN_OF_BUFFER] = {'\0'};
    RECT_AREA content_area = {0};

    NF_ENTRY_DBG(("NFTESTSUITE_WriteRectInfo()"));
    NetfrontPanel_GetContentBrowserArea(&content_area);

    if  ((content_area.xpos == in_rect->fX) && (content_area.ypos == in_rect->fY)
        && (content_area.width ==in_rect->fWidth) && (content_area.height == in_rect->fHeight))
    {
        NF_ERROR_DBG(("NFTESTSUITE_WriteRectInfo(): content area and data area has same coordinates."));
    }
    else
    {
        sprintf(temp_buf, "%s:\n<%s>\n"
                "<%s %s=\"%d\" %s=\"%d\" %s=\"%d\" %s=\"%d\"> </%s>\n"
                "<%s %s=\"%X\"> </%s>\n"
                "</%s>\n\n",
            XML_TAG_RECT, XML_TAG_RECT,
            XML_TAG_RECT_POSITION, XML_TAG_RECT_POSITION_LEFT, in_rect->fX, XML_TAG_RECT_POSITION_TOP, in_rect->fY,
            XML_TAG_RECT_POSITION_WIDTH, in_rect->fWidth, XML_TAG_RECT_POSITION_HEIGHT, in_rect->fHeight, XML_TAG_RECT_POSITION,
            XML_TAG_RECT_COLOR, XML_TAG_VALUE, in_color, XML_TAG_RECT_COLOR, XML_TAG_RECT);
        NFTESTSUITE_WriteDataIntoXML(temp_buf);
    }
    NF_EXIT_DBG(("NFTESTSUITE_WriteRectInfo()"));
}

/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteTextInfo
* Description   :   Interface for writing text details
*
* parameters    :   in_x
*                    Left x coordinate of string \n
*                    Negative number can be specified
*                   in_y
*                    y coordinate of ascender line of string \n
*                    Negative number can be specified
*                   in_text
*                    String to draw (substring)
*                   in_len
*                    Length of in_text (>=0) (bytes)
*                   in_color
*                    Drawing color (32-bit color)
*                   in_font
*                    Font ID of font to use
*                   in_clip
*                    Pointer to clipping rectangle \n
*                    (in_clip->fX, in_clip->fY) and (in_clip->fX + in_clip->fWidth, \n
*                    in_clip->fY + in_clip->fHeight) must be coordinates on screen.
*
* Returns       :   None
*****************************************************************************/
void NFTESTSUITE_WriteTextInfo(slim_int in_x, slim_int in_y,
                               slim_char *in_text, slim_int in_len, TColor in_color,
                               slim_int charset, DavinciFont *df, TRect *in_clip)
{
    UBYTE count = 0;
    UBYTE temp_buf[MAX_LEN_OF_BUFFER] = {'\0'};
    UBYTE text_str[MAX_LEN_TEXT_STRING] = {'\0'};
    UBYTE font_name[MAX_LEN_FONT_FAMILY] ={'\0'};

    NF_ENTRY_DBG(("NFTESTSUITE_WriteTextInfo"));
    while (df->fontName[count] != '\0')
    {
        font_name[count] = df->fontName[count];
        count++;
    }
    strncpy(text_str, in_text, in_len);
    sprintf(temp_buf, "%s:\n<%s>\n"
                        "<%s %s=\"%d\" %s=\"%d\" %s=\"%d\" %s=\"%d\"> </%s>\n"
                        "<%s %s=\'%s\'> </%s>\n"
                        "<%s %s=\'%s\'> </%s>\n"
                        "<%s %s=\"%d\"> </%s>\n"
                        "<%s %s=\"%X\"> </%s>\n"
                        "<%s %s=\"%d\"> </%s>\n"
                        "</%s>\n\n",
            XML_TAG_TEXT, XML_TAG_TEXT,
            XML_TAG_POSITION, XML_TAG_POSITION_LEFT, in_x, XML_TAG_POSITION_TOP, in_y,
            XML_TAG_POSITION_WIDTH, in_clip->fWidth, XML_TAG_POSITION_HEIGHT, in_clip->fHeight, XML_TAG_POSITION,
            XML_TAG_STRING, XML_TAG_VALUE, text_str, XML_TAG_STRING,
            XML_TAG_FONT, XML_TAG_VALUE, font_name, XML_TAG_FONT,
            XML_TAG_CHARSET, XML_TAG_VALUE, charset, XML_TAG_CHARSET,
            XML_TAG_COLOR, XML_TAG_VALUE, in_color, XML_TAG_COLOR,
            XML_TAG_LEN, XML_TAG_VALUE, in_len, XML_TAG_LEN,
            XML_TAG_TEXT);

    NFTESTSUITE_WriteDataIntoXML(temp_buf);
    NF_EXIT_DBG(("NFTESTSUITE_WriteTextInfo"));
}

/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteByteDataInFile
* Description   :   This function creates the binary file with canvas information.
*
* Parameters    :   None
* Returns       :   None
*****************************************************************************/
void NFTESTSUITE_WriteByteDataInFile(void)
{
    DavinciCanvas* canvas = NULL;
    FILE *file_handle =  NULL;
    UBYTE file_path[MAX_LEN_FILE_PATH] = {'\0'};
    slim_int count = 0;
    RECT_AREA content_area = {0};
	UBYTE* buffer = NULL;
    USHORT file_ret = -1;
    UBYTE one_char = 0;
    slim_int buffer_size = 0;

	NF_ENTRY_DBG(("NFTESTSUITE_WriteByteDataInFile"));
    canvas = NetFrontWavePeer_GetOnScreenCanvas();
    if (NULL != canvas)
    {
        APIDavinci_GetSurfaceMemory(canvas, &buffer);
        APIDavinci_GetRealCanvasDimensions(canvas, &content_area.width, &content_area.height);
        buffer_size = (content_area.width - content_area.xpos)*(content_area.height - content_area.ypos)* BYTE_PER_PIXEL;
        if(scenario[0] != '\0')
        {
            sprintf(file_path, "%s/%s%s", NETFRONT_BINARY_FILE_START_PATH, scenario, FILE_EXTN_FOR_BIN);
            file_handle = fopen (file_path, "r");
            if (NULL == file_handle)
            {
                file_handle = fopen(file_path, "wb+");
                if(file_handle != NULL)
                {
                    fwrite(buffer, buffer_size, 1, file_handle);
                    fclose(file_handle);
                    file_handle = NULL;
                }
            }
            else
            {
                while(count < buffer_size)
                {
                    /* Binary canvas comparision */
                    fread(&one_char, sizeof(UBYTE), 1, file_handle);
                    file_ret = strncmp(&buffer[count], &one_char, 1);
                    count ++;
                    if(file_ret != 0)
                    break;
                }
                fclose(file_handle);
                file_handle = NULL;
                WriteBinaryCompResultInFile(file_ret);
            }
        }
        else
        {
            NF_ERROR_DBG(("NFTESTSUITE_WriteByteDataInFile: scenario is NULL"));
        }
        APIDavinci_ReleaseSurfaceMemory(canvas);
    }
    else
    {
         NF_ERROR_DBG(("NFTESTSUITE_WriteByteDataInFile: canvas is NULL"));
    }
    NF_EXIT_DBG(("NFTESTSUITE_WriteByteDataInFile"));
}

/*****************************************************************************
* Function Name :   CreateXmlDataFromAlertMsg
* Description   :   This function creates the xml data format from the alert messages.
*
* Parameters    :   UBYTE* msg - Message to be written in xml file.
*                   UBYTE* buffer - XML data
*                   BOOLEAN* file_to_close - whether xml file needs to be closed after writing or not.
*
* Returns       :   None
*****************************************************************************/
static void CreateXmlDataFromAlertMsg(UBYTE* msg, UBYTE* buffer, BOOLEAN* file_to_close)
{
    UBYTE* token = NULL;
    UBYTE res_buffer[MAX_LEN_OF_BUFFER]={"\0"};

    if (0 == strncmp(SCENARIO_ALERT, msg, SCENARIO_ALERT_STR_LEN))
    {
        sprintf (buffer, "\n<%s>\n", msg);
    }
    else if (0 == strncmp(XML_RES_ALERT, msg, XML_RES_ALERT_STR_LEN))
    {
        token = strtok(msg, ":");
        token = strtok(NULL, ":");
        sprintf(res_buffer, "\n<%s> %s \n</%s>", XML_RES_ALERT, (char*)token, XML_RES_ALERT);
        /* Writing final result XML data for CI */
        WriteXMLResultInFile(res_buffer);
    }
    else if (0 == strncmp(URL_ALERT, msg, URL_ALERT_STR_LEN))
    {
        token = strtok(msg, ":");
        token = strtok(NULL, ":");
        sprintf(buffer, "\n<%s> %s </%s>\n", XML_TAG_URL, (char*)token, XML_TAG_URL);
    }
    else if (0 == strncmp(COMPLETED_ALERT, msg, COMPLETED_ALERT_STR_LEN))
    {
        token = strtok(msg, ":");
        token = strtok(NULL, ":");
        sprintf(buffer, "</%s>", (char*)token);
        *file_to_close = TRUE;
    }
    else if ((0 == strncmp(XML_TAG_TEXT, msg, TEXT_ALERT_STR_LEN)) ||
            (0  == strncmp(XML_TAG_RECT, msg, TEXT_ALERT_STR_LEN)) ||
            (0  == strncmp(XML_TAG_ARC, msg, TEXT_ALERT_STR_LEN)))
    {
        token = strtok(msg, ":");
        token = strtok(NULL, ":");
        if(NULL != token)
        {
            strcpy(buffer, token);
        }
    }
    else if (0 == strncmp(RESULT_PAGE_ALERT, msg, RESULT_PAGE_ALERT_STR_LEN))
    {
        bin_need_to_close  = TRUE;
    }
    else
    {
        NF_ERROR_DBG(("CreateXmlDataFromAlertMsg: Invalid alert message\n"));
    }
}

/*****************************************************************************
* Function Name :   WriteBinaryCompResultInFile
* Description   :   This function creates the binary result file with binary results.
*
* Parameters    :   USHORT comp_res - Stores the binary computed result flag.
* Returns       :   None
*****************************************************************************/
static void WriteBinaryCompResultInFile(USHORT comp_res)
{
    UBYTE res[LEN_OF_RES_STR] = {'\0'};
    UBYTE res_data[MAX_LEN_OF_RES_DATA] = {'\0'};

    if (NULL == bin_fptr)
    {
        bin_fptr = fopen(NETFRONT_XML_BIN_RESULT_PATH, "w+");
        if (bin_fptr != NULL)
        {
            fwrite(XML_FILE_START_DATA, strlen(XML_FILE_START_DATA), 1, bin_fptr);
            sprintf(res_data, "\n<%s>", RESULT_PAGE_ALERT);
            fwrite(res_data, strlen(res_data), 1, bin_fptr);
        }
        else
        {
            NF_ERROR_DBG(("WriteBinaryCompResultInFile: bin_fptr is NULL"));
        }
    }
    if (comp_res == 0)
    {
        strncpy(res, (const char*)"Passed", 7);
    }
    else
    {
        strncpy(res, (const char*)"Failed", 7);
    }
    sprintf(res_data, "\n\t<%s %s=\"%s\"> </%s>", scenario, XML_TAG_VALUE, res, scenario);
    memset (scenario, 0x00, LEN_OF_SCENARIO_STR);
    if (NULL != bin_fptr)
    {
        fwrite(res_data, strlen(res_data), 1, bin_fptr);
        if (bin_need_to_close == TRUE)
        {
            memset(res_data, 0x00, MAX_LEN_OF_RES_DATA);
            sprintf(res_data, "\n</%s>", RESULT_PAGE_ALERT);
            fwrite(res_data, strlen(res_data), 1, bin_fptr);
            fclose(bin_fptr);
            bin_fptr = NULL;
            bin_need_to_close = FALSE;
        }
    }
}

/*****************************************************************************
* Function Name :   WriteXMLResultInFile
* Description   :   This function creates the final xml result file with all the results and
*                   this xml information is used by CI.
*
* Parameters    :   UBYTE* res_buffer - Final XML result data for CI.
* Returns       :   None
*****************************************************************************/
static void WriteXMLResultInFile(UBYTE* res_buffer)
{
    if (xml_fptr == NULL)
    {
        xml_fptr = fopen(NETFRONT_XML_RESULT_PATH, "w+");
        if (xml_fptr != NULL)
        {
            fwrite(XML_FILE_START_DATA, strlen(XML_FILE_START_DATA), 1, xml_fptr);
            fwrite((const void*)res_buffer, strlen(res_buffer), 1, xml_fptr);
            fclose(xml_fptr);
            xml_fptr = NULL;
        }
        else
        {
            NF_ERROR_DBG(("WriteXMLResultInFile: result XML file creation failed"));
        }
    }
}
#endif /* ENABLE_NF_TESTSUITE */

