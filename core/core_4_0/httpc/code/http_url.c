
#include <string.h>
#include "http_url.h"


#define HTTP_URL_SPACE_ENC_CHAR_LEN     (3)
#define HTTP_URL_SPACE_ENC_CHAR         "%20"
#define SPACE                           ' '

/****************************************************************************
*
*  Function Name:  HttpUrl_GetSchema
*  Description   :    return http:// or https:// depending upon the flags passed.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
const char *HttpUrl_GetSchema(BOOLEAN isSecure,BOOLEAN useProxy)
{
    if (FALSE==useProxy) return "";

    if (FALSE==isSecure) return "http://";

    return "https://";
}

/****************************************************************************
*
*  Function Name:  HttpUrl_EstimateLength
*  Description   :    for each space length will be increassed by 2 bytes as it will be replaced with "%20"
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
ULONG HttpUrl_EstimateLength(const char *src_url)
{
    ULONG len = 0;
    for(; '\0' != *src_url; ++src_url,++len)
    {
        if(' ' == *src_url)
        {
            len += 2; /* Two extra characters is %20 */
        }
    }
    return len;
}

/* TODO: Protection against buffer overflow?? */
/****************************************************************************
*
*  Function Name:  HttpUrl_EncodeSpaces
*  Description   :    Replace the space in the URL with "%20" .
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HttpUrl_EncodeSpaces(char *dest_url,const char *src_url)
{
    while('\0' != *src_url)
    {
        /*Replace the space with "%20"*/
        if (SPACE == *src_url)
        {
            strncpy((char *)dest_url, HTTP_URL_SPACE_ENC_CHAR,
                    HTTP_URL_SPACE_ENC_CHAR_LEN);
            dest_url += HTTP_URL_SPACE_ENC_CHAR_LEN;
        }
        else
        {
            *dest_url++ = *src_url;
        }
        src_url++;
    }
    *dest_url = '\0';
}

/****************************************************************************
*
*  Function Name:  HttpUrl_SetUri
*  Description   :    copy the passed uri into HTTP_URL struct after converting space with "%20"
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HttpUrl_SetUri(HTTP_URL *self,const char *schema,const char *src_url, UBYTE useProxy)
{
    const char *temp_src = NULL;
    ULONG schema_length = strlen(schema);
    ULONG uri_length    = schema_length + HttpUrl_EstimateLength(src_url) + 1;
    self->uri = (char *)APIPseudoMalloc(uri_length);
    strcpy(self->uri, schema);

    /*lint -e605*/

    if(!useProxy)
        temp_src = strchr(src_url, '/');
    else
        temp_src = src_url;

    /*lint +e605*/
    if (temp_src != NULL)
    {
        HttpUrl_EncodeSpaces(self->uri+schema_length, temp_src);
    }
}

/****************************************************************************
*
*  Function Name:  HttpUrl_Init
*  Description   :    initializes the HTTP_URL struct, from the URL passed by client.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HttpUrl_Init(HTTP_URL *self,const char *src,BOOLEAN isSecure,UBYTE useProxy)
{
    memset(self,0x00,sizeof(HTTP_URL));
    src = NetLoc_InitFromUrl(&self->net_loc,src,isSecure);
    if('\0' == *src)
    {
        src = "/";
    }
    HttpUrl_SetUri(self, HttpUrl_GetSchema(isSecure,(BOOLEAN)useProxy), src, useProxy);
}

/****************************************************************************
*
*  Function Name:  HttpUrl_UnInit
*  Description   :    frees the memory occupied by  HTTP_URL
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HttpUrl_UnInit(HTTP_URL *self)
{
    if(self->uri != NULL)
        APIPseudoFree(self->uri);
}



