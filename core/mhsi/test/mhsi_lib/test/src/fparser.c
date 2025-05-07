#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "mcm_common.h"
#include "system_common.h"
#include "sfm_api.h"
#include "sfm_api_session.h"
#include "sfm_api_mpeg.h"
#include "mock_test.h"
#include "mock_test.h"

#define PARSER_TAG_READ_COMPLETED	1
#define PARSER_TAG_READ_FAIL		2
#define PARSER_TAG_CLOSED			3

#define PARSER_TAG_NOT_FOUND		0
#define PARSER_TAG_FOUND			1

#define MODULE_NAME					"NAME"
#define MODULE_MIME_TYPE			"MIME"
#define MODULE_ID					"ID"
#define MODULE_VERSION				"VERSION"
#define MODULE_SIZE					"SIZE"
#define MODULE_COMPRESSION_FLAG		"COMPRESSION"
#define MODULE_MANTISSA				"MODULE_MANTISSA"
#define MODULE_EXPONENT				"MODULE_EXPONENT"
#define SECTION_MANTISSA			"SECTION_MANTISSA"
#define SECTION_EXPONENT			"SECTION_EXPONENT"
#define FAST_UPDATE_FLAG			"FAST_UPDATE_FLAG"

#define PARSER_PRINTF(__X__)		printf __X__
#define PARSER_ERROR_PRINTF(__X__)	printf __X__

#if PARSER_DEBUG
#define PARSER_INFO_PRINTF(__X__)	printf __X__
#else
#define PARSER_INFO_PRINTF(__X__)	/* NOP */
#endif

#define PARSER_MODULEINFO_START		'{'
#define PARSER_MODULEINFO_END		'}'

/********************************************************************************************/

static unsigned char *pacFileName = "parser.c";

MHC_MOCK_NM_INFO	gNamedSubConInfo[ MOCK_MAX_NAMED_SUBCONTAINER ];

/********************************************************************************************/



/********************************************************************************************/

int FPARSER_ExtractApplicationContainerInfo( unsigned char *pFilePath, MHC_MOCK_NM_INFO *pstContInfo, int maxCon );

int FPARSER_FindTagStart( FILE *pFile );

int FPARSER_ReadTagAndValue( FILE *pFile, unsigned char *TagName, unsigned char *TagValue );

int	FPARSER_FillTagInfo( unsigned char *TagName, unsigned char *TagValue, MHC_MOCK_NM_INFO *NMscInfo );

void FPARSER_PrintNMInfo( void );

/********************************************************************************************/


int FPARSER_ExtractApplicationContainerInfo( unsigned char *pFilePath, MHC_MOCK_NM_INFO *pstContInfo, int maxCon )
{
	FILE *ptrFile;
	int	ReadNxtTag, ExitFlag = 0, tagCount = 0;
	unsigned char ch, TagName[40],TagValue[50];

	if(( NULL == pFilePath )||(NULL == pstContInfo) ||( 0 >= maxCon) )
	{
		PARSER_PRINTF(("%s %d>Inval Input",pacFileName,__LINE__));
		return (tagCount);
	}

	ptrFile = fopen ( pFilePath, "r" );

	if( NULL == ptrFile )
	{
		PARSER_PRINTF(("%s %d>Unable to open file %s",pacFileName,__LINE__,pFilePath));
		return (tagCount);
	}

	do
	{
		if( !FPARSER_FindTagStart( ptrFile ) )
		{
			PARSER_INFO_PRINTF(("%s %d>Tag Opened Failed",pacFileName,__LINE__));
			break;
		}

		ExitFlag = 1;
		ReadNxtTag = 1;

		while( ReadNxtTag )
		{
			ReadNxtTag = FPARSER_ReadTagAndValue( ptrFile, &TagName[0],&TagValue[0] );

			if( PARSER_TAG_READ_COMPLETED == ReadNxtTag )
			{
				FPARSER_FillTagInfo( &TagName[0], &TagValue[0], &pstContInfo[tagCount] );
				PARSER_INFO_PRINTF(("\n%s %s",&TagName[0],&TagValue[0]));
				continue;
			}

			if( PARSER_TAG_CLOSED == ReadNxtTag )
			{
				PARSER_INFO_PRINTF(("\n%s %d>Tag Closed",pacFileName,__LINE__));

				pstContInfo[ tagCount ].next = NULL;

				if( tagCount ) /* Linking the nodes */
				{
					pstContInfo[ tagCount-1] .next = &pstContInfo[ tagCount ];
				}

				tagCount++;
				break;
			}

			if( PARSER_TAG_READ_FAIL == ReadNxtTag )
			{
				PARSER_INFO_PRINTF(("\n%s %d>Tag Read Failed",pacFileName,__LINE__));
				ExitFlag = 0;
				break;
			}
		}

	}while( ExitFlag );

	fclose(ptrFile);

	return (tagCount);
}

int FPARSER_FindTagStart( FILE *pFile )
{
	int	isFound = 0;
	int ch;

	if( NULL == pFile )
	{
		PARSER_PRINTF(("%s %d>Null File Handle",pacFileName,__LINE__));
		return isFound;
	}

	while( EOF != ( ch = fgetc( pFile ) ) )
	{
		if( PARSER_MODULEINFO_START == ch )
		{
			isFound = 1;
			break;
		}
	}

	return (isFound);
}

