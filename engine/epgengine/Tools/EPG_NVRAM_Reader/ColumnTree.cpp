// ColumnTree.cpp : implementation file
//

#import <msxml3.dll> 
using namespace MSXML2;

#include "stdafx.h"
#include "EPG NVRAM Analyser.h"
#include "ColumnTree.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif
/* #define BHARATHI */
extern CEPGNVRAMAnalyserApp NvramDumpConfigData;
/////////////////////////////////////////////////////////////////////////////
// CColumnTree dialog

CHAR gacFileName[MAX_LENGTH_OF_FILE_NAME];

CColumnTree::CColumnTree(CWnd* pParent /*=NULL*/)
	: CDialog(CColumnTree::IDD, pParent)
{
	//{{AFX_DATA_INIT(CColumnTree)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

IXMLDOMDocumentPtr CColumnTree:: NVRAM_GetFormatVersionXMLDomHandle ( void )
{
	return pFormatVersionXMLHandle;
}

void CColumnTree:: NVRAM_SetFormatVersionXMLDomHandle ( IXMLDOMDocumentPtr pLocXMLHandle )
{
	pFormatVersionXMLHandle = pLocXMLHandle;
}

IXMLDOMDocumentPtr CColumnTree:: NVRAM_GetUpdateVersionXMLDomHandle ( void )
{
	return pUpdateVersionXMLHandle;
}

void CColumnTree:: NVRAM_SetUpdateVersionXMLDomHandle ( IXMLDOMDocumentPtr pLocXMLHandle )
{
	pUpdateVersionXMLHandle = pLocXMLHandle;
}

BOOLEAN CColumnTree:: NVRAM_ParseNvramDescription ( void )
{
	IXMLDOMNodeListPtr	pNVRAMItemList = NULL;
	IXMLDOMNodePtr		pNVRAMItem = NULL;	
	BSTR				bacNVRAMItemPath = NULL;

	IXMLDOMDocumentPtr  pLocUpdateVersionXMLHandle;

	ULONG				ulItemOffset = NvramDumpConfigData.NVRAM_GetEPGNvramDataOffset( );

	CTreeCtrl& m_EPGTemplateTree = m_TreeWnd.GetTreeCtrl();	
	
	/* construct the string to browse the nvram description information */
	bacNVRAMItemPath = SysAllocString ( L"//nvram_reader_update_version_info//nvram_description_info_header/*");
	
	if ( NULL == bacNVRAMItemPath )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE( "Please check the system memory availability..." );
	}

	/* select nvram item list from given path */
	pLocUpdateVersionXMLHandle = NVRAM_GetUpdateVersionXMLDomHandle ( );

	if ( NULL == pLocUpdateVersionXMLHandle )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE( "Please check your update version configuration script..." );
	}
	
	pNVRAMItemList = pLocUpdateVersionXMLHandle->selectNodes (bacNVRAMItemPath);

	if ( NULL == pNVRAMItemList ||\
		 !pNVRAMItemList->length )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE( "Empty nvram_description_info_header in your update version script..." );
	}

	/* To parse the nvram dump with respect to the order of the description header info */
	for ( USHORT usNvramItemListloopCnt=0;
		  usNvramItemListloopCnt < pNVRAMItemList->length;
		  ++usNvramItemListloopCnt )
	{
		_bstr_t				   	pacNvramItemtName;
		USHORT				   	usNvramItemMaxInstanceCnt = 0;
		IXMLDOMNamedNodeMapPtr 	pItemAttributeInfo = NULL;
		TVINSERTSTRUCT			TVNvramItem;
		CString					CItemString;

		HTREEITEM 				TreeTemplateRoot = NULL,
								TreeTemplateRootBakeUp = NULL;

		ULONG					ulItemSize				= 0;

		BOOLEAN					bRootItemCRCFlag = FALSE;

		pNVRAMItem			= pNVRAMItemList->item[usNvramItemListloopCnt];

		/* To browse the attribute of description structure */
		pItemAttributeInfo	= pNVRAMItem ->attributes;

		if ( NULL == pItemAttributeInfo ||
			!pItemAttributeInfo -> length )
		{
			THROW_EPG_NVRAM_ERROR_MESSAGE ( "Please check the Attribute availability for ""nvram_description_info_header"" information..." );
		}

		/* browse the name of structure */
		if ( ( pItemAttributeInfo ->item[0] ) ->nodeName == _bstr_t("name"))
		{
			pacNvramItemtName = ( pItemAttributeInfo ->item[0] ) ->text;
		}

		/* browse the structure loop count */	
		if ( ( pItemAttributeInfo ->item[1] ) ->nodeName == _bstr_t("cnt"))
		{
			usNvramItemMaxInstanceCnt = atoi ( (LPCSTR)( pItemAttributeInfo ->item[1] ) ->text );
		}

		/* To append the root node in tree */
		TVNvramItem.hParent 			= NULL;
		TVNvramItem.hInsertAfter		= NULL;
		TVNvramItem.item.mask			= TVIF_TEXT /* TVIF_STATE*/;
		TVNvramItem.item.state			= TVIS_BOLD;
		TVNvramItem.item.stateMask		= TVIS_BOLD;

		if ( usNvramItemMaxInstanceCnt > 1 )
		{
			CItemString.Format(_T("%d      %s  [%d]"),
							usNvramItemListloopCnt,
							(LPCSTR)pacNvramItemtName,
							usNvramItemMaxInstanceCnt );
		}
		else if ( !usNvramItemMaxInstanceCnt )
		{
			CItemString.Format(_T("%d      %s  [%d]\t%s\t%s\t%s"),
							usNvramItemListloopCnt,
							(LPCSTR)pacNvramItemtName,
							usNvramItemMaxInstanceCnt,
							"NA",
							"NA",
							"NA");
		}
		else
		{
			CItemString.Format(_T("%d      %s"),
					usNvramItemListloopCnt,
					(LPCSTR)pacNvramItemtName );
		}
		
		TVNvramItem.item.pszText = CSTR_TO_STR(CItemString);

		/* Insert the root node in tree */
		TreeTemplateRoot = m_EPGTemplateTree.InsertItem(&TVNvramItem);

		TreeTemplateRootBakeUp = TreeTemplateRoot;
		
		if ( TreeTemplateRoot == NULL )
		{
			THROW_EPG_NVRAM_ERROR_MESSAGE ( "Data insert in column tree operation has Failed..." );
		}

		if ( !usNvramItemMaxInstanceCnt )
		{
			if ( NVRAM_ParseEPGStructDump( 	pacNvramItemtName,
											0,
											0,
											NULL,
											NULL,
											&TreeTemplateRoot,
											TEMPLATE_ONLY,
											&ulItemSize )== FALSE )
			{
				return FALSE;
			}
		}

		for ( USHORT usNvramItemInstaceCnt=0;
			  usNvramItemInstaceCnt < usNvramItemMaxInstanceCnt;
			  ++usNvramItemInstaceCnt )
		{
			UBYTE	usFindNvramItemCheckSum	= 0xCA,
					usBoxNvramItemCheckSum 	= 0,
					ubRescursiveCnt			= 1;

			HTREEITEM TreeItemInstanceBak;
			
			if ( usNvramItemMaxInstanceCnt > 1 )
			{
				CItemString.Format(_T("%s[%d]"),
						(LPCSTR)pacNvramItemtName,
						usNvramItemInstaceCnt );

				/* In case of array of item, we have to insert anther root with in root */
				TreeTemplateRoot = m_EPGTemplateTree.InsertItem (	CSTR_TO_STR(CItemString),
																    TreeTemplateRoot,
																    TVI_LAST );
			}

			TreeItemInstanceBak = TreeTemplateRoot;
			
			if ( NVRAM_ParseEPGStructDump( 	pacNvramItemtName,
											usNvramItemInstaceCnt,
											usNvramItemMaxInstanceCnt,
											&usFindNvramItemCheckSum,
											&usBoxNvramItemCheckSum,
											&TreeTemplateRoot,
											TEMPLATE_WITH_DATA,
											&ulItemSize )== FALSE )
			{
				return FALSE;
			}

			/* check whether the item data has valid/corrupted */				
			usFindNvramItemCheckSum	&= 0x7F;
			usBoxNvramItemCheckSum	&= 0x7F;

			if ( usBoxNvramItemCheckSum != usFindNvramItemCheckSum )
			{
				m_EPGTemplateTree.SetItemImage( TreeItemInstanceBak,
												1,
												1 );
				bRootItemCRCFlag = TRUE;
			}
		}

		if ( bRootItemCRCFlag )
		{
			m_EPGTemplateTree.SetItemImage( TreeTemplateRootBakeUp,
											1,
											1 );
		}
		
		if ( usNvramItemMaxInstanceCnt )
		{
			/* Modified the EPG item text with item placement size and item offset */	  
			CItemString.Format(_T("%s\t\t%u\t%u"),
					CSTR_TO_STR(m_EPGTemplateTree.GetItemText(TreeTemplateRootBakeUp)),
					ulItemSize,
					ulItemOffset );
			
			m_EPGTemplateTree.SetItemText(TreeTemplateRootBakeUp,
											CSTR_TO_STR(CItemString) );
			
			/* modified the item offset */
			ulItemOffset += ulItemSize;
		}
	}
	
	SysFreeString (bacNVRAMItemPath);	
	return TRUE;
}

