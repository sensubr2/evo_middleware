/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name             :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name                  :  shim_textdisplay.c
 *  Author                      :
 *  Originated                 :  20/July/2009
 *
 *  Description                :  Support for Front Panel Text Display Device (VFD/LCD)
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Sridhar Gaddam  $$Date:   July 20 2009 12:00:00  $
 *******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00893247 - Compilation Error seen in FP_TEXT_DISPLAY_CLEAR Ioctl call, when compiled in debug mode -v1.90
CQ=>ULive01109398 - SHIM needs to emulate 'down arrow' on VFD Text Display - v2.27
changing the debug statement for compilation issue -v2.35
CQ=>ULive02105851 - For FP_TEXT_DISPLAY_CONFIGURE ioctl address has to be passed - CI 478
CQ==>ULive02338555 - Fixing Front Panel Text Display Issue - CI 530
*/

#include "swconfig.h"
#include "shim_textdisplay.h"
#include "shim_debug.h"

#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
/******************************************************************************
 *  Variable declaration
 ********************************************************************************/
#define TEXT_DISPLAY_DEVICE_PATH "/dev/nds/fptextdisplay0"
#define CHARMAP_FILENAME "/NDS/config/charmap.cfg"
#define BUFFER_LEN 100

#define MAX_DEVICE_PATH_LENGTH 100
#define CHARACTER_MAP_INVALID 255

SHIM_USERIO_FPTEXTDISPLAY_DEVICE  gfpTextDisplay;

#ifdef SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD

/*using unused character (159 ) from the charset which will be mapped to project specific character in charmap.cfg */
#define VFD_DOWN_ARROW_DISPLAY "\x9f"

/*setting space to clear when state is off */
#define VFD_SPACE_DISPLAY "\x20"

bool f_activate_record_led = FALSE;       /* This global variable is used to remember the status of the record LED  */
HDI_STATUS SHIMDisplayFrontPanelText(bool state);
#endif /* SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD */
CHAR_MAP *AllocateAndAppendNewCharacterMapNode(void);
HDI_STATUS DisplayCharacterMapList(void);
HDI_STATUS FreeCharacterMapList(void);
HDI_STATUS SHIMCreateCharMapDatabase(FILE *fd,HDI_CHARSET hdiCharSet,int cdiCharMap, CHAR_MAP *pMap);
HDI_STATUS SHIMReadCharacterMapConfiguration(void);
HDI_STATUS SHIMOpenTextDisplayDevice(void);
HDI_STATUS SHIMCloseTextDisplayDevice(void);

HDI_STATUS DisplayCharacterMapList(void);
CHAR_MAP *AllocateAndAppendNewCharacterMapNode(void);
HDI_STATUS FreeCharacterMapList(void);
HDI_STATUS SHIMReadCharacterMapConfiguration(void);
HDI_STATUS SHIMOpenTextDisplayDevice(void);
HDI_STATUS SHIMCloseTextDisplayDevice(void);

static char *skipSpaces(char *str);
static int getNodeValue(char *str,const char *token,long *value);

/******************************************************************************
  * Function:      DisplayCharacterMapList()
  * Inputs:         None
  * Ouputs:        None
  * Returns:       HDI status code
  * Description:  This API will free the character map configuration
  ******************************************************************************/
HDI_STATUS DisplayCharacterMapList(void)
{
      CHAR_MAP *pTempNode;
      int i;
      USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");
      /* Validate if the character map was ever created */
      if (gfpTextDisplay.pCharMapHead == NULL)
      {
           USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_DEBUG_HIGH,"Configuration is empty.");
           return OK;
      }

      pTempNode = gfpTextDisplay.pCharMapHead;
      /* Free the complete list of nodes */
      while (pTempNode)
      {
          for (i=0;i<40;i++)
             printf("HDICharSet = 0x%x, cdiCharMap = %d, map[%d] = %d ",pTempNode->map.hdiCharSet,pTempNode->map.cdiDeviceCharMap,i,pTempNode->map.valueInmap[i]);
          pTempNode = pTempNode->next;
      }
      USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"returning ok ");
      return OK;
}