int FPARSER_ReadTagAndValue( FILE *pFile, unsigned char *TagName, unsigned char *TagValue )
{
	int isFound = 0, tagLen = 0;
	int ch;

	if( NULL == pFile )
	{
		PARSER_ERROR_PRINTF(("%s %d>Null File Handle",pacFileName,__LINE__));
		return isFound;
	}

	ch = fgetc( pFile );

	/* Tag get closed. Need to find the next tag start. */
	if ( PARSER_MODULEINFO_END == ch )
	{
		return( PARSER_TAG_CLOSED );
	}

	/* Tag name end with '=' */
	while( ( EOF != ch )&& ( ch != '=' ) )
	{
		TagName[tagLen]=ch;
		tagLen++;
		ch = fgetc( pFile );
	}

	/* Input file is not in valid syntax */
	if ( ( !tagLen ) || ( EOF == ch ) )
	{
		return( PARSER_TAG_READ_FAIL );
	}

	TagName[tagLen] ='\0';

	tagLen = 0;

	ch = fgetc( pFile );

	/* Tag value end with '\n' */
	while( ( EOF != ch ) && (ch != '\n') )
	{
		TagValue[tagLen]=ch;
		tagLen++;
		ch = fgetc( pFile );
	}

	/* Input file is not in valid syntax */
	if ( ( !tagLen ) || ( EOF == ch ) )
	{
		return( PARSER_TAG_READ_FAIL );
	}

	TagValue[tagLen] ='\0';

	return ( PARSER_TAG_READ_COMPLETED );
}

int	FPARSER_FillTagInfo( unsigned char *TagName, unsigned char *TagValue, MHC_MOCK_NM_INFO *NMscInfo )
{
	int stat = PARSER_TAG_FOUND;

	do
	{
		if(( NULL == TagName ) || ( NULL == TagValue ) || ( NULL == NMscInfo ))
		{
			stat = PARSER_TAG_NOT_FOUND;
			break;
		}

		if ( !strcmp(MODULE_NAME,TagName) )
		{
			NMscInfo ->name = malloc(strlen(TagValue)+1);
			if(NULL!=NMscInfo ->name)
			{
				memset(NMscInfo ->name,'\0',strlen(TagValue)+1);
				strcpy(NMscInfo ->name,TagValue);
			}
		}
		else if ( !strcmp(MODULE_MIME_TYPE,TagName) )
		{
			NMscInfo ->mime_type = malloc(strlen(TagValue)+1);
			if(NULL!=NMscInfo ->mime_type)
			{
				memset(NMscInfo ->mime_type,'\0',strlen(TagValue)+1);
				strcpy(NMscInfo ->mime_type, TagValue );
			}
		}
		else if ( !strcmp(MODULE_ID,TagName) )
		{
			NMscInfo ->module_id = atoi(TagValue);
		}
		else if ( !strcmp(MODULE_VERSION,TagName) )
		{
			NMscInfo ->version	= atoi(TagValue);
		}
		else if ( !strcmp(MODULE_SIZE,TagName) )
		{
			NMscInfo ->module_size = atoi(TagValue);
		}
		else if ( !strcmp(MODULE_COMPRESSION_FLAG,TagName) )
		{
			NMscInfo ->compression = atoi(TagValue);
		}
		else if ( !strcmp(MODULE_MANTISSA,TagName) )
		{
			NMscInfo ->module_mantissa	= atoi(TagValue);
		}
		else if ( !strcmp(MODULE_EXPONENT,TagName) )
		{
			NMscInfo ->module_exponent = atoi(TagValue);
		}
		else if ( !strcmp(SECTION_MANTISSA,TagName) )
		{
			NMscInfo ->section_mantissa	= atoi(TagValue);
		}
		else if ( !strcmp(SECTION_EXPONENT,TagName) )
		{
			NMscInfo ->section_exponent = atoi(TagValue);
		}
		else if ( !strcmp(FAST_UPDATE_FLAG,TagName) )
		{
			NMscInfo ->fast_update_flag	= atoi(TagValue);
		}
		else
		{
			stat = PARSER_TAG_NOT_FOUND;
		}
	}while(0);

	return( stat );
}

void FPARSER_PrintNMInfo( void )
{
	int maxCon, loop;

	maxCon = FPARSER_ExtractApplicationContainerInfo( ".//appcontainer.txt",
									&gNamedSubConInfo[0],
									sizeof(gNamedSubConInfo)/sizeof(gNamedSubConInfo[0]) );

	PARSER_ERROR_PRINTF(("%s %d>Named Sc count:%u",pacFileName,__LINE__, maxCon ));

	for (loop = 0; loop<maxCon; loop++ )
	{
		PARSER_ERROR_PRINTF(("\nTAG:%d",loop));
		PARSER_ERROR_PRINTF(("\n-------\n"));
		PARSER_ERROR_PRINTF(("\nName :%s", gNamedSubConInfo[loop] .name));
		PARSER_ERROR_PRINTF(("\nMimeName :%s", gNamedSubConInfo[loop] .mime_type));
		PARSER_ERROR_PRINTF(("\nModuleID :%u", gNamedSubConInfo[loop] .module_id));
		PARSER_ERROR_PRINTF(("\nVersion :%u", gNamedSubConInfo[loop] .version));
		PARSER_ERROR_PRINTF(("\nSize :%u", gNamedSubConInfo[loop] .module_size));
		PARSER_ERROR_PRINTF(("\nCompress :%u", gNamedSubConInfo[loop] .compression));
		PARSER_ERROR_PRINTF(("\nMMantissa :%u", gNamedSubConInfo[loop] .module_mantissa));
		PARSER_ERROR_PRINTF(("\nMExponent :%u", gNamedSubConInfo[loop] .module_exponent));
		PARSER_ERROR_PRINTF(("\nSMantissa :%u", gNamedSubConInfo[loop] .section_mantissa));
		PARSER_ERROR_PRINTF(("\nSExponent :%u", gNamedSubConInfo[loop] .section_exponent));
		PARSER_ERROR_PRINTF(("\nUpdate :%u", gNamedSubConInfo[loop] .fast_update_flag));

	}
}