BOOLEAN CColumnTree:: NVRAM_ParseEPGStructDump(
								_bstr_t pacEPGStructName,
								USHORT  usNvramStructInstaceCnt,
								USHORT	usNvramStructMaxInstanceCnt,
								UBYTE 	*pusFindNvramItemCheckSum,
								UBYTE 	*pusBoxNvramItemCheckSum,
								HTREEITEM *TreeTemplateRoot,
								DUMP_PARSING_MODE enParsingMode,
								ULONG	*pulItemSize )
{
	IXMLDOMNodeListPtr		pNVRAMStructList = NULL;
	IXMLDOMNodePtr			pNVRAMStruct = NULL;	
	BSTR					pacFormatVersionPath = NULL;

	DATA_TYPE_CLASS		enDataType = UN_KNOWN_DATA_TYPE;
	IXMLDOMDocumentPtr	pLocFormatVersionXMLHandle;

	CString				CItemString;

	HTREEITEM	TemplateTreeLeaf;

	CTreeCtrl& m_EPGTemplateTree = m_TreeWnd.GetTreeCtrl();

	pacFormatVersionPath = SysAllocString ( L"//nvram_reader_format_version_info/*");
	
	if ( NULL == pacFormatVersionPath )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE( "Please check the system memory availability..." );
	}

	/* select node list from given path */
	pLocFormatVersionXMLHandle = NVRAM_GetFormatVersionXMLDomHandle ( );

	if ( NULL == pLocFormatVersionXMLHandle )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE( "Please check your format version configuration script..." );
	}
	
	pNVRAMStructList = pLocFormatVersionXMLHandle->selectNodes (pacFormatVersionPath);

	if ( NULL == pNVRAMStructList ||\
		!pNVRAMStructList->length )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE ( "Format version script is Empty..." );
	}

	/* To locate the correspoding structure node in nvram_format file */
	for (	USHORT usNvramStructLoopCnt = 0;
			usNvramStructLoopCnt < pNVRAMStructList->length;
			++usNvramStructLoopCnt )
	{
		IXMLDOMNamedNodeMapPtr pStructAttributeInfo = NULL;
		
		pNVRAMStruct = pNVRAMStructList ->item [ usNvramStructLoopCnt ];
		pStructAttributeInfo = pNVRAMStruct ->attributes;
		
		if ( pStructAttributeInfo != NULL &&\
			 pStructAttributeInfo -> length	&&\
			( pStructAttributeInfo ->item[0])->nodeName == _bstr_t("name") &&\
			( pStructAttributeInfo ->item[0])->text == pacEPGStructName )
		{
			break;
		}
	}

	if ( usNvramStructLoopCnt < pNVRAMStructList ->length )
	{
		IXMLDOMNodePtr pStructRowInfo = NULL;
		pNVRAMStruct = pNVRAMStructList ->item [ usNvramStructLoopCnt ];

		if ( pNVRAMStruct->firstChild == NULL )
		{
			CItemString.Format(_T("File:%s\nLine:%d\n%s is Empty format"),
					gacFileName,
					__LINE__,
					(LPCSTR)pacEPGStructName );
			
			throw CItemString;
		}
		
		/* To navigate on the elements within a structure */
		for ( pStructRowInfo = pNVRAMStruct->firstChild;
			  pStructRowInfo!= NULL;
			  pStructRowInfo = pStructRowInfo ->nextSibling )
		{
			IXMLDOMNamedNodeMapPtr pRowAttributeInfo = NULL;
			USHORT					usSizeInBytes = 0,
									usArraySize = 1;

			DATA_DISPLAY_FORMAT		enDisplayFormat = DISPLAY_AS_DECIMAL;

			_bstr_t					pacDataType ,
									pacTagName ,
									pacarraySizeMacroName;

			pRowAttributeInfo = pStructRowInfo->attributes;

			if ( NULL == pRowAttributeInfo ||\
				!pRowAttributeInfo -> length )
			{
				CItemString.Format(_T("File:%s\nLine:%d\nPlease check your %s format"),
						gacFileName,
						__LINE__,
						(LPCSTR)pacEPGStructName );
				
				throw CItemString;
			}

			for ( USHORT usRowAttriLoopCnt = 0;
			      usRowAttriLoopCnt < pRowAttributeInfo -> length;
				  ++usRowAttriLoopCnt )
			{
				if ( (pRowAttributeInfo ->item[usRowAttriLoopCnt]) ->nodeName == _bstr_t("data_type"))
				{
					pacDataType = (pRowAttributeInfo ->item[usRowAttriLoopCnt])->text;
				}
				else if ( (pRowAttributeInfo ->item[usRowAttriLoopCnt]) ->nodeName == _bstr_t("name") )
				{
					pacTagName = (pRowAttributeInfo ->item[usRowAttriLoopCnt])->text;
				}
				else if ( (pRowAttributeInfo ->item[usRowAttriLoopCnt]) ->nodeName == _bstr_t("array") )
				{
					pacarraySizeMacroName = (pRowAttributeInfo ->item[usRowAttriLoopCnt])->text;

					if ( ( usArraySize = NVRAM_GetArraySize ( pacarraySizeMacroName ) ) == 0 )
					{
						
						CItemString.Format(_T("File:%s\nLine:%d\nError:Array Size should not be zero. Please check %s"),
								gacFileName,
								__LINE__,
								(LPCSTR)pacEPGStructName );
						throw CItemString;
					}
				}
				else if ( (pRowAttributeInfo ->item[usRowAttriLoopCnt]) ->nodeName == _bstr_t("dis_format") &&\
						  (pRowAttributeInfo ->item[usRowAttriLoopCnt])->text == _bstr_t("STR") )
				{
					enDisplayFormat = DISPLAY_AS_STRING;
				}
				else if ( (pRowAttributeInfo ->item[usRowAttriLoopCnt]) ->nodeName == _bstr_t("dis_format") &&\
						  (pRowAttributeInfo ->item[usRowAttriLoopCnt])->text == _bstr_t("HEX") )
				{
					enDisplayFormat = DISPLAY_AS_HEX;
				}
			}

			enDataType = NVRAM_FindDataTypeClass ( pacDataType, &usSizeInBytes );

			if (  enDataType == STRUCTURE_DATA_TYEP ||\
				  enDataType == UNION_STRUCT_DATA_TYPE )
			{
				UBYTE aubSpaceStr[STRUCTURE_TAG_START_INDEX+2]={0};
				
				if ( enDataType == UNION_STRUCT_DATA_TYPE )
				{
					pacDataType = NVRAM_GetUnionStructureDataType( pacDataType );
				}

				SpaceSynchronization ( STRUCTURE_TAG_START_INDEX,
									   pacDataType.length( ),
									   aubSpaceStr );

				if ( usArraySize > 1 )
				{
					CItemString.Format(_T("%s%s%s  [%d]"),
							(LPCSTR)pacDataType,
							aubSpaceStr,
							(LPCSTR)pacTagName,
							usArraySize );
				}
				else
				{
					CItemString.Format(_T("%s%s%s"),
							(LPCSTR)pacDataType,
							aubSpaceStr,
							(LPCSTR)pacTagName );
				}

				*TreeTemplateRoot = m_EPGTemplateTree.InsertItem (	CSTR_TO_STR(CItemString),
																	*TreeTemplateRoot,
																	TVI_LAST );
				for ( USHORT usStructInstCnt=0;
					  usStructInstCnt < usArraySize;
					  ++usStructInstCnt )
				{
					if ( usArraySize > 1 )
					{
						CItemString.Format(_T("%s%s%s  [%d]"),
								(LPCSTR)pacDataType,
								aubSpaceStr,
								(LPCSTR)pacTagName,
								usStructInstCnt );

						*TreeTemplateRoot = m_EPGTemplateTree.InsertItem (	CSTR_TO_STR(CItemString),
																			*TreeTemplateRoot,
																			TVI_LAST );
					}

					NVRAM_ParseEPGStructDump (	pacDataType,
												usStructInstCnt,
												usArraySize,
												pusFindNvramItemCheckSum,
												pusBoxNvramItemCheckSum,
												TreeTemplateRoot,
												enParsingMode,
												pulItemSize );
				}
			}
			else if ( enDataType == PRIMITIVE_DATA_TYPE )
			{
				UBYTE aubSpaceStr[STRUCTURE_TAG_START_INDEX+2]={0};

				SpaceSynchronization ( STRUCTURE_TAG_START_INDEX,
									   pacDataType.length(),
									   aubSpaceStr );
			
				if ( enDisplayFormat == DISPLAY_AS_STRING )
				{
					if ( pacDataType == _bstr_t("UBYTE") ||\
						 pacDataType == _bstr_t("BYTE") )
					{
						UBYTE *pStringBuffer = NULL;

						pStringBuffer = (UBYTE*)malloc( ( usSizeInBytes * usArraySize ) + 1 );

						if ( pStringBuffer != NULL )
						{
							if ( enParsingMode == TEMPLATE_WITH_DATA )
							{
								NVRAM_ReadAsString ( pStringBuffer,
												     usArraySize,
												     pusFindNvramItemCheckSum );


								
								CItemString.Format(_T("%s%s%s[%d]\t%s"),
										(LPCSTR)pacDataType,
										aubSpaceStr,
										(LPCSTR)pacTagName,
										usArraySize,
										(LPCSTR)pStringBuffer );
								
								*pulItemSize += ( usSizeInBytes * usArraySize );
							}
							else
							{
								CItemString.Format(_T("%s%s%s"),
										(LPCSTR)pacDataType,
										aubSpaceStr,
										(LPCSTR)pacTagName );
							}

							TemplateTreeLeaf = m_EPGTemplateTree.InsertItem (	CSTR_TO_STR(CItemString),
																				*TreeTemplateRoot,
																				TVI_LAST );
							free(pStringBuffer);
							
						}
					}
					else
					{
						CItemString.Format(_T("File:%s\nLine:%d\nUniCode(2-Bytes) String display was not supported. Please check %s"),
								gacFileName,
								__LINE__,
								(LPCSTR)pacEPGStructName);
						throw CItemString;
					}
				}
				else
				{
					if ( usArraySize > 1 )
					{
						CItemString.Format(_T("%s%s%s  [%d]"),
								(LPCSTR)pacDataType,
								aubSpaceStr,
								(LPCSTR)pacTagName,
								usArraySize );

						*TreeTemplateRoot = m_EPGTemplateTree.InsertItem (	CSTR_TO_STR(CItemString),
																			*TreeTemplateRoot,
																			TVI_LAST );
					}
					
					for ( USHORT usArrayLoopCnt=0;
						  usArrayLoopCnt < usArraySize;
						  ++usArrayLoopCnt )
					{
						ULONG		ulNvramData;

						if ( enParsingMode == TEMPLATE_WITH_DATA )
						{
							ulNvramData = NVRAM_ReadAsInteger (	usSizeInBytes,
																pusFindNvramItemCheckSum );
							*pulItemSize += usSizeInBytes;
						}

						if ( usArraySize > 1 )
						{
							if ( enDisplayFormat == DISPLAY_AS_HEX )
							{
								if ( enParsingMode == TEMPLATE_WITH_DATA )
								{
									CItemString.Format(_T("%s%s%s  [%d]\t0x%x"),
											(LPCSTR)pacDataType,
											aubSpaceStr,
											(LPCSTR)pacTagName,
											usArrayLoopCnt,
											ulNvramData );
								}
								else
								{
									CItemString.Format(_T("%s%s%s  [%d]"),
											(LPCSTR)pacDataType,
											aubSpaceStr,
											(LPCSTR)pacTagName,
											usArrayLoopCnt );
								}
							}
							else
							{
								if ( enParsingMode == TEMPLATE_WITH_DATA )
								{
									CItemString.Format(_T("%s%s%s  [%d]\t%d"),
											(LPCSTR)pacDataType,
											aubSpaceStr,
											(LPCSTR)pacTagName,
											usArrayLoopCnt,
											ulNvramData );
								}
								else
								{
									CItemString.Format(_T("%s%s%s  [%d]"),
											(LPCSTR)pacDataType,
											aubSpaceStr,
											(LPCSTR)pacTagName,
											usArrayLoopCnt );
								}
							}
						
						}
						else
						{
							if ( enDisplayFormat == DISPLAY_AS_HEX )
							{
								if ( enParsingMode == TEMPLATE_WITH_DATA )
								{
									CItemString.Format(_T("%s%s%s\t%d"),
											(LPCSTR)pacDataType,
											aubSpaceStr,
											(LPCSTR)pacTagName,
											ulNvramData );
								}
								else
								{
									CItemString.Format(_T("%s%s%s"),
											(LPCSTR)pacDataType,
											aubSpaceStr,
											(LPCSTR)pacTagName );
								}
							}
							else
							{
								if ( enParsingMode == TEMPLATE_WITH_DATA )
								{
									CItemString.Format(_T("%s%s%s\t%d"),
											(LPCSTR)pacDataType,
											aubSpaceStr,
											(LPCSTR)pacTagName,
											ulNvramData );
								}
								else
								{
									CItemString.Format(_T("%s%s%s"),
											(LPCSTR)pacDataType,
											aubSpaceStr,
											(LPCSTR)pacTagName );
								}
							}
						}

						TemplateTreeLeaf = m_EPGTemplateTree.InsertItem (	CSTR_TO_STR(CItemString),
																			*TreeTemplateRoot,
																			TVI_LAST );
						/*To avoid the check value in check sum calculation */
						if ( pacTagName == (_bstr_t)"_inuse_and_checksum" &&\
							 enParsingMode == TEMPLATE_WITH_DATA )
						{
							*pusFindNvramItemCheckSum	-= (UBYTE)ulNvramData;
							*pusBoxNvramItemCheckSum	= (UBYTE)ulNvramData;
						}
					}

					if( usArraySize > 1 )
					{
						*TreeTemplateRoot	= m_EPGTemplateTree.GetParentItem( *TreeTemplateRoot );
					}
				}
			}
			else
			{
				CItemString.Format(_T("File:%s\nLine:%d\nUndefined data type was used. Please check %s"),
						gacFileName,
						__LINE__,
						(LPCSTR)pacEPGStructName );
				throw CItemString;
			}
		}
		*TreeTemplateRoot	= m_EPGTemplateTree.GetParentItem( *TreeTemplateRoot );
	}
	else
	{
		CItemString.Format(_T("File:%s\nLine:%d\nUndefined structure was used. Please check %s"),
				gacFileName,
				__LINE__,
				(LPCSTR)pacEPGStructName);
		throw CItemString;
	}

	pNVRAMStructList.Release ();
	pNVRAMStruct.Release ();
	SysFreeString(pacFormatVersionPath);	
	
	return TRUE;
}