/******************************************************************************
 * Function:      AllocateAndAppendNewCharacterMapNode()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       CHAR_MAP node on success, NULL on failure
 * Description:  This API will allocate a new node and append it to the list.
 ******************************************************************************/
CHAR_MAP *AllocateAndAppendNewCharacterMapNode(void)
{
    CHAR_MAP *pNewNode,*pTempNode;
    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");
    /* Allocate a new node */
    pNewNode = (CHAR_MAP *)malloc(sizeof(CHAR_MAP));
    if (!pNewNode)
    {
       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",sizeof(CHAR_MAP));
       return NULL;
    }

    pNewNode->next=NULL;
    /* Check if this is the first node in the list */
    if (gfpTextDisplay.pCharMapHead == NULL)
    {
        /* This is the first node, make it as the head */
        gfpTextDisplay.pCharMapHead = pNewNode;
    }
    else
    {
       /* Append the new node to the end of the list */
       pTempNode=gfpTextDisplay.pCharMapHead;
       while (pTempNode->next != NULL)
       {
          pTempNode=pTempNode->next;
       }
       pTempNode->next=pNewNode;
    }
    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"returning pnewnode");
    return pNewNode;
}

/******************************************************************************
 * Function:      FreeCharacterMapList()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  This API will free the character map configuration
 ******************************************************************************/
HDI_STATUS FreeCharacterMapList(void)
{
      CHAR_MAP *pTempNode;
      USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");
      if (gfpTextDisplay.pCharMapHead == NULL)
      {
           USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Configuration is empty. Nothing to free.");
           return OK;
      }

      while (gfpTextDisplay.pCharMapHead)
      {
            pTempNode = gfpTextDisplay.pCharMapHead;
            gfpTextDisplay.pCharMapHead = gfpTextDisplay.pCharMapHead->next;
            free(pTempNode);
      }

      gfpTextDisplay.pCharMapHead = NULL;
      USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"returning ok");
      return OK;
}

/******************************************************************************
 * Function:      skipSpaces()
 * Inputs:         string
 * Ouputs:        None
 * Returns:       string
 * Description:  This API will skip any spaces from the string and return the string pointer.
 ******************************************************************************/
static char *skipSpaces(char *str)
{
     USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");
     while ((*str!='\0') && (*str == ' ')) str++;
	 USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"Returning str=%c",*str);
     return str;
}

/******************************************************************************
 * Function:      getNodeValue()
 * Inputs:         string, token, value
 * Ouputs:        None
 * Returns:       TRUE/FALSE
 * Description:  This API will value of the token on success.
 ******************************************************************************/
static int getNodeValue(char *str,const char *token,long *value)
{
   char *pos;

   *value=0;
   USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");
   pos=strstr(str,token);
   if (!pos)
   {
       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Could not find the token in the string. ");
       return FALSE;
   }

   pos=(pos+strlen(token));
   pos=skipSpaces(pos);
   if (*pos++ != '=')
   {
      USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Invalid string. \"=\" not present ");
      return FALSE;
   }

   *value = atol(pos);
   USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"returning true");
   return TRUE;
}

/******************************************************************************
 * Function:      SHIMCreateCharMapDatabase()
 * Inputs:         fd, hdiCharSet, cdiCharMap, pMap
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  This API will read the config file and creates a database of std to mapped characters
 ******************************************************************************/
