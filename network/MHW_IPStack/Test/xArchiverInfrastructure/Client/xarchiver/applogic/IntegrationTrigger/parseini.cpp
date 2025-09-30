/* parseini.c
   Created by Emmanuel on 6/18/01
*/

#include "stdafx.h"
#include "parseini.hpp"

static const int MAX_BUF = 1024;

static bool GetNextLine(char** ipointerInFileContent, char* buffer);
static bool GetNextLineInSection(char** ipointerInFileContent, char* buffer);
static void CreateSection(const char* i_section, char* section);
static void RemoveInitialAndFinal_ControlAndSpaceChar(char* i_buf);
static void RemoveInitialControlAndSpaceChar(unsigned char* i_buf);
static void RemoveFinalControlAndSpaceChar(unsigned char* i_buf);

bool GetProperty(const char* i_fileContent, const char* i_section, const char* i_key, char* value)
{
    char buffer[MAX_BUF];
    char section[MAX_BUF];
    char* pointerInFileContent = NULL;

    /* initialization of buffer
    memcpy(buffer, '\0', MAX_BUF); */

    /* creation of the section */
	CreateSection(i_section, section);

    pointerInFileContent = (char*)i_fileContent;

	while (GetNextLine(&pointerInFileContent, buffer))
	{
        if  (strcmp(section, buffer)==0)
		{
            /* found correct section */
			while (GetNextLineInSection(&pointerInFileContent, buffer))
			{
                /* find the delimiter */
                char* value = strchr(buffer, '=');

				if (value == NULL)
					continue;

                /* devide the strings so that buffer becomes the key */
				*value ='\0';
				value++;

				RemoveInitialAndFinal_ControlAndSpaceChar(buffer);
				RemoveInitialAndFinal_ControlAndSpaceChar(value);

                if (strcmp(buffer, i_key)==0)
				{
                    /* correct key found */
					//if (!value) {
					//	value = (char*)malloc(strlen(value)+1);
					//}
                    strcpy(value, value);
                    return TRUE;
				}
			}
            return FALSE;
		}
	}
    return FALSE;
}

/* return false if end of string */
bool GetNextLine(char** ipointerInFileContent, char* buffer)
{
    char* start;

    if (**ipointerInFileContent == '\0')
        return FALSE;

    start = *ipointerInFileContent;

    /* run to the end of line */
    while( **ipointerInFileContent != '\r' && **ipointerInFileContent != '\0')
    {
		(*ipointerInFileContent)++;
    }

    strncpy(buffer, start, *ipointerInFileContent - start);
	buffer[*ipointerInFileContent - start] = '\0';

    /* check if line is commented */
	if (buffer[0] == ';' || (buffer[0] == '/' && buffer[1] == '/'))
		buffer[0] = '\0';

    /* skip '\r\n' for the next loop*/
    if (**ipointerInFileContent == '\r')
        (*ipointerInFileContent) += 2;

    return TRUE;
}

/* return false if end of string or next line is a section */
bool GetNextLineInSection(char** ipointerInFileContent, char* buffer)
{
	if (!GetNextLine(ipointerInFileContent, buffer))
        return FALSE;

    /* check if another section found */
    if (buffer[0]=='[' && buffer[strlen(buffer) - 1]==']')
        return FALSE;

    return TRUE;
}

void CreateSection(const char* i_section, char* section)
{
    strcpy(section, "[");
    strcat(section, i_section);
    strcat(section,"]");
}

void RemoveInitialAndFinal_ControlAndSpaceChar(char* i_buf)
{
	RemoveInitialControlAndSpaceChar((unsigned char*)i_buf);
	RemoveFinalControlAndSpaceChar((unsigned char*)i_buf);
}
void RemoveInitialControlAndSpaceChar(unsigned char* i_buf)
{
    unsigned char tmp[100];
    unsigned int    i    = 0;

    /* skip white space more or less */
    while ((i_buf[i] <= 32) && (i++ < strlen((char*)i_buf)) )
        ;

    strcpy((char*)tmp, (char*)i_buf);
    strcpy((char*)i_buf, (char*)&tmp[i]);
}

void RemoveFinalControlAndSpaceChar(unsigned char* i_buf)
{
	int count;
    /* just rewind */
    for(count = strlen((char*)i_buf);(i_buf[count]<= 32); count--)
        ;
    i_buf[count+1]='\0';
}