ULONG CColumnTree::NVRAM_ReadAsInteger (USHORT usSize,
												 UBYTE  *pusFindNvramItemCheckSumVal)
{

	CHAR	acbuffer[50];
	ULONG	ulValue = 0;

	ULONG	uLItemValue;

	FILE		*fpDumpFileHandle = NULL;
	FILE_MODE	enDumpFileMode;
	

	fpDumpFileHandle	= NvramDumpConfigData.NVRAM_GetNvramDumpFileHandle ( );
	enDumpFileMode		= NvramDumpConfigData.NVRAM_GetNvramFileFormat ( );

	if ( fpDumpFileHandle )
	{
		for (USHORT usloopCnt=0; usloopCnt<usSize; ++usloopCnt)
		{
			if ( enDumpFileMode == BINARY_FILE )
			{
				if ( fread ( &uLItemValue, sizeof(UBYTE),sizeof(UBYTE)/sizeof(UBYTE),fpDumpFileHandle) != sizeof(UBYTE) )
				{
					THROW_EPG_NVRAM_ERROR_MESSAGE ( "NVRAM Dump file reading was failed. Please check whether the dump is correct" );					
				}
			}
			else
			{
				memset(acbuffer,
					   0x00,
					   50 );
#ifdef BHARATHI
				acbuffer [ 0 ] = fgetc(fpDumpFileHandle); 
				if ( acbuffer [ 0 ] == '\n' )
					acbuffer [ 0 ] = fgetc(fpDumpFileHandle);	
				acbuffer [ 1 ] = fgetc(fpDumpFileHandle);
				if ( acbuffer [ 1 ] == '\n' )
					acbuffer [ 1 ] = fgetc(fpDumpFileHandle);

				fgetc(fpDumpFileHandle);
				
				if ( acbuffer [ 0 ] == EOF ||\
					 acbuffer [ 1 ] == EOF )
				{
					THROW_EPG_NVRAM_ERROR_MESSAGE ( "NVRAM Dump file reading was failed. Please check whether the dump is correct" );					
				}
#else
				if ( fscanf(fpDumpFileHandle,"%s",acbuffer) == EOF )
				{
					THROW_EPG_NVRAM_ERROR_MESSAGE ( "NVRAM Dump file reading was failed. Please check whether the dump is correct" );					
				}
#endif 
				/* since we assume the text mode dump file containing the single bytes as a string. 
				 * ex:
				 *0x3E
				 *0xFF
				 *0xAC
				 */
				if ( ConvertHexStringToInteger ( acbuffer,
											 	&uLItemValue ) == FALSE )
				{
					fpos_t position;
					CString ErrorStr;
					fgetpos (fpDumpFileHandle,&position);
					ErrorStr.Format ( _T("File:%s\nLine:%d\nData conversion(Hex->Desc)has failed and it's may dump file containing invalid data. Please check the File offset %u"),
									gacFileName,
									__LINE__,
									position );
					throw ErrorStr;
				}
			}
			
			ulValue |= ( uLItemValue << ( usloopCnt * 8 ) );
			FIND_CHECKSUM (uLItemValue,pusFindNvramItemCheckSumVal );
		}			
	}	
	return ulValue;
}