HDI_STATUS SHIMCreateCharMapDatabase(FILE *fd,HDI_CHARSET hdiCharSet,int cdiCharMap, CHAR_MAP *pMap)
{
    char buf[BUFFER_LEN]="";
    int stdChar,mappedChar;
    int curIndex=0;
    long blankChar=0;
    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");
    if (fgets(buf,BUFFER_LEN,fd))
    {
       if (getNodeValue(buf,"[BLANK_CHARACTER]",&blankChar)== FALSE)
       {
          USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Configuration for HDI_CHARSET %d is not proper. BLANK_CHARACTER is missing. ",hdiCharSet);
          return NOT_OK;
       }
    }

    if (blankChar < 0 || blankChar > 255)
    {
       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"The value of Blank character is invalid (%d)",blankChar);
       return NOT_OK;
    }

    pMap->map.blankCharacter = blankChar;
    pMap->map.hdiCharSet = hdiCharSet;
    pMap->map.cdiDeviceCharMap = cdiCharMap;

    while (fgets(buf,BUFFER_LEN,fd) && (curIndex <256))
    {
       if ((buf[0]=='['))  break;
       if ((buf[0]=='('))
       {
           stdChar=-1;
           mappedChar = -1;
           sscanf(buf,"(%d = %d)",&stdChar,&mappedChar);
           if ((stdChar == -1) || (mappedChar == -1))
           {
              USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Character mapping for hdiCharSet %d is not proper in the config file",hdiCharSet);
              USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Value = [%d] = [%d] ",stdChar,mappedChar);
              return NOT_OK;
           }

           if ((mappedChar < 0 || mappedChar > 255))
           {
              USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"mappedCharacter (%d) is not a valid character (greater than 255)",mappedChar);
              return NOT_OK;
           }

           if (curIndex != stdChar)
           {
               USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"The mapping of standard characters to non-standard characters should be sequential.");
              USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Mapping for the character %d is missing.",curIndex);
              return NOT_OK;
           }

           curIndex++;
           pMap->map.valueInmap[stdChar]=mappedChar;
       }
    }
	USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"returning ok");
    return OK;
}

/******************************************************************************
 * Function:      SHIMReadCharacterMapConfiguration()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  This API will read the character map configuration file and constructs a map of
 *                    standard characters to their corresponding device specific maps.
 ******************************************************************************/
HDI_STATUS SHIMReadCharacterMapConfiguration(void)
{
   char buf[BUFFER_LEN]="";
   HDI_STATUS retval;
   FILE *fd;
   long cdiCharMap;
   HDI_CHARSET hdiCharSet;
   CHAR_MAP *pCharMapNode=NULL;

   USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"Opening the device %s.",TEXT_DISPLAY_DEVICE_PATH);
   fd = fopen(CHARMAP_FILENAME,"r");
   if (!fd)
   {
      USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Opening the %s file failed ",CHARMAP_FILENAME);
      return NOT_OK;
   }

   USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_DEBUG_HIGH,"Opening the file %s is successful.",CHARMAP_FILENAME);

   while (fgets(buf,BUFFER_LEN,fd))
   {
        /* Discard the string if its a comment */
        if (buf[0]=='#')
        {
           continue;
        }

        /* Currently for KBW project we are using only CHARSET_ISO_8859_15 character set.
        Hence parsing only that character set. In future if we need to support other character sets,
        then we can extend the code below accordingly */
        if (getNodeValue(buf,"[CHARSET_ISO_8859_15]",&cdiCharMap))
        {

             pCharMapNode=AllocateAndAppendNewCharacterMapNode();
             if (pCharMapNode == NULL)
             {
                 USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Failed to allocate new node.");
                 return NOT_OK;
             }

             hdiCharSet = CHARSET_ISO_8859_15;

             /* Read the configuration from the file and map std chars to the device specific chars*/
             retval = SHIMCreateCharMapDatabase(fd,hdiCharSet,cdiCharMap,pCharMapNode);
             if (retval != OK)
             {
                  return NOT_OK;
             }
        }
   }

   /* Close the descriptor */
   fclose(fd);
   USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"returning ok");
   return OK;
}

/******************************************************************************
 * Function:      SHIMReturnSupportedCharacterSets()
 * Inputs:         supportedCharSets
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Return the character sets mapped using the configuration file.
 ******************************************************************************/
HDI_STATUS SHIMReturnSupportedCharacterSets(ULONG *supportedCharSets)
{
     CHAR_MAP *pTempNode;
     USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");
      if (gfpTextDisplay.pCharMapHead == NULL)
      {
           *supportedCharSets = 0;
           return OK;
      }

      pTempNode = gfpTextDisplay.pCharMapHead;

      *supportedCharSets = 0;
      while (pTempNode)
      {
            *supportedCharSets |= pTempNode->map.hdiCharSet;
            pTempNode = pTempNode->next;
      }

      USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_DEBUG_HIGH,"Supported character sets = 0x%x",*supportedCharSets);
	  USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"returning ok");
      return OK;
}

