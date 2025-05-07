/* Copyright (C) 2001-2010, 2016 Monotype Imaging Inc. All rights reserved. */

/* Confidential Information of Monotype Imaging Inc. */

/* fs_xml_parser.c */

#include "fs_xml_parser.h"
#include "fs_itype.h"

/* Private functions. */
FS_BOOLEAN      IsWhiteSpace    (FILECHAR value);
FS_BOOLEAN      IsQuote         (FILECHAR value);
FS_BOOLEAN      IsComment       (FS_BYTE* buffer);
FS_BOOLEAN      IsImplicitClose (FsXmlParser* xmlState, FS_BYTE* buffer);
FS_BOOLEAN      IsTag           (FsXmlParser* xmlState, FILECHAR* tagString, FS_LONG* userHandle, FS_LONG* internalHandle);
FsXmlParser*    InitFromPath    (_DS_ FILECHAR* filePathName);
FsXmlParser*    InitFromMemory  (_DS_ FS_BYTE* memoryBuffer, FS_LONG bufferSize);
FS_BYTE*        Find            (FsXmlParser* xmlState, FS_BYTE* buffer, FILECHAR* string);
FS_BYTE*        FindAttribute   (FsXmlParser* xmlState, FS_BYTE* buffer, FILECHAR* string);
static FS_BYTE*        EatWhiteSpace   (FsXmlParser* xmlState, FS_BYTE* buffer);
static FS_BYTE*        EatComment      (FsXmlParser* xmlState, FS_BYTE* buffer);
FS_BOOLEAN      Eof             (FsXmlParser* xmlState, FS_BYTE* pBuffer);
FS_BOOLEAN      IsStartTag      (FS_LONG);
void            CheckFormat     (FsXmlParser* xmlState, FS_LONG token);
FS_BOOLEAN      TagsMatch       (FS_LONG start, FS_LONG end);
FS_BOOLEAN      HasImplicitClose(FsXmlParser* xmlState, FS_BYTE* buffer);

FsXmlParser* FS_XML_InitParser(_DS_ FILECHAR* filePathName, FS_BYTE* memoryBuffer, FS_LONG bufferSize)
{
    FsXmlParser* xmlState = NULL;

    if (NULL == memoryBuffer)
    {
        xmlState = InitFromPath(_PS_ filePathName);
    }
    else
    {
        xmlState = InitFromMemory(_PS_ memoryBuffer, bufferSize);
    }

    return xmlState;
}

FsXmlParser* InitFromPath(_DS_ FILECHAR* filePathName)
{
    FsXmlParser* xmlState = (FsXmlParser*) FS_malloc(_PS_ sizeof(struct FsXmlParser));

    if (NULL != xmlState)
    {
        xmlState->m_NumTags = 0;
        xmlState->m_pFile   = NULL;

        xmlState->m_pFile    = SYS_FOPEN(filePathName, "rb");
        xmlState->m_FromFile    = true;
        xmlState->m_FormatError = false;

        if (NULL != xmlState->m_pFile)
        {
            int r,fileSize;
            /* Find the size of the file. */
            SYS_FSEEK(xmlState->m_pFile, 0L, SEEK_END);
            fileSize = SYS_FTELL(xmlState->m_pFile);

            /*  Reset to start. */
            SYS_FSEEK(xmlState->m_pFile, 0L, SEEK_SET);

            /*  Alloc mem for file. */
            xmlState->m_Buffer = (FS_BYTE*) FS_malloc(_PS_ fileSize);
            if (xmlState->m_Buffer == NULL)
            {
                SYS_FCLOSE(xmlState->m_pFile);
                FS_free(_PS_ xmlState);
                xmlState = NULL;
                return xmlState;
            }
            xmlState->m_EOF    = xmlState->m_Buffer + fileSize;

            /*  Read it in. */
            r = SYS_FREAD(xmlState->m_Buffer, fileSize, 1, xmlState->m_pFile);
            if (r != 1)
            {
                SYS_FCLOSE(xmlState->m_pFile);
                FS_free(_PS_ xmlState);
                xmlState = NULL;
                return xmlState;
            }
            xmlState->m_CurrentByte = xmlState->m_Buffer;

            SYS_FCLOSE(xmlState->m_pFile);

            /* Initialize the stack. */
            FS_Stack_Init(&(xmlState->m_TagStack));

        }
        else
        {
            FS_free(_PS_ xmlState);
            xmlState = NULL;
        }
    }

    return xmlState;
}