DATA_TYPE_CLASS CColumnTree::NVRAM_FindDataTypeClass( _bstr_t pacDataType,
									 							USHORT	 *pusSizeInBytes )
{
	IXMLDOMNodeListPtr	pNVRAMDataTypeList = NULL,
					   	pNVRAMMacroList = NULL;
	IXMLDOMNodePtr	   	pDataTypeInfo = NULL;	
	BSTR 				pacDataTypeLocationPath = NULL;

	IXMLDOMDocumentPtr  	pLocUpdateVersionXMLHandle,
							pLocFormatVersionXMLHandle;
	IXMLDOMNamedNodeMapPtr	pDataTypeAttriInfo = NULL;

	*pusSizeInBytes = 0;

	/* check whether this predefined pacDataType */
	pacDataTypeLocationPath = SysAllocString ( L"//nvram_reader_update_version_info//data_type/*");
	
	if ( NULL == pacDataTypeLocationPath )
	{
		return UN_KNOWN_DATA_TYPE;
	}

	/* select nvram item list from given path */
	pLocUpdateVersionXMLHandle = NVRAM_GetUpdateVersionXMLDomHandle ( );

	if ( NULL == pLocUpdateVersionXMLHandle )
	{
		return UN_KNOWN_DATA_TYPE;
	}

	/* select node list from given path */
	pNVRAMDataTypeList = pLocUpdateVersionXMLHandle->selectNodes (pacDataTypeLocationPath);

	if ( NULL == pNVRAMDataTypeList )
	{
		return UN_KNOWN_DATA_TYPE;
	}
	
	for ( USHORT usDataTypeLoopCnt=0;
		  usDataTypeLoopCnt < pNVRAMDataTypeList ->length;
		  ++usDataTypeLoopCnt )
	{
		pDataTypeInfo		= pNVRAMDataTypeList->item [ usDataTypeLoopCnt ];
		pDataTypeAttriInfo	= pDataTypeInfo->attributes;
		
		if ( NULL == pDataTypeAttriInfo ||\
			!pDataTypeAttriInfo -> length )
		{
			return UN_KNOWN_DATA_TYPE;
		}

		if ( ( pDataTypeAttriInfo ->item [0])->nodeName == _bstr_t("name") &&\
			 ( pDataTypeAttriInfo ->item [0])->text == pacDataType )
		{
			*pusSizeInBytes = atoi(( pDataTypeAttriInfo ->item [1])->text);

			if ( *pusSizeInBytes != 0 )
			{
				SysFreeString (pacDataTypeLocationPath);
				return PRIMITIVE_DATA_TYPE;
			}
		}
	}
	
	/* check whether this structure pacDataType */
	if (pacDataTypeLocationPath)
		SysFreeString (pacDataTypeLocationPath);

	pacDataTypeLocationPath = SysAllocString ( L"//nvram_reader_format_version_info/*");
	
	if ( NULL == pacDataTypeLocationPath )
	{
		return UN_KNOWN_DATA_TYPE;
	}

	pLocFormatVersionXMLHandle = NVRAM_GetFormatVersionXMLDomHandle ( );

	if ( NULL == pLocFormatVersionXMLHandle )
	{
		return UN_KNOWN_DATA_TYPE;
	}
	
	/* select available structure list from given path */
	pNVRAMDataTypeList = pLocFormatVersionXMLHandle->selectNodes (pacDataTypeLocationPath);

	if ( NULL == pNVRAMDataTypeList )
	{
		return UN_KNOWN_DATA_TYPE;
	}
	
	for ( usDataTypeLoopCnt=0;
		  usDataTypeLoopCnt < pNVRAMDataTypeList ->length;
		  ++usDataTypeLoopCnt )
	{
		pDataTypeInfo = pNVRAMDataTypeList ->item [ usDataTypeLoopCnt ];
		pDataTypeAttriInfo = pDataTypeInfo ->attributes;
		
		if ( NULL == pDataTypeAttriInfo ||\
			!pDataTypeAttriInfo -> length )
		{
			return UN_KNOWN_DATA_TYPE;
		}

		if ( ( pDataTypeAttriInfo ->item [0])->nodeName == _bstr_t("name") &&\
			 ( pDataTypeAttriInfo ->item [0])->text == pacDataType )
		{
			SysFreeString (pacDataTypeLocationPath);
			return STRUCTURE_DATA_TYEP;
		}
	}

	if (pacDataTypeLocationPath)
		SysFreeString (pacDataTypeLocationPath);

	pacDataTypeLocationPath = SysAllocString ( L"//nvram_reader_update_version_info//nvram_macro_definition/*");
	
	if ( NULL == pacDataTypeLocationPath )
	{
		return UN_KNOWN_DATA_TYPE;
	}

	/* select node list from given path */
	pNVRAMMacroList = pLocUpdateVersionXMLHandle->selectNodes (pacDataTypeLocationPath);

	if ( NULL == pNVRAMMacroList )
	{
		return UN_KNOWN_DATA_TYPE;
	}

	for ( USHORT usMacroLoopCnt=0;
		  usMacroLoopCnt < pNVRAMMacroList ->length;
		  ++usMacroLoopCnt )
	{

		pDataTypeInfo = pNVRAMMacroList ->item [usMacroLoopCnt];
		pDataTypeAttriInfo = pDataTypeInfo->attributes;

		if ( pDataTypeAttriInfo == NULL ||\
			! pDataTypeAttriInfo -> length )
		{
			return UN_KNOWN_DATA_TYPE;
		}

		if ( ( pDataTypeAttriInfo ->item[0] )->nodeName == _bstr_t("name") &&\
			 ( ( pDataTypeAttriInfo ->item[0] )->text == pacDataType ))
		{
			if ( pDataTypeAttriInfo -> length == 2 )
			{
				SysFreeString (pacDataTypeLocationPath);
				return UNION_STRUCT_DATA_TYPE;
			}
		}
	}

	SysFreeString (pacDataTypeLocationPath);
	return UN_KNOWN_DATA_TYPE;	
}