/******************************************************************************
 * Function:      SHIMOpenTextDisplayDevice()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Open the Text Display device and retrieves the capabilities.
 ******************************************************************************/
HDI_STATUS SHIMOpenTextDisplayDevice(void)
{
	HDI_STATUS result = OK;
       uint32_t versions;
       FPTextDisplayCapsEx  textDisplayCapsEx;
       int rval,i,j;
       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");

       do
       {
            /* Initially set the state of the device to closed */
            gfpTextDisplay.state = FP_TEXTDISPLAY_CLOSED;
            gfpTextDisplay.configuredCharacterMap = CHARACTER_MAP_INVALID;
            gfpTextDisplay.bIsDisabled = TRUE;
            gfpTextDisplay.pCharMapHead = NULL;
            gfpTextDisplay.rows = NULL;

            /* Read the character map configuration file and construct the database */
            result = SHIMReadCharacterMapConfiguration();
            if (result == NOT_OK)
            {
                  USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Error in the VFD configuration file. ");
                  result = NOT_OK;
                  break;
            }

            /* Open the front panel text display device */
            gfpTextDisplay.fd = USERIO_TEXT_DISPLAY_OPEN(TEXT_DISPLAY_DEVICE_PATH,O_RDWR);
            if (gfpTextDisplay.fd == -1)
            {
                USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Failed to open %s. errno = %d ",TEXT_DISPLAY_DEVICE_PATH,errno);
                result = NOT_OK;
                break;
            }

            /* Change the device state to opened */
            gfpTextDisplay.state = FP_TEXTDISPLAY_OPENED;
            gfpTextDisplay.bIsDisabled = FALSE;

            /* Get the supported version from the device */
           rval = USERIO_TEXT_DISP_IOCTL(gfpTextDisplay.fd,FP_TEXT_DISPLAY_GET_CAPS_EX_VERSIONS,&versions);
            if (rval == -1)
            {
               USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_GET_CAPS_EX_VERSIONS returned error. errno = %d ",errno);
                result = NOT_OK;
                break;
            }

         /*    Validate if the required version is supported            */
            if (FP_TEXT_DISPLAY_CAP_V0 != versions)
            {
               USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_GET_CAPS_EX_VERSIONS returned error. errno = %d",errno);
               result = NOT_OK;
            }

            textDisplayCapsEx.version = FP_TEXT_DISPLAY_CAP_V0;
            textDisplayCapsEx.capabilitySize = sizeof(FPTextDisplayCapsV0);
            textDisplayCapsEx.capability = (void *)&(gfpTextDisplay.caps);

            /* Get the device capabilities */
            rval = USERIO_TEXT_DISP_IOCTL(gfpTextDisplay.fd,FP_TEXT_DISPLAY_GET_CAPS_EX,&textDisplayCapsEx);
            if (rval == -1)
            {
                USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_GET_CAPS_EX returned error. errno = %d ",errno);
                result = NOT_OK;
                break;
            }

            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_DEBUG_HIGH,"FPTextDisplayCapabilities: features = 0x%x, numRowsOfUnits = %d, numUnitsInRow = %d, numCharacterMaps = %d",
                gfpTextDisplay.caps.features,gfpTextDisplay.caps.numRowsOfUnits,gfpTextDisplay.caps.numUnitsInRow,gfpTextDisplay.caps.numCharacterMaps);

            /* Allocate memory to store the present contents displayed on the vfd */
            gfpTextDisplay.rows = malloc(gfpTextDisplay.caps.numRowsOfUnits*sizeof(FPTextDisplayRow));
            if (gfpTextDisplay.rows == NULL)
            {
                USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Failed to allocate memory to hold the row contents. errno = %d ",errno);
                result = NOT_OK;
                break;
            }

            /* Allocate memory for the individual units in a row */
            for (i=0;i<gfpTextDisplay.caps.numRowsOfUnits;i++)
            {
                /* We can remove the +1 below */
                (gfpTextDisplay.rows+i)->rowIndex = i;
                (gfpTextDisplay.rows+i)->text= malloc(gfpTextDisplay.caps.numUnitsInRow+1);
                if ((gfpTextDisplay.rows+i)->text == NULL)
                {
                    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Failed to allocate memory to hold the row contents. errno = %d ",errno);
                    result = NOT_OK;
                    break;
                }
            }

            /* If there is any error in the above for loop, this condition would be valid */
            if (result == NOT_OK) break;

            /* Initialize the contents of the row with zeros. This can be changed to memset later on */
            for (i=0;i<gfpTextDisplay.caps.numRowsOfUnits; i++)
            {
                 for (j=0;j<gfpTextDisplay.caps.numUnitsInRow;j++)
                 {
                     (gfpTextDisplay.rows+i)->text[j] = gfpTextDisplay.pCharMapHead->map.blankCharacter;
                 }
            }

        }while (0);

       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"Exit. Returning %s.",(result == OK)?"SUCCESS":"FAILURE");
       return result;
}

