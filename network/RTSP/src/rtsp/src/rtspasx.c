/*****************************************************************************
*  Copyright (c) 1996-2007  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS HD VOD
*  Task/Module Name    : RTSP
*  File Name           :  rtspasx.c
*  Author              :  Abhishek N
*  Originated          :
*
*  Description         : RTSP Asx Parser.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"
#include "rtspasx.h"


/* Stream types */
typedef enum
{
	NO_STRM,
	HTTP_STRM,
	RTSP_STRM,
	UDP_STRM,
    IGMP_STRM,
	RTP_STRM,
	SLV_STRM,
    FTP_STRM,
    FILE_STRM
} STREAM_TYPE;

#if 0
static struct
{
    STREAM_TYPE type;
    uint8_t *scheme;
    int16_t def_port;
} url_id[] = {
    {HTTP_STRM, "http://", 80},
    {RTSP_STRM, "rtsp://", 554},
    {UDP_STRM,  "udp://",  4444},
    {IGMP_STRM, "igmp://", 4444},
    {RTP_STRM,  "rtp://",  4444},
    {SLV_STRM,  "rtpsl://",4444},
    {FTP_STRM,  "ftp://",  21},
    {FILE_STRM, "file:", 0}
};
#endif
/* ASX param types */
typedef enum
{
    NO_ASX_STR,
    BAD_ASX_STR,
    ENTRY_ASX_STR,
    END_ENTRY_ASX_STR,
    SERVER_LIST_STR,
    URL_ASX_STR
} ASX_PARAM_TYPE;

typedef struct
{
    ASX_PARAM_TYPE id;
    uint8_t *name;
} ASX_PLST_PARAM;

static ASX_PLST_PARAM param_list[] = {
    { SERVER_LIST_STR,  "Server" }
};



/* Find in given string known play list tags and return param type */
static ASX_PARAM_TYPE get_str_type(uint8_t *asx_str, uint8_t *ret_str, uint16_t *priority)
{
    uint8_t str_tmp[MAX_RTSP_URL_LENGTH];
    uint8_t *str_ptr = NULL, *url_ptr = NULL, *pr_ptr = NULL, *ptr = NULL;
    uint8_t *BeginUrlPtr, *EndUrlPtr;
    uint8_t ParamName[30];
    int i;
    uint32_t str_len = 0;

    if (strlen(asx_str) > sizeof(str_tmp) - 1)
		{
			return BAD_ASX_STR;
		}

    /* removing beginnig spaces or tabs */
    while ((asx_str[0] == ' ') || (asx_str[0] == '\t'))
		{
			asx_str++;
		}

    strncpy(str_tmp, asx_str, sizeof(str_tmp) - 1);
    /* ULive01298551 */
    str_len = strlen(asx_str);
    str_tmp[str_len] = '\0' ;

    /* ENTRY tag: <ENTRY  */
    if ((str_ptr = strstr(str_tmp, "<Entry")) != NULL)
    {
        if ((str_ptr = strstr(str_ptr, "")) != NULL)
        {
            if ((str_ptr = strstr(str_ptr, "NO")) != NULL)
						{
							strcpy(ret_str, "NO");
						}
					else
						{
							strcpy(ret_str, "YES");
						}
        }
        return ENTRY_ASX_STR;
    }

    /* close ENTRY tag */
    if (strstr(str_tmp, "</Entry>"))
    {
    	return END_ENTRY_ASX_STR;
    }

    /* PARAM NAME tag:
       name: <PARAM NAME
       attributes: "SERVERLIST" values: list of alternative servers separated by comma
    */
    if(strstr(str_tmp, "<PARAM NAME") != NULL)
    {
        if (sscanf(str_tmp,"<PARAM NAME = \"%29s VALUE = \"%255s\" />", ParamName, ret_str) == 2)
        {
            if((ptr = strrchr(ParamName, '"')) != NULL)
						{
							*ptr = 0;
						}
					if((ptr = strrchr(ret_str, '"')) != NULL)
						{
							*ptr = 0;
						}
					for(i = 0; i < sizeof(param_list)/sizeof(param_list[0]);i++)
						{
							if(strcmp(ParamName, param_list[i].name) == 0)
								{
									return param_list[i].id;
								}
						}
				}
        return NO_ASX_STR;
    }

    /* URL tag:
        name: <REF HREF="<URL string (HTTP, UDP, RTPSL, RTSP) protocols>" />
    */
    if ((str_ptr = strstr(str_tmp, "<ref")) == NULL)
    {
        return NO_ASX_STR;
    }

    if ((BeginUrlPtr = strstr(str_tmp, " HREF")) == NULL)
    {
        return NO_ASX_STR;
    }

    while ((*BeginUrlPtr != '\0') && (*BeginUrlPtr != '"'))
		{
			BeginUrlPtr++;
		}
	if (*BeginUrlPtr == '"')
		{
			BeginUrlPtr++;
		}

    url_ptr = str_ptr = BeginUrlPtr;

    asx_str += url_ptr - str_tmp;

    EndUrlPtr = strchr(asx_str, '"');
    if (EndUrlPtr == NULL)
		{
			return NO_ASX_STR;
		}

    *EndUrlPtr = 0;
    strcpy(ret_str, asx_str);

	/* parsing priority */
    if (priority != NULL)
    {
        *priority = 0; /* set default priority */
        if ((pr_ptr = strstr(EndUrlPtr + 1, "PR=")) != NULL)
        {
            if ((pr_ptr = strchr(pr_ptr, '"')) != NULL)
					{
						*priority = atoi(pr_ptr);
					}
				}
		}
    return URL_ASX_STR;
}