VOID  CColumnTree::NVRAM_ReadAsString ( UBYTE *paubSrcBuffer,
					    						 USHORT usStrLength,
					    						 UBYTE  *pusFindNvramItemCheckSumVal )
{
	CHAR acbuffer[50];
	FILE *fpDumpFileHandle = NULL;
	FILE_MODE	enDumpFileMode;

	ULONG EPGValue;

	if ( NULL == paubSrcBuffer )
	{
		return; 
	}

	fpDumpFileHandle 	= NvramDumpConfigData.NVRAM_GetNvramDumpFileHandle ( );
	enDumpFileMode		= NvramDumpConfigData.NVRAM_GetNvramFileFormat ( );
	

	if ( fpDumpFileHandle )
	{
		for (USHORT usloopCnt=0; usloopCnt<usStrLength; ++usloopCnt)
		{
			if ( enDumpFileMode == BINARY_FILE )
			{
				if ( fread ( &paubSrcBuffer[usloopCnt], sizeof(UBYTE),sizeof(UBYTE)/sizeof(UBYTE),fpDumpFileHandle) != sizeof(UBYTE) )
				{
					THROW_EPG_NVRAM_ERROR_MESSAGE ( "NVRAM Dump file reading was failed. Please check whether the dump is correct" );					
				}
			}
			else
			{
				memset(acbuffer,
					   0x00,
					   50 );
#ifdef BHARATHI
				acbuffer [ 0 ] = fgetc(fpDumpFileHandle); 
				if ( acbuffer [ 0 ] == '\n' )
					acbuffer [ 0 ] = fgetc(fpDumpFileHandle);	
				acbuffer [ 1 ] = fgetc(fpDumpFileHandle);
				if ( acbuffer [ 1 ] == '\n' )
					acbuffer [ 1 ] = fgetc(fpDumpFileHandle);	

				fgetc(fpDumpFileHandle);
				
				if ( acbuffer [ 0 ] == EOF ||\
					 acbuffer [ 1 ] == EOF )
				{
					THROW_EPG_NVRAM_ERROR_MESSAGE ( "NVRAM Dump file reading was failed. Please check whether the dump is correct" );					
				}
#else				
				if ( fscanf(fpDumpFileHandle,"%s",acbuffer) == EOF )
				{
					THROW_EPG_NVRAM_ERROR_MESSAGE ( "NVRAM Dump file reading was failed. Please check whether the dump is correct" );					
				}
#endif				
				 if ( ConvertHexStringToInteger ( 	acbuffer,
				 									&EPGValue ) == FALSE )
			 	{
					 fpos_t position;
					 CString ErrorStr;
					 fgetpos (fpDumpFileHandle,&position);
					 ErrorStr.Format ( _T("File:%s\nLine:%d\nError:Data conversion(Hex->Desc)has failed and it's may dump file containing invalid data. Please check the File offset %u"),
					 					gacFileName,
					 					__LINE__,
									 position );
					 throw ErrorStr;
			 	}
				 paubSrcBuffer[usloopCnt] = (UBYTE)EPGValue;
			}
			FIND_CHECKSUM (paubSrcBuffer[usloopCnt],pusFindNvramItemCheckSumVal );
		}
		paubSrcBuffer[usloopCnt] = '\0';
	}	
}