FsXmlParser* InitFromMemory(_DS_ FS_BYTE* memoryBuffer, FS_LONG bufferSize)
{
    FsXmlParser* xmlState = (FsXmlParser*) FS_malloc(_PS_ sizeof(struct FsXmlParser));

    if (NULL != xmlState)
    {
        xmlState->m_NumTags = 0;
        xmlState->m_pFile   = NULL;

        xmlState->m_FromFile = false;
        xmlState->m_FormatError = false;

        /*  Set our buffer. */
        xmlState->m_Buffer = memoryBuffer;
        xmlState->m_EOF    = xmlState->m_Buffer + bufferSize;

        xmlState->m_CurrentByte = xmlState->m_Buffer;

        /* Initialize the stack. */
        FS_Stack_Init(&(xmlState->m_TagStack));
    }

    return xmlState;
}

void FS_XML_ExitParser(_DS_ FsXmlParser* xmlState)
{
    if (NULL != xmlState)
    {
        if (xmlState->m_FromFile)
        {
            FS_free(_PS_ xmlState->m_Buffer);
        }
        FS_free(_PS_ xmlState);
    }
}

FS_BOOLEAN FS_XML_FormatError(FsXmlParser*  xmlState)
{
    return xmlState->m_FormatError;
}

FS_BOOLEAN  FS_XML_GetNextTag(FsXmlParser* xmlState, FS_LONG* tagHandle)
{
    FS_BOOLEAN tagFound    = false;
    FS_BOOLEAN moreTags    = true;
    FILECHAR* ptrTagString = NULL;
    FILECHAR tagString[FS_XML_MAX_TAG_LENGTH];
    FS_LONG  internalHandle;

    FS_BYTE* pCurrent;

    if (NULL != xmlState)
    {
        while (  moreTags                                         &&
                (false == tagFound)                               &&
                (false == Eof(xmlState, xmlState->m_CurrentByte)) &&
                (false == xmlState->m_FormatError)      )
        {
            /*  Find the opening brace. */
            pCurrent = Find(xmlState, xmlState->m_CurrentByte, "<");

            /*  Check that we found one. */
            if (pCurrent != NULL)
            {
                /* Get rid of comments. */
                if (IsComment(pCurrent))
                {
                    pCurrent = EatComment(xmlState, pCurrent);
                    xmlState->m_CurrentByte = pCurrent;
                    continue;
                }

                /*  Move past the opening brace. */
                pCurrent++;

                pCurrent = EatWhiteSpace(xmlState, pCurrent);

                ptrTagString = tagString;

                /* Copy the tag to tagString. */ 
                while ( !Eof(xmlState, pCurrent)   &&
                        *pCurrent != '>'           &&
                        !IsImplicitClose(xmlState, pCurrent) &&
                        !IsWhiteSpace(*pCurrent)    )
                {
                    *ptrTagString++ = *pCurrent++;
                }

                *ptrTagString = 0; /* Null terminate the string. */

                /* Check our list of registered tags. */
                tagFound = IsTag(xmlState, tagString, tagHandle, &internalHandle);

                xmlState->m_CurrentByte = pCurrent;
                xmlState->m_CurrentTag  = pCurrent;

                if (tagFound)
                {
                    CheckFormat(xmlState, internalHandle);

                    if (*tagHandle == FS_XML_NO_USER_HANDLE)
                    {
                        tagFound = false;
                    }
                }

                if (xmlState->m_FormatError)
                {
                    tagFound = false;
                }
            }
            else 
            {
                moreTags = false;
            }
        }
    }
    return tagFound;
}

FS_BOOLEAN IsImplicitClose(FsXmlParser* xmlState, FS_BYTE* buffer)
{
    FS_BOOLEAN implicitClose = false;

    if ( (!Eof(xmlState, &buffer[0])) &&
         (!Eof(xmlState, &buffer[1])) &&
         (buffer[0] == '/')       &&
         (buffer[1] == '>') )
    {
        implicitClose = true;
    }
    return implicitClose;
}

FS_BOOLEAN TagsMatch(FS_LONG start, FS_LONG end)
{
    FS_BOOLEAN matches = false;

    if (start == (FS_LONG)(end & ~FS_END_TAG_BIT))
    {
        matches = true;
    }
    return matches;
}