/******************************************************************************
 * Function:      SHIMCloseTextDisplayDevice()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Closes the Text Display device.
 ******************************************************************************/
HDI_STATUS SHIMCloseTextDisplayDevice(void)
{
       HDI_STATUS result = OK;
       int rval,i;

       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");

       /* Close the device */
       rval = USERIO_TEXT_CLOSE(gfpTextDisplay.fd);
       if (rval == -1)
       {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Closing the front panel text display device returned error. errno = %d \r\n",errno);                              return NOT_OK;
       }

       /* Change the state of fp text display device to closed */
       gfpTextDisplay.state = FP_TEXTDISPLAY_CLOSED;

       /* Free the character map list */
       FreeCharacterMapList();

       /* Free the memory allocated to store the text displayed on the VFD */
       for (i=0;i<gfpTextDisplay.caps.numRowsOfUnits;i++)
       {
            free((gfpTextDisplay.rows+i)->text);
       }

       free(gfpTextDisplay.rows);

       gfpTextDisplay.rows = NULL;

       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"Exit. Returning %s.",(result == OK)?"SUCCESS":"FAILURE");
       return result;
}

/******************************************************************************
 * Function:      SHIMControlTextDisplayDevice()
 * Inputs:         bDisable
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Enable/Disable the front panel text display device.
 ******************************************************************************/
HDI_STATUS SHIMControlTextDisplayDevice(BOOLEAN bDisable)
{
      HDI_STATUS result = OK;
      int rval, control;

      USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"Entry. Called with state as %s",(bDisable == TRUE)?"Disable":"Enable");

       /* Disable the front panel text display device */
       if (gfpTextDisplay.bIsDisabled ==  bDisable)
       {
           USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"Device is already in the %s state hence returning.",(bDisable == TRUE)?"Disabled":"Enabled");
           return OK;
       }

       if (bDisable == TRUE )
       {
            /* Disable the device */
            control = 0;
       }
       else
       {
            /* Enable the device */
            control = 1;
       }

       rval = USERIO_TEXT_DISP_IOCTL(gfpTextDisplay.fd,FP_TEXT_DISPLAY_CONTROL,control);
       if (rval == -1)
       {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_CONTROL returned error. errno = %d ",errno);
            result = NOT_OK;
       }
	   else
	   {
		   /* Store the state of the display */
		   gfpTextDisplay.bIsDisabled =  bDisable;
		   USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_DEBUG_HIGH,"FP_TEXTDISPLAY_CONTROL returned SUCCESS ");
	   }

       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"Exit. Returning %s.",(result == OK)?"SUCCESS":"FAILURE");
       return result;
}

/******************************************************************************
 * Function:      SHIMReturnCharacterMapOfHDICharset()
 * Inputs:
 * Ouputs:
 * Returns:       HDI status code
 * Description:
 ******************************************************************************/