USHORT CColumnTree::NVRAM_GetArraySize ( _bstr_t pacArrayMacroName )
{
	IXMLDOMNodeListPtr	pNVRAMMacroList = NULL;
	IXMLDOMNodePtr		pMacroInfo = NULL;	
	BSTR 				pacMacroLocationPath = NULL;

	IXMLDOMDocumentPtr  pLocUpdateVersionXMLHandle;

	pacMacroLocationPath = SysAllocString ( L"//nvram_reader_update_version_info//nvram_macro_definition/*");
	
	if ( NULL == pacMacroLocationPath )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE ( "Loading nvram_reader_update_version_info//nvram_macro_definition has Failed..." );
	}

	/* select nvram item list from given path */
	pLocUpdateVersionXMLHandle = NVRAM_GetUpdateVersionXMLDomHandle ( );

	if ( NULL == pLocUpdateVersionXMLHandle )
	{
		return 0;
	}

	/* select node list from given path */
	pNVRAMMacroList = pLocUpdateVersionXMLHandle->selectNodes (pacMacroLocationPath);

	if ( NULL == pNVRAMMacroList ||\
			!pNVRAMMacroList ->length )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE ( "Empty ""nvram_macro_definition"" has defined..." );
	}

	for ( USHORT usMacroLoopCnt=0;
		  usMacroLoopCnt < pNVRAMMacroList ->length;
		  ++usMacroLoopCnt )
	{
		IXMLDOMNamedNodeMapPtr pMacroAttributeInfo = NULL;

		pMacroInfo = pNVRAMMacroList ->item [usMacroLoopCnt];
		pMacroAttributeInfo = pMacroInfo->attributes;

		if ( pMacroAttributeInfo == NULL ||\
			 !pMacroAttributeInfo -> length )
		{
			THROW_EPG_NVRAM_ERROR_MESSAGE ( "Invalid nvram_macro_definition. Please check it" ); 
		}

		if ( ( pMacroAttributeInfo ->item[0] )->nodeName == _bstr_t("name") &&\
			 ( ( pMacroAttributeInfo ->item[0] )->text == pacArrayMacroName ))
		{
			if ( pMacroAttributeInfo -> length == 2 &&\
				 ( pMacroAttributeInfo ->item[1] )->nodeName == _bstr_t("value") )
			{
				SysFreeString (pacMacroLocationPath);
				return atoi(( pMacroAttributeInfo ->item[1] )->text);
			}
		}
	}

  	{
		CString ErrorMsg;
		
		ErrorMsg.Format(_T("File:%s\nLine:%d\nError:Undefined %s Macro used"),
			gacFileName,
			__LINE__,
			(LPCSTR)pacArrayMacroName );
		throw ErrorMsg;
  	}
	SysFreeString (pacMacroLocationPath);	
	return 0;
}


_bstr_t CColumnTree::NVRAM_GetUnionStructureDataType ( _bstr_t pacUnionStructType )
{
	IXMLDOMNodeListPtr 	pNVRAMMacroList = NULL;
	IXMLDOMNodePtr	   	pNVRAMMacroInfo = NULL;	
	BSTR 				pacMacroLocationPath = NULL;
	IXMLDOMDocumentPtr  pLocUpdateVersionXMLHandle = NULL;
	
	pacMacroLocationPath = SysAllocString ( L"//nvram_reader_update_version_info//nvram_macro_definition/*");
	
	if ( NULL == pacMacroLocationPath )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE ( "Loading nvram_reader_update_version_info//nvram_macro_definition has Failed..." );
	}
	
	/* select nvram item list from given path */
	pLocUpdateVersionXMLHandle = NVRAM_GetUpdateVersionXMLDomHandle ( );

	if ( NULL == pLocUpdateVersionXMLHandle )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE ( "Update version XML handle browsing Failed..." );
	}

	/* select node list from given path */
	pNVRAMMacroList = pLocUpdateVersionXMLHandle->selectNodes (pacMacroLocationPath);

	if ( NULL == pNVRAMMacroList )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE ( "Empty ""nvram_macro_definition"" has defined..." );
	}

	for ( USHORT usMacroLoopCnt=0;
		  usMacroLoopCnt < pNVRAMMacroList ->length;
		  ++usMacroLoopCnt )
	{
		IXMLDOMNamedNodeMapPtr pMacroAttributeInfo = NULL;

		pNVRAMMacroInfo = pNVRAMMacroList ->item [usMacroLoopCnt];
		pMacroAttributeInfo = pNVRAMMacroInfo->attributes;

		if ( pMacroAttributeInfo == NULL ||\
			 !pMacroAttributeInfo -> length )
		{
			THROW_EPG_NVRAM_ERROR_MESSAGE ( "Empty node has defined in nvram_macro_definition" );
		}

		if ( ( pMacroAttributeInfo ->item[0] )->nodeName == _bstr_t("name") &&\
			 ( ( pMacroAttributeInfo ->item[0] )->text == pacUnionStructType ))
		{
			if ( pMacroAttributeInfo -> length == 2 &&\
				 ( pMacroAttributeInfo ->item[1] )->nodeName == _bstr_t("Type") )
			{
				SysFreeString (pacMacroLocationPath);
				return ( pMacroAttributeInfo ->item[1] )->text;
			}
		}
	}
	SysFreeString(pacMacroLocationPath);

	THROW_EPG_NVRAM_ERROR_MESSAGE ( "NVRAM union structure browsing failed..." ); 		
}	