void CheckFormat(FsXmlParser* xmlState, FS_LONG token)
{
    FS_LONG startHandle;

    /* Match start tags to end tags. */ 
    /* Start tags are pushed on the stack, then later popped off */
    /* and matched against the current end tag. This handles the nesting of tags.*/ 

    /* If we have a start tag and it's not implicitly closed, */
    /* as in: <Tag/>, then we push on stack. */
    if (IsStartTag(token))
    {
        if (false == HasImplicitClose(xmlState, xmlState->m_CurrentTag))
        {
            FS_Stack_Push(&(xmlState->m_TagStack), token);
        }
    }
    else /* We have an end tag, match with what's on the stack. */
    {
        startHandle = FS_Stack_Pop(&(xmlState->m_TagStack));

        if (false == TagsMatch(startHandle, token))
        {
            xmlState->m_FormatError = true;
        }
    }
}


FS_BOOLEAN IsComment(FS_BYTE* buffer)
{
    FS_BOOLEAN isComment = false;

    if ((buffer[0] == '<') &&
        (buffer[1] == '!') &&
        (buffer[2] == '-') &&
        (buffer[3] == '-') )
    {
        isComment = true;
    }

    return isComment;
}

FS_BOOLEAN IsTag(FsXmlParser* xmlState, FILECHAR* tagString, FS_LONG* userHandle, FS_LONG* internalHandle)
{
    int   currentIdx = 0;

    FS_BOOLEAN  tagFound = false;

    if (NULL != xmlState)
    {
        /*  Check for matches against registered tags.*/
        while ((tagFound == false) && (currentIdx < xmlState->m_NumTags))
        {
            if (0 == SYS_STRCMP(tagString, xmlState->m_TagRecords[currentIdx].m_TagName))
            {
                /*  Found it. Return enum of that tag. */
                *userHandle     = xmlState->m_TagRecords[currentIdx].m_UserHandle;
                *internalHandle = xmlState->m_TagRecords[currentIdx].m_InternalHandle;
                tagFound = true;
            }

            currentIdx++;
        }
    }

    return tagFound;
}

void FS_XML_StartTag(FsXmlParser* xmlState, FILECHAR* tagString, FS_LONG tagStartNum)
{
    FS_XML_StartEndTag(xmlState, tagString, tagStartNum, FS_XML_NO_USER_HANDLE);
}

void FS_XML_StartEndTag(FsXmlParser* xmlState, FILECHAR* tagString, FS_LONG tagStartNum, FS_LONG tagEndNum)
{
    if (NULL != xmlState)
    {
        if (xmlState->m_NumTags < FS_XML_MAX_TAGS)
        {
            SYS_STRNCPY(xmlState->m_TagRecords[xmlState->m_NumTags].m_TagName, tagString, FS_XML_MAX_TAG_LENGTH);
            xmlState->m_TagRecords[xmlState->m_NumTags].m_TagName[FS_XML_MAX_TAG_LENGTH-1] = '\0';
            xmlState->m_TagRecords[xmlState->m_NumTags].m_UserHandle     = tagStartNum;
            xmlState->m_TagRecords[xmlState->m_NumTags].m_InternalHandle = tagStartNum;
            xmlState->m_NumTags++;
        }

        /* If user didn't request an end tag, create an internal end tag for format validation. */
        if (tagEndNum == FS_XML_NO_USER_HANDLE)
        {
             if (xmlState->m_NumTags < FS_XML_MAX_TAGS)
             {
                SYS_STRNCPY(xmlState->m_TagRecords[xmlState->m_NumTags].m_TagName, "/", FS_XML_MAX_TAG_LENGTH);
                SYS_STRNCAT(xmlState->m_TagRecords[xmlState->m_NumTags].m_TagName, tagString, FS_XML_MAX_TAG_LENGTH - 1);
                xmlState->m_TagRecords[xmlState->m_NumTags].m_UserHandle      = FS_XML_NO_USER_HANDLE;
                xmlState->m_TagRecords[xmlState->m_NumTags].m_InternalHandle  = tagStartNum | FS_END_TAG_BIT;
                xmlState->m_NumTags++;
             }
        }
        else /* User requested end tag. */
        {
            if (xmlState->m_NumTags < FS_XML_MAX_TAGS)
            {
                SYS_STRNCPY(xmlState->m_TagRecords[xmlState->m_NumTags].m_TagName, "/", FS_XML_MAX_TAG_LENGTH);
                SYS_STRNCAT(xmlState->m_TagRecords[xmlState->m_NumTags].m_TagName, tagString, FS_XML_MAX_TAG_LENGTH - 1);
                xmlState->m_TagRecords[xmlState->m_NumTags].m_UserHandle      = tagEndNum;
                xmlState->m_TagRecords[xmlState->m_NumTags].m_InternalHandle  = tagStartNum | FS_END_TAG_BIT;
                xmlState->m_NumTags++;
            }
        }
    }
}