HDI_STATUS SHIMReturnCharacterMapOfHDICharset(HDI_CHARSET charset,MAPPING **map)
{
    CHAR_MAP *pCharMap;

    pCharMap = gfpTextDisplay.pCharMapHead;
   USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");
    /* Search the character map list to check if there is any mapping for the hdicharset */
    while (pCharMap)
    {
         if (pCharMap->map.hdiCharSet == charset)
         {
               *map = &(pCharMap->map);
                USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"RETURNING OK");
               return OK;
         }
         pCharMap=pCharMap->next;
     }

     /* If mapping for the HDI Charset is not found, return NOT_OK */
     *map = NULL;
    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"RETURNING NOT OK");
     return NOT_OK;
}

/******************************************************************************
 * Function:      SHIMMapStdCharsToDeviceSupportedChars()
 * Inputs:         fp_text_p, map
 * Ouputs:        gfpTextDisplay.row
 * Returns:       HDI status code
 * Description:  This API maps standard characters to non-standard characters
 ******************************************************************************/
HDI_STATUS SHIMMapStdCharsToDeviceSupportedChars(FP_TEXT *fp_text_p, MAPPING *map)
{
   int i,j;
   UBYTE c,rowIndex;
   USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"");
   rowIndex = fp_text_p->row;
   for (i=fp_text_p->offset,j=0;i<(fp_text_p->offset+fp_text_p->length);i++,j++)
   {
       c = fp_text_p->text_p[j];
       (gfpTextDisplay.rows+rowIndex)->text[i] = map->valueInmap[c];
   }
USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"Returning ok");
   return OK;
}
#endif

/******************************************************************************
 * Function:      HDIDisplayFrontPanelText()
 * Inputs:         device_no, fp_text_p
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  This API enables CORE to display some text on the front panel text display (VFD/LCD).
 ******************************************************************************/