BOOLEAN CColumnTree::NVRAM_LoadXMLScript ( void )
{
	IXMLDOMDocumentPtr  pFormatVersionXMLHandle,
						pUpdateVersionXMLHandle;

	CString				CStrpacFormatVersionXMLScriptPath,
						CStrpacUpdateVersionXMLScriptPath,
						CStrNvramOutputFileName;

	NVRAM_BYTE			bNvramVersionStructDump[NVRAM_VERSION_SZ];

	UBYTE				usFormatVersion,
						usUpdateVersion,
						usNvramVersionCheckSum;

	fpos_t				ulNvramEPGStartingOffset;
	FILE				*fpDumpFileHandle = NULL,
						*LocfpNvramOutputFileHandling = NULL;

	CHAR 				szExeFileName[200]= {0},
						szScriptPath[200] = {0};

	pFormatVersionXMLHandle = NVRAM_GetFormatVersionXMLDomHandle( );
	pUpdateVersionXMLHandle = NVRAM_GetUpdateVersionXMLDomHandle ( );

	if ( pFormatVersionXMLHandle == NULL ||\
		 pUpdateVersionXMLHandle == NULL )
	{
		return FALSE;
	}

	ulNvramEPGStartingOffset	= NvramDumpConfigData.NVRAM_GetEPGNvramDataOffset ( );
	fpDumpFileHandle			= NvramDumpConfigData.NVRAM_GetNvramDumpFileHandle ( );
	
	if ( fpDumpFileHandle == NULL ||\
		 fsetpos ( fpDumpFileHandle,&ulNvramEPGStartingOffset ) )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE("Dump file processing error.\n Note: Please check the given EPG starting offset");	
	}
		
	usNvramVersionCheckSum = 0xCA;
	
	/* parse the NVRAM_VERSION structure to get the format version and updates version */
	for ( UBYTE ubLoopCnt=0; ubLoopCnt<NVRAM_VERSION_SZ; ++ubLoopCnt )
	{
		bNvramVersionStructDump[ubLoopCnt] = (NVRAM_BYTE)NVRAM_ReadAsInteger( sizeof(NVRAM_BYTE),
																			  &usNvramVersionCheckSum );
		/* To avoid the check sum value in check sum calculation */
		if(ubLoopCnt==0)
			usNvramVersionCheckSum -= bNvramVersionStructDump[ubLoopCnt];
	}

	/* Reset the file pointer position after we have parsed the NVRAM_VERSION iteam */
	fsetpos ( fpDumpFileHandle, &ulNvramEPGStartingOffset );
	
	usNvramVersionCheckSum &= 0x7f;

	/* validate the nvram_version item checksum */
	if ( GET_CHECKSUM(bNvramVersionStructDump) != usNvramVersionCheckSum )
	{
		THROW_EPG_NVRAM_ERROR_MESSAGE("since the NVRAM_VERSION itself has corrupted, i could not parse the reset of the dump");
	}

	/*fetch the format and update version */
	usFormatVersion = bNvramVersionStructDump[NVRAM_FORMAT_VERSION_OFFSET];
	usUpdateVersion = bNvramVersionStructDump[NVRAM_UPDATE_VERSION_OFFSET];

	/* get current ruuning exe file path */
	GetModuleFileName(NULL, szExeFileName, sizeof(szExeFileName));
	
	CStrpacFormatVersionXMLScriptPath = (CString)szExeFileName;

	memcpy( szScriptPath,
		    szExeFileName,
		    CStrpacFormatVersionXMLScriptPath.ReverseFind('\\') );

	/* construct the XML script location path */
	CStrpacFormatVersionXMLScriptPath.Format\
		(_T("%s\\epg_nvram_script\\nvram_format_V_%d.xml"),
			szScriptPath,
			usFormatVersion);

	CStrpacUpdateVersionXMLScriptPath.Format\
		(_T("%s\\epg_nvram_script\\%s\\nvram_update_V_%d.xml"),
			szScriptPath,
			NvramDumpConfigData.NVRAM_GetSelectProjectName( ),
			usUpdateVersion );
	
	NvramDumpConfigData.ubEPGFormatVersion = usFormatVersion;
	NvramDumpConfigData.ubEPGUpdateVersion = usUpdateVersion;
	
	pFormatVersionXMLHandle -> async = VARIANT_FALSE;
	pUpdateVersionXMLHandle -> async = VARIANT_FALSE;

	/* Load XML files */	
	if ( pFormatVersionXMLHandle->load((LPCSTR)CStrpacFormatVersionXMLScriptPath) != VARIANT_TRUE ||\
		 pUpdateVersionXMLHandle->load((LPCSTR)CStrpacUpdateVersionXMLScriptPath) != VARIANT_TRUE )
	{
		CString ErrorMsg;
		ErrorMsg.Format(_T("File:%s\nLine:%d\n Script file for Format version:%d and Update Version:%d has loading Failed...\nNote:Please check corresponding script is whether available..." ),
				gacFileName,
				__LINE__,
				usFormatVersion,
				usUpdateVersion );
		throw ErrorMsg;
	}

	return TRUE;
}

void CColumnTree::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);

	// Load the NVRAM EPG data in tree control
	HRESULT hrNvramFormat,
			hrNvramUpdate;

	IXMLDOMDocumentPtr	pLocFormatVersionXMLHandle = NULL,
						pLocUpdateVersionXMLHandle = NULL;

	CRect rcEPGColumnTreeWnd;
	CWnd* pEPGColumnTreePlaceholderWnd;

	CoInitialize(NULL);

	GET_FILE_NAME(gacFileName);

	try
	{
		/* MSXML parser instance creation */
		hrNvramFormat  = pLocFormatVersionXMLHandle.CreateInstance(__uuidof(DOMDocument30));
		hrNvramUpdate  = pLocUpdateVersionXMLHandle.CreateInstance(__uuidof(DOMDocument30));

		if (FAILED(hrNvramFormat) || FAILED(hrNvramUpdate)) 
		{
			THROW_EPG_NVRAM_ERROR_MESSAGE("Failed to instantiate DOMDocument30 class");
		}

		NVRAM_SetFormatVersionXMLDomHandle (pLocFormatVersionXMLHandle);
		NVRAM_SetUpdateVersionXMLDomHandle (pLocUpdateVersionXMLHandle);

		/* Get the column view tree port parameter */
			pEPGColumnTreePlaceholderWnd = GetDlgItem(IDC_STATIC_COLUMN_TREE);
		pEPGColumnTreePlaceholderWnd->GetWindowRect(&rcEPGColumnTreeWnd);
		ScreenToClient(&rcEPGColumnTreeWnd);
		pEPGColumnTreePlaceholderWnd->DestroyWindow();

		// create the multi-column tree window
		m_TreeWnd.CreateEx(WS_EX_CLIENTEDGE, NULL, NULL, WS_CHILD | WS_VISIBLE,
			rcEPGColumnTreeWnd, this, IDC_STATIC_COLUMN_TREE);

		CTreeCtrl& EPGTreeHandle 			= m_TreeWnd.GetTreeCtrl();
		CHeaderCtrl& EPGTreeHeaderHandle	= m_TreeWnd.GetHeaderCtrl();

		DWORD dwStyle = GetWindowLong(EPGTreeHandle, GWL_STYLE);
		dwStyle |= TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT | TVS_FULLROWSELECT | TVS_DISABLEDRAGDROP | TVS_SHOWSELALWAYS;
		SetWindowLong(EPGTreeHandle, GWL_STYLE, dwStyle);

		HDITEM hditem;
		hditem.mask = HDI_TEXT | HDI_WIDTH | HDI_FORMAT;
		hditem.fmt = HDF_LEFT | HDF_STRING;
		hditem.cxy = 350;
		hditem.pszText = "     ItemID  EPG NVRAM Template";
		EPGTreeHeaderHandle.InsertItem(0, &hditem);
		hditem.cxy = 100;
		hditem.pszText = "EPG NVRAM Data";
		EPGTreeHeaderHandle.InsertItem(1, &hditem);
		m_TreeWnd.UpdateColumns();
		hditem.cxy = 100;
		hditem.pszText = "Placement Size";
		EPGTreeHeaderHandle.InsertItem(2, &hditem);
		m_TreeWnd.UpdateColumns();
		hditem.cxy = 100;
		hditem.pszText = "Offset";
		EPGTreeHeaderHandle.InsertItem(3, &hditem);
		m_TreeWnd.UpdateColumns();

		m_ImgList.Create(16,16, ILC_MASK, 0, 2);
		m_ImgList.Add(AfxGetApp()->LoadIcon(IDI_ICON7));
		m_ImgList.Add(AfxGetApp()->LoadIcon(IDI_ICON6));

		EPGTreeHandle.SetImageList(&m_ImgList, /*TVSIL_STATE */ TVSIL_NORMAL ); 
		
		if ( NVRAM_LoadXMLScript ( ) == FALSE )
		{
			THROW_EPG_NVRAM_ERROR_MESSAGE( "XML Script loading failed..." );
		}
		if ( NVRAM_ParseNvramDescription ( ) == FALSE )
		{
			THROW_EPG_NVRAM_ERROR_MESSAGE( "NVRAM Dump parsing has failed..." );				
		}

		/*By default, set the first root as selected node */
		EPGTreeHandle.SelectItem ( EPGTreeHandle.GetRootItem( ) );	
	}
	catch ( PSTR pacErrorMsg )
	{
		AfxMessageBox(pacErrorMsg,MB_OK );
		OnCancel( );
	}
	catch ( CString Msg )
	{
		AfxMessageBox(CSTR_TO_STR(Msg),MB_OK );
		OnCancel( );
	}
	
	//{{AFX_DATA_MAP(CColumnTree)
	DDX_Control(pDX, IDC_EXPAND_BUTTON, m_ExpandButton);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CColumnTree, CDialog)
	//{{AFX_MSG_MAP(CColumnTree)
	ON_BN_CLICKED(IDC_EXPAND_BUTTON, NVRAM_ExpandItemList)
	ON_BN_CLICKED(IDC_BUTTON1, NVRAM_ExportEPGInfo)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CColumnTree message handlers

void CColumnTree::NVRAM_ExpandItemList() 
{
	
	// TODO: Add your control notification handler code here
	 	
	CTreeCtrl& EPGTreeHandle = m_TreeWnd.GetTreeCtrl();
	HTREEITEM TreeSelectItem = EPGTreeHandle.GetSelectedItem();

	UBYTE ubItemExpendState;

//	m_ExpandButton.SetWindowText("&Kalyan");
	
	if ( TreeSelectItem == NULL )
	{
		return;	
	}

	if ( ( EPGTreeHandle.GetItemState( TreeSelectItem, TVIS_EXPANDED ) ) & TVIS_EXPANDED )
	{
		ubItemExpendState = TVE_COLLAPSE;
	}
	else
	{
		ubItemExpendState = TVE_EXPAND;
	}

	NVRAM_ExpandAllItems (	TreeSelectItem,
							ubItemExpendState );
}

void CColumnTree::NVRAM_ExpandAllItems( HTREEITEM RootTree,
												UBYTE nIteamExpandCode )
{
	CTreeCtrl& EPGTreeHandle = m_TreeWnd.GetTreeCtrl();
	HTREEITEM TreeChildItem;
		
	if ( NULL == RootTree ||\
		 NULL == EPGTreeHandle.GetChildItem ( RootTree ) )
	{
		return;	
	}
	
	EPGTreeHandle.Expand( RootTree,
						  (UINT)nIteamExpandCode );

	for (	TreeChildItem = EPGTreeHandle.GetNextItem(RootTree,TVGN_CHILD);
			TreeChildItem != NULL;
			TreeChildItem = EPGTreeHandle.GetNextItem(TreeChildItem,TVGN_NEXT) )
	{
		if ( EPGTreeHandle.GetChildItem( TreeChildItem ) )
		{
			NVRAM_ExpandAllItems (	TreeChildItem,
									nIteamExpandCode );				
		}
	}
}


VOID CColumnTree :: NVRAM_ExportAllItems(	HTREEITEM RootTree,
													UBYTE *pubTabCnt )
{
	CTreeCtrl& EPGTreeHandle	= m_TreeWnd.GetTreeCtrl();
	HTREEITEM 					TreeChildItem;
	CString						CItemString;
	FILE *fpExportFileHandle 	= NvramDumpConfigData.NVRAM_GetNvramOutputFileHandle();

	int		ubImage = 0,
			ubSelectedImage = 0;
	
	if ( NULL == RootTree )
	{
		return;	
	}
	
	for (	TreeChildItem = EPGTreeHandle.GetNextItem(RootTree,TVGN_CHILD);
			TreeChildItem != NULL;
			TreeChildItem = EPGTreeHandle.GetNextItem(TreeChildItem,TVGN_NEXT) )
	{
		if ( EPGTreeHandle.GetChildItem( TreeChildItem ) )
		{
			CItemString = EPGTreeHandle.GetItemText ( TreeChildItem );

			EPGTreeHandle.GetItemImage ( TreeChildItem,
										 ubImage ,
										 ubSelectedImage );

			TabSynchronizationInOutputFile ( *pubTabCnt);

			if ( ubImage == 1 && ubSelectedImage == 1 )			
			{
				fprintf(fpExportFileHandle,"%s\t%s",CSTR_TO_STR(CItemString),"CORRUPTED" );
			}
			else
			{
				fprintf(fpExportFileHandle,"%s",CSTR_TO_STR(CItemString) );
			}
			
			*pubTabCnt += 1;
			NVRAM_ExportAllItems (	TreeChildItem,
									pubTabCnt );
			fprintf(fpExportFileHandle,"\n" );
			*pubTabCnt -= 1;
		}
		else
		{
			CItemString = EPGTreeHandle.GetItemText ( TreeChildItem );
			TabSynchronizationInOutputFile ( *pubTabCnt);
			fprintf(fpExportFileHandle,"%s",CSTR_TO_STR(CItemString) );
		}
	}
}



void CColumnTree::NVRAM_ExportEPGInfo() 
{
	// TODO: Add your control notification handler code here
	
	CTreeCtrl& EPGTreeHandle = m_TreeWnd.GetTreeCtrl();
	HTREEITEM TreeRootItem;
	CString						CItemString,
								COutPutFilePath;

	UBYTE	ubTabCnt = 0;
			
	int		ubImage = 0,
			ubSelectedImage = 0;
	
	FILE *fpExportFileHandle;

	CHAR 				szExeFileName[200]= {0},
						szScriptPath[200] = {0};

	/* get current ruuning exe file path */
	GetModuleFileName(NULL, szExeFileName, sizeof(szExeFileName));
	
	COutPutFilePath = (CString)szExeFileName;

	memcpy( szScriptPath,
		    szExeFileName,
		    COutPutFilePath.ReverseFind('\\') );

	CItemString.Format\
		(_T("%s\\%s_epg_nvram_V_%d_%d.txt"),
				szScriptPath,
				NvramDumpConfigData.NVRAM_GetSelectProjectName ( ),
				NvramDumpConfigData.ubEPGFormatVersion,
				NvramDumpConfigData.ubEPGUpdateVersion );

	/* Create the output file handling for nvram  */
	fpExportFileHandle = fopen((LPCSTR)CItemString,"w");

	if ( NULL == fpExportFileHandle )
	{
		return;		
	}
	
	NvramDumpConfigData.NVRAM_SetNvramOutputFileHandle(fpExportFileHandle);
	
	for (	TreeRootItem = EPGTreeHandle.GetRootItem( );
			TreeRootItem != NULL;
			TreeRootItem = EPGTreeHandle.GetNextItem(TreeRootItem,TVGN_NEXT) )
	{
		CItemString = EPGTreeHandle.GetItemText ( TreeRootItem );
		
		EPGTreeHandle.GetItemImage ( TreeRootItem,
									 ubImage ,
									 ubSelectedImage );

		if ( ubImage == 1 && ubSelectedImage == 1 )
		{
			fprintf(fpExportFileHandle,"\n%s\t%s",CSTR_TO_STR(CItemString),"CORRUPTED" );
		}
		else
		{
			fprintf(fpExportFileHandle,"\n%s",CSTR_TO_STR(CItemString) );
		}
		ubTabCnt = 1;
		NVRAM_ExportAllItems (	TreeRootItem,
								&ubTabCnt );
		fprintf(fpExportFileHandle,"\n~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~" );		
	}
	fclose(fpExportFileHandle);
}

void CColumnTree::OnOK() 
{
	// TODO: Add extra validation here
	CTreeCtrl& EPGTreeHandle = m_TreeWnd.GetTreeCtrl();

	if ( EPGTreeHandle.GetChildItem( EPGTreeHandle.GetSelectedItem( )) )
	{
		EPGTreeHandle.Expand ( EPGTreeHandle.GetSelectedItem( ),
								TVE_TOGGLE );
	}
}
 