FS_BOOLEAN FS_XML_GetFloatAttribute(FsXmlParser* xmlState, FILECHAR* attribute, double* outValue)
{
    FILECHAR    buffer[FS_XML_BUFFER_SIZE];
    FS_BOOLEAN  success = false;
    
    if (NULL != xmlState)
    {
        success = FS_XML_GetStringAttribute(xmlState, attribute, buffer, FS_XML_BUFFER_SIZE);

        if (success)
        {
            *outValue = SYS_ATOF(buffer);
        }
    }
    return success;
}

FS_BOOLEAN FS_XML_GetIntAttribute(FsXmlParser* xmlState, FILECHAR* attribute, FS_LONG* outValue)
{
    FILECHAR    buffer[FS_XML_BUFFER_SIZE];
    FS_BOOLEAN  success = false;
    
    if (NULL != xmlState)
    {

        success = FS_XML_GetStringAttribute(xmlState, attribute, buffer, FS_XML_BUFFER_SIZE);

        if (success)
        {
            *outValue = (FS_LONG) SYS_STRTOL(buffer, 0, 10);
        }
    }
    return success;
}

FS_BOOLEAN  FS_XML_GetStringAttribute(FsXmlParser*  xmlState, FILECHAR* attribute, FILECHAR* outValue, FS_LONG maxStringLength)
{
    FS_BOOLEAN found = false;

    FILECHAR* pString;
    FS_LONG   count = 0;

    FS_BYTE* pAttribute;

    if (NULL != xmlState)
    {
        /* Find the attibute string. */
        pAttribute = FindAttribute(xmlState, xmlState->m_CurrentTag, attribute);

        if (NULL != pAttribute)
        {
            /* Now find the opening quote. */
            while (*pAttribute && !Eof(xmlState, pAttribute) && !IsQuote(*pAttribute))
            {
                pAttribute++;
            }

            if (NULL != pAttribute)
            {
                /* QuoteType is to allow for apostrophe in double quotes and vice-versa without escapes */
                /* i.e. "John's pen" is a valid attribute string as is 'John said "Hi"' . */
                FS_BYTE quoteType = *pAttribute;

                pAttribute++;
                
                pString = outValue;

                /* Copy to our string. */
                while (*pAttribute && !Eof(xmlState, pAttribute) && !(*pAttribute == quoteType) && count < (maxStringLength - 1))
                {
                    *pString++ = *pAttribute++;
                    count++;
                }
                *pString = 0;

                found = true;
            }
        }
    }
    return found;
}

FS_BOOLEAN FS_XML_GetContent(FsXmlParser* xmlState, FILECHAR* outValue, FS_LONG maxStringLength)
{
    FS_BOOLEAN done = false;
    FS_LONG    count = 0;

    FILECHAR* pOutBuffer;

    if (NULL != xmlState)
    {
        /* Start looking from start of tag. */
        FS_BYTE* pCurrent = xmlState->m_CurrentTag;

        /*  Find and move past tag's closing brace. */
        pCurrent = Find(xmlState, pCurrent, ">");

        if (NULL != pCurrent)
        {
            pCurrent++;

            pOutBuffer = outValue;

           /* Copy content to out. */
            while ((!Eof(xmlState, pCurrent))    &&
                   (*pCurrent != '<')            &&
                   (count < (maxStringLength - 1)))
            {
                *pOutBuffer++ = *pCurrent++;
                count++;
                done = true;
            }

            *pOutBuffer = 0;
        }

    }   
    return done;
}