HDI_STATUS HDIDisplayFrontPanelText (DEVICE_NO  device_no, FP_TEXT *fp_text_p)
{
#ifndef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
        USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Front panel text display device (VFD/LCD) is not supported.");
        return FEATURE_NOT_SUPPORTED;
#else

	HDI_STATUS result=OK;
       MAPPING *pMap;
       FPTextDisplayRows fprows;
       int rval;

       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERFACE_ENTRY,"Entry. device_no = %d",device_no);

       if (fp_text_p == NULL)
       {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Null value passed as argument");
            return PARAMETER_ERROR;
       }

       /* If the device number passed is greater than the number of devices supported return PARAMETER_ERROR */
       if (device_no > MAX_FP_TEXTDISPLAY_PANELS)
       {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"device number passed is invalid. device_no = %d, max_devices = %d",device_no,MAX_FP_TEXTDISPLAY_PANELS);
            return PARAMETER_ERROR;
       }

       /* If the row index passed is greater than the number of rows in the VFD device then return PARAMETER_ERROR */
       if (fp_text_p->row > gfpTextDisplay.caps.numRowsOfUnits)
       {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Row index passed (%d) is greater than number_of_rows = %d",fp_text_p->row,gfpTextDisplay.caps.numRowsOfUnits);
            return PARAMETER_ERROR;
       }

       /* If the text offset passed is greater than the number of units in a row then return PARAMETER_ERROR */
       if (fp_text_p->offset > gfpTextDisplay.caps.numUnitsInRow)
       {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Offset passed (%d) is greater than number_of_units_in_row = %d",fp_text_p->offset,gfpTextDisplay.caps.numUnitsInRow);
            return PARAMETER_ERROR;
       }

       /* If the text offset+length passed is greater than the number of units in a row then return PARAMETER_ERROR */
       if ((fp_text_p->offset + fp_text_p->length) > gfpTextDisplay.caps.numUnitsInRow)
       {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Sum of Offset + length passed (%d) is greater than number_of_units_in_row = %d",(fp_text_p->offset + fp_text_p->length),gfpTextDisplay.caps.numUnitsInRow);
            return PARAMETER_ERROR;
       }

      /* Get the character map associated to the standard character set */
      result = SHIMReturnCharacterMapOfHDICharset(fp_text_p->charset,&pMap);
      if (result == NOT_OK)
      {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_DEBUG_HIGH,"There is no mapping for the HDICharset %d.",fp_text_p->charset);
            return HARDWARE_RESTRICTION;
      }

       /* Check if the configured character map is same or different to the existing one */
       if (gfpTextDisplay.state != FP_TEXTDISPLAY_CONFIGURED)
       {
            gfpTextDisplay.state = FP_TEXTDISPLAY_CONFIGURED;
            gfpTextDisplay.configuredCharacterMap = pMap->cdiDeviceCharMap;
			
            #ifdef SHIM_WORKAROUND_VFD_CONFIGURE
            rval = USERIO_TEXT_DISP_IOCTL(gfpTextDisplay.fd,FP_TEXT_DISPLAY_CONFIGURE,pMap->cdiDeviceCharMap);
            if (rval == -1)
            {
                USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_CONFIGURE returned error. errno = %d ",errno);
                return NOT_OK;
            }
            #else           
            rval = USERIO_TEXT_DISP_IOCTL(gfpTextDisplay.fd,FP_TEXT_DISPLAY_CONFIGURE,&(pMap->cdiDeviceCharMap));
            if (rval == -1)
            {
                USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_CONFIGURE returned error. errno = %d ",errno);
                return NOT_OK;
            }
            #endif 
       }
       else if (gfpTextDisplay.state == FP_TEXTDISPLAY_CONFIGURED)
       {
           /* If previously configured character map is different to the new character map,
           we need to close the device, reopen then configure the device */
           if (gfpTextDisplay.configuredCharacterMap != pMap->cdiDeviceCharMap)
           {
               /* Close and reopen the device */
               rval = USERIO_TEXT_CLOSE(gfpTextDisplay.fd);
               if (rval == -1)
               {
                    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Closing the front panel text display device returned error. errno = %d \r\n",errno);
                    return NOT_OK;
               }

                gfpTextDisplay.state = FP_TEXTDISPLAY_CLOSED;

                gfpTextDisplay.fd = open(TEXT_DISPLAY_DEVICE_PATH,O_RDWR);
                if (gfpTextDisplay.fd == -1)
                {
                    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Failed to open %s. errno = %d ",TEXT_DISPLAY_DEVICE_PATH,errno);
                    return NOT_OK;
                }

                gfpTextDisplay.state = FP_TEXTDISPLAY_OPENED;

                #ifdef SHIM_WORKAROUND_VFD_CONFIGURE
                rval = USERIO_TEXT_DISP_IOCTL(gfpTextDisplay.fd,FP_TEXT_DISPLAY_CONFIGURE,pMap->cdiDeviceCharMap);
                if (rval == -1)
                {
                       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_CONFIGURE returned error. errno = %d ",errno);
                       return NOT_OK;
                }
                #else           
                rval = USERIO_TEXT_DISP_IOCTL(gfpTextDisplay.fd,FP_TEXT_DISPLAY_CONFIGURE,&(pMap->cdiDeviceCharMap));
                if (rval == -1)
                {
                       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_CONFIGURE returned error. errno = %d ",errno);
                       return NOT_OK;
                }
                #endif 

                gfpTextDisplay.state = FP_TEXTDISPLAY_CONFIGURED;
                gfpTextDisplay.configuredCharacterMap = pMap->cdiDeviceCharMap;
           }
       }

      SHIMMapStdCharsToDeviceSupportedChars(fp_text_p,pMap);

      fprows.numRows = 1;
      fprows.rows = (gfpTextDisplay.rows+fp_text_p->row);

      rval = USERIO_TEXT_DISP_IOCTL(gfpTextDisplay.fd,FP_TEXT_DISPLAY_SET_ROWS,&fprows);
      if (rval == -1)
      {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_SET_ROWS returned error. errno = %d ",errno);
            return NOT_OK;
      }

       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERFACE_EXIT,"Exit. Returning %s.",(result == OK)?"SUCCESS":"FAILURE");
       return result;

#endif /* SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT */
}

/******************************************************************************
 * Function:      HDIClearFrontPanelText()
 * Inputs:         device_no
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  This API enables CORE to clear the entire display on the front panel VFD/LCD device.
 ******************************************************************************/
HDI_STATUS HDIClearFrontPanelText (DEVICE_NO device_no)
{
#ifndef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
        USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"Front panel text display device (VFD/LCD) is not supported.");
        return FEATURE_NOT_SUPPORTED;