/* Takes the ASX file & returns the URL list corresponding to the Entry no requested */
uint16_t RtspASXPlaylistFileParser(uint8_t *pl_buf,uint8_t *entry_no, PLST_ENTRY *pl_entry)
{
	uint8_t *str_ptr, *end_str_ptr, ret_str[MAX_RTSP_URL_LENGTH];
    uint16_t prior = 0;
    uint16_t entry_count = 0, serv_entry = 0;
    bool entry_found = _FALSE, serv_list = _FALSE;
    uint16_t status = RTSP_ERR_OK;
	RTSP_DEBUG_TRACE(("\nEntering RtspASXPlaylistFileParser \n"));
	str_ptr = pl_buf;
	if(pl_entry != NULL)
	{

		/* ASX tag: <ASX
		      Version : 3 */
		if ((str_ptr = strstr(str_ptr, "<ASX")) != NULL)
		{
			if ((str_ptr = strchr(str_ptr, '"')) != NULL)
			{
				if(atoi(str_ptr+1) > 3)
						RTSP_DEBUG_TRACE(("\nRtspASXPlaylistFileParser Warning: ASX Version higher!!!\n"));
					}
				}
			else
				{
					RTSP_DEBUG_ERROR(("\nRtspASXPlaylistFileParser Error!!!\n"));
					return RTSP_ERR_ASX_FILE_INVALID;
				}

			while (str_ptr)
				{
				/* find end of string */
					if ((end_str_ptr = strchr(str_ptr, '\n')) != NULL)
						{
							*end_str_ptr = '\0';
						}

					switch (get_str_type(str_ptr, ret_str, &prior))
						{

							case NO_ASX_STR:
							RTSP_DEBUG_TRACE(("\nRtspASXPlaylistFileParser NO_ASX_STR\n"));
							break;

							case ENTRY_ASX_STR:
							if(serv_list == _TRUE)
								{
									if(entry_found)
										{
											return RTSP_ERR_ASX_FILE_INVALID;
										}
									/* Entry seek enabled, YES by default */
									if (!strcmp(ret_str, "NO"))
										{
											pl_entry->seek = _FALSE;
										}
									else
										{
											pl_entry->seek = _TRUE;
											entry_found = _TRUE;
											RTSP_DEBUG_TRACE(("\nRtspASXPlaylistFileParser ENTRY FOUND\n"));
										}
								}
							else
								{
									return RTSP_ERR_ASX_FILE_INVALID;
									RTSP_DEBUG_ERROR(("\nRtspASXPlaylistFileParser Error!!!\n"));
								}
							break;

							case END_ENTRY_ASX_STR:
							RTSP_DEBUG_TRACE(("\nRtspASXPlaylistFileParser END of ENTRY\n"));
							entry_count++;
							entry_found = _FALSE;
							if(*entry_no == entry_count)
								{
									pl_entry->no_entries = serv_entry;
									RTSP_DEBUG_TRACE(("\nRtspASXPlaylistFileParser Requested_Entry_no = %d, Total_entries = %d\n\n",entry_count, serv_entry));
									return RTSP_ERR_OK;
								}
							break;

							case BAD_ASX_STR:
							RTSP_DEBUG_ERROR(("\nRtspASXPlaylistFileParser BAD_ASX_STR"));
							return RTSP_ERR_ASX_FILE_INVALID;

							case SERVER_LIST_STR:
							serv_list = _TRUE;
							RTSP_DEBUG_TRACE(("\nRtspASXPlaylistFileParser  SERVER List Found\n"));
							break;

							case URL_ASX_STR:
							if((entry_found == _TRUE) && (*entry_no == (entry_count + 1)))
								{
									strcpy(pl_entry->url[serv_entry],ret_str);
									pl_entry->priority[serv_entry] = prior;
									serv_entry++;
									RTSP_DEBUG_TRACE(("\nRtspASXPlaylistFileParser URL %d added to Playlist\n", serv_entry));
								}
							else
								{
									RTSP_DEBUG_TRACE(("\nRtspASXPlaylistFileParser URL not found! "));
								}
							break;

						} /* End of switch */
					if (end_str_ptr)
						{
							str_ptr = end_str_ptr + 1;
						}
					else
						{
							break;
						}
				} /* End of while */
		}
	else
		{
			return RTSP_ERR_ASX_FILE_INVALID;
			RTSP_DEBUG_ERROR(("\nRtspASXPlaylistFileParser RTSP_ERR_ASX_FILE_INVALID "));
		}
	RTSP_DEBUG_TRACE(("\n Exiting RtspASXPlaylistFileParser \n"));
    return status;
}