FS_BOOLEAN IsWhiteSpace(FILECHAR value)
{
   FS_BOOLEAN isWhiteSpace = false;

   const FILECHAR   LINE_FEED = 10;
   const FILECHAR   CARRIAGE  = 13;
   const FILECHAR   SPACE     = 32;
   const FILECHAR   TAB       = 9;

   if ((value == LINE_FEED) ||
       (value == SPACE)     || 
       (value == TAB)       ||
       (value == CARRIAGE))
   {
      isWhiteSpace = true;
   }

   return isWhiteSpace;
}

FS_BOOLEAN IsQuote(FILECHAR value)
{
   FS_BOOLEAN isQuote = false;

   const FILECHAR   DOUBLE = '\"';
   const FILECHAR   SINGLE = '\'';

   if ((value == DOUBLE) ||
       (value == SINGLE)  )   
   {
      isQuote = true;
   }

   return isQuote;
}


static FS_BYTE* EatWhiteSpace(FsXmlParser* xmlState, FS_BYTE* buffer)
{
    FS_BYTE* pBuffer = buffer;

    while (!Eof(xmlState, pBuffer) && IsWhiteSpace(*pBuffer))
    {
        pBuffer++;
    }

    return pBuffer;
}

static FS_BYTE* EatComment(FsXmlParser* xmlState, FS_BYTE* buffer)
{
    FS_BYTE* pBuffer;

    pBuffer = Find(xmlState, buffer, "-->");

    if (pBuffer)
    {
        pBuffer += 3;
    }

    return pBuffer;
}


FS_BOOLEAN  Eof(FsXmlParser* xmlState, FS_BYTE* pBuffer)
{
    FS_BOOLEAN isEof = false;

    if (pBuffer >= xmlState->m_EOF)
    {
        isEof = true;
    }
    return isEof;
}

FS_BOOLEAN IsStartTag(FS_LONG tag)
{
    FS_BOOLEAN isStartTag = true;

    if (tag & FS_END_TAG_BIT)
    {
        isStartTag = false;
    }
    return isStartTag;
}

FS_BOOLEAN HasImplicitClose(FsXmlParser* xmlState, FS_BYTE* buffer)
{
    FS_BOOLEAN hasImplicitClose = false;
    FS_BYTE* pEndTag;

    pEndTag = Find(xmlState, buffer, ">");

    if (NULL != pEndTag)
    {
        if (*(pEndTag - 1) == '/')
        {
            hasImplicitClose = true;
        }
    }
    return hasImplicitClose;
}

FS_BYTE* Find(FsXmlParser* xmlState, FS_BYTE* buffer, FILECHAR* string)
{
    FS_BYTE* pBuffer = buffer;

    FS_BYTE*  pCurrentByte;
    FILECHAR* pString;

    if (string == NULL)
    {
        return pBuffer;
    }

    if (NULL != pBuffer)
    {
        /* For each byte of the buffer. */
        while (!Eof(xmlState, pBuffer))
        {
            pCurrentByte = pBuffer;
            pString      = string;

            /* While there the same: */
            while (!Eof(xmlState, pCurrentByte) && *pString && (*pCurrentByte == *pString) )
            {
                pCurrentByte++;
                pString++;
            }
            
            /* If we got to the end of string we found it. */
            if (*pString == '\0')
            {
                return pBuffer;
            }

            pBuffer++;
        }
    }

    return(NULL);
}

FS_BYTE* FindAttribute(FsXmlParser* xmlState, FS_BYTE* buffer, FILECHAR* string)
{
    FS_BYTE* pBuffer = buffer;

    FS_BYTE*  pCurrentByte;
    FILECHAR* pString;

    if (string == NULL) 
    {
        return pBuffer;
    }

    /* For each byte of the buffer. */
    while (!Eof(xmlState, pBuffer) && *pBuffer != '>')
    {
        pCurrentByte = pBuffer;
        pString      = string;

        /* While there the same: */
        while (!Eof(xmlState, pCurrentByte) && *pString && (*pCurrentByte == *pString) )
        {
            pCurrentByte++;
            pString++;
        }
        
        /* If we got to the end of string we found it. */
        /* Also check we haven't found a substring by checking trailing whitespace.*/
        if (*pString == '\0' && (IsWhiteSpace(*pCurrentByte) || *pCurrentByte == '='))
        {
            return pBuffer;
        }

        pBuffer++;
    }

    return(NULL);
}