#else
	HDI_STATUS result = OK;
       int rval,i,j;

       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERFACE_ENTRY," device_no = %d",device_no);

       /* If the device number passed is greater than the number of devices supported return PARAMETER_ERROR */
       if (device_no > MAX_FP_TEXTDISPLAY_PANELS)
       {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"device number passed is invalid. device_no = %d, max_devices = %d",device_no,MAX_FP_TEXTDISPLAY_PANELS);
            return PARAMETER_ERROR;
       }

       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_DEBUG_HIGH,"Clearing the entire text on the VFD device (%d)",device_no);

       /* Clear the text on the Front Panel VFD */
       rval = USERIO_TEXT_DISP_IOCTL(gfpTextDisplay.fd,FP_TEXT_DISPLAY_CLEAR, NULL);
       if (rval == -1)
       {
            USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_ERROR,"FP_TEXTDISPLAY_CLEAR returned error. errno = %d ",errno);
            result = NOT_OK;
       }

       /* Initialize the contents of the row with zeros. This can be changed to memset later on */
       for (i=0;i<gfpTextDisplay.caps.numRowsOfUnits; i++)
       {
             for (j=0;j<gfpTextDisplay.caps.numUnitsInRow;j++)
             {
                 (gfpTextDisplay.rows+i)->text[j] = gfpTextDisplay.pCharMapHead->map.blankCharacter;
             }
       }

#ifdef SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD
	   if(f_activate_record_led == TRUE)
	   {
		   result = SHIMDisplayFrontPanelText(f_activate_record_led);
		   if (result != OK)
		   {
			   USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY, SHIM_LOG_ERROR,"SHIMDisplayFrontPanelText failed while setting the state :%d",result);

		   }
	   }
#endif /* SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD */
       USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERFACE_EXIT,"Exit. Returning %s.",(result == OK)?"SUCCESS":"FAILURE");
       return result;
#endif /* SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT */
}

#ifdef SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD
/******************************************************************************
 * Function:      SHIMDisplayFrontPanelText()
 * Inputs:         state
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  This is a SHIM internal API used to map Record LED to a particular text to display.
 ******************************************************************************/
HDI_STATUS SHIMDisplayFrontPanelText(bool state)
        {
			HDI_STATUS result=OK;
			FP_TEXT fptext_info;

			USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_ENTRY,"Record LED State =  %d",state);

			fptext_info.charset = CHARSET_ISO_8859_15; /* current char set which is being used in middleware*/
			fptext_info.row = 0;
			fptext_info.offset = SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD; /* SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD = 4 */
			fptext_info.length =1;

            if(state == TRUE)
            {

                fptext_info.text_p = VFD_DOWN_ARROW_DISPLAY; /*using unused character (159 ) from the charset which will be mapped to project specific character in charmap.cfg */

                result = HDIDisplayFrontPanelText(0,(FP_TEXT *)&fptext_info);
                if (result != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY, SHIM_LOG_ERROR,"HDIDisplayFrontPanelText failed while setting the state :%d",result);

                }
				else
				{
				    f_activate_record_led = TRUE;
                    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY, SHIM_LOG_DEBUG_HIGH,"HDIDisplayFrontPanelText returned success :%d",f_activate_record_led);
				}
             }
            else
            {

                fptext_info.text_p = VFD_SPACE_DISPLAY;  /*setting space to clear when state is off */

                result = HDIDisplayFrontPanelText(0,(FP_TEXT *)&fptext_info);
                if (result != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY, SHIM_LOG_ERROR,"HDIDisplayFrontPanelText failed while clearing the state :%d",result);
                }
				else
				{
				    f_activate_record_led = FALSE;
                    USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY, SHIM_LOG_DEBUG_HIGH,"HDIDisplayFrontPanelText returned success :%d",f_activate_record_led);
				}
            }
			USERIO_DBG(FEATURE_USERIO_TEXTDISPLAY,SHIM_LOG_INTERNAL_EXIT,"returning result = %d",result);

            return result;
        }

#endif /* SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD */



