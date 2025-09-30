#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/hbbtv/oipfpeer.h>
#include <libwww/dom/private/oipf_application_manager_private.h>
#include <libwww/dom/slim_dom_ext_framework.h>

#include <slim/private/token/xmlaittel.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#if 0
typedef struct xmlparserstackitem_
{
	slim_int tkid;
	slim_int count; /* how many same items on this level did we encounter (maxOccurs must be > 1 to allow this) */
	slim_int state; /* stack item-dependent state, within the above enum ranges identified per tkid */
} xmlparserstackitem; 

typedef void* (*lookupmethod) (slim_char *in_s, slim_int in_slen);
#endif

#define XMLEL_AIT_LEVELS 5
#define AITXMLEL_ERROR -1
#define AIT_LANGUAGE SLIM_T("Language")
#define AIT_SIZE SLIM_T("size")
#define AIT_RATIO SLIM_T("aspectRatio")
#define AIT_NOT_VISIBLE_USERS SLIM_T("NOT_VISIBLE_USERS")
#define AIT_NOT_VISIBLE_ALL SLIM_T("NOT_VISIBLE_ALL")
#define AIT_VISIBLE_ALL SLIM_T("VISIBLE_ALL")
#define AIT_DISABLED SLIM_T("DISABLED")
#define AIT_KILL SLIM_T("KILL")
#define AIT_PRESENT SLIM_T("PRESENT")
#define AIT_AUTOSTART SLIM_T("AUTOSTART")
#define AIT_TYPE SLIM_T("type")
#define AIT_HTTP_TYPE SLIM_T("HTTPTransportType")
#define AIT_HTTP_TYPE_FULL SLIM_T("mhp:HTTPTransportType")
#define AIT_FILENAME SLIM_T("filename")
#define AIT_TRUE SLIM_T("true")
#define AIT_RATIO_1_1 SLIM_T("1_1")
#define AIT_RATIO_4_3 SLIM_T("4_3")
#define AIT_RATIO_16_9 SLIM_T("16_9")

#define AIT_ICON_SIZE_32 (32)
#define AIT_ICON_SIZE_24 (24)
#define AIT_ICON_SIZE_64 (64)
#define AIT_ICON_SIZE_48 (48)
#define AIT_ICON_SIZE_128 (128)
#define AIT_ICON_SIZE_96 (96)
#define AIT_ICON_SIZE_256 (256)
#define AIT_ICON_SIZE_192 (192)


#define AIT_ICON_FLAG_N (4)

#define AIT_NEXT_LEVEL(n) (n+1)
#define AIT_PREV_LEVEL(n) (n-1)

/* MACHINE STATES */
enum xmlelstate_ait{
	XMLELSTATE_AIT_INIT,
	XMLELSTATE_AIT_LEVEL1,
	XMLELSTATE_AIT_LEVEL2,
	XMLELSTATE_AIT_LEVEL3,
	XMLELSTATE_AIT_LEVEL4,
	XMLELSTATE_AIT_LEVEL5,
	XMLELSTATE_AIT_ERROR
};
enum xmlTokenInfo{
	XMLEL_AIT_TOKEN_UNDEFINED,
	XMLEL_AIT_TOKEN_LEVEL1,
	XMLEL_AIT_TOKEN_LEVEL2,
	XMLEL_AIT_TOKEN_LEVEL3,
	XMLEL_AIT_TOKEN_LEVEL4,
	XMLEL_AIT_TOKEN_LEVEL5
};
enum xmlElementInfo{
	XMLELCLOSED,
	XMLELOPEN
};
enum xmlParsingInfo{
	XMLPARSING_OK,
	XMLPARSING_NO_MEM, /* returned when memory was not allocated */
	XMLPARSING_WRONG_XML_FORMAT, /* returned when XML file is in wrong format */
	XMLPARSING_MISSING_PARAMETER /* returned when mandatory field is missing in XML*/
#ifndef STB_PATCHES_ST20
,
#endif /* STB_PATCHES_ST20 */
};

/* List */
/*! This structure is holding information about xml element*/
typedef struct xsdlistitem_ xsdlistitem;

struct xsdlistitem_{
	slim_int type; /*!< This field holds information about element type allowed values are defined in xmlElementInfo */
	slim_char * name; /*!< This field holds name of the element */ 
	slim_int  no_atrr; /*!< This field holds the number of attributes of the element */
	slim_char ** attrNameTable; /*!< This field holds list of attribute names of the element*/
	slim_char ** attrValueTable; /*!< This field holds list of attribute values of the element*/
	slim_char * text; /*!< This field holds text of an element*/
	xsdlistitem * next_element; /*!< This field is a pointer to next element of list */
	xsdlistitem * prev_element; /*!< This field is a pointer to perious element of list */
};

/* config */
/* This table holds available tokens for AIT xml file. They are divided according to levels in parent-child relation*/
slim_char * aitTokensLevel1[] ={SLIM_T("ApplicationList")};
slim_char * aitTokensLevel2[] ={SLIM_T("ApplicationReference"),SLIM_T("application")};
slim_char * aitTokensLevel3[] ={SLIM_T("orgId"),SLIM_T("appId"), SLIM_T("applicationDescriptor"), SLIM_T("appName"),SLIM_T("applicationLocation"),SLIM_T("applicationIdentifier"),SLIM_T("applicationSpecificDescriptor"),SLIM_T("applicationUsageDescriptor"),SLIM_T("applicationBoundary"),SLIM_T("applicationTransport")};
slim_char * aitTokensLevel4[] ={ SLIM_T("orgId"),SLIM_T("appId"),SLIM_T("type"),SLIM_T("controlCode"), SLIM_T("mhpVersion"), SLIM_T("visibility"),SLIM_T("serviceBound"),SLIM_T("priority"),SLIM_T("version"),SLIM_T("icon"),SLIM_T("storageCapabilities"),SLIM_T("dvbjDescriptor"),SLIM_T("htmlDescriptor"), SLIM_T("otherDescriptor"),SLIM_T("BoundaryExtension"),SLIM_T("URLBase"),SLIM_T("URLExtension")};
slim_char * aitTokensLevel5[] ={SLIM_T("DvbApp"),SLIM_T("OtherApp"), SLIM_T("profile"), SLIM_T("versionMajor"),SLIM_T("versionMinor"),SLIM_T("versionMicro"),SLIM_T("storageProperty")};


/* Class object */
typedef struct THbbTvXMLContentHandlerClass_ THbbTvXMLContentHandlerClass;
struct THbbTvXMLContentHandlerClass_{
	TXMLContentHandlerClass fBase;
};
/* Instance object */
typedef struct THbbTvXMLContentHandler_ THbbTvXMLContentHandler;
struct THbbTvXMLContentHandler_ {
	TXMLContentHandler fBase;
};
/*! This structure holds information about parsing process */
struct UserContext {
	slim_int machine_state; /*!< This filed holds information about current state of parsing. Available values are defined in xmlelstate_ait*/
	slim_int app_count; /*!< This field holds a number of applications defined in xml file */
	slim_bool firstElFlag; /*!< This flag holds information if ApplicationList was defined in xml file (first useful information was found) */
	slim_bool parserIsActive; /*!< This flag holds information is parser is in active state */
	TDVBApplicationInformation * applist; /*!< This is a pointer to  TDVBApplicationInformation list, which holds information parsed from xml file.*/
	xsdlistitem* firstEl; /*!< This is a pointer to first parsed element. */
	xsdlistitem* currentEl; /*!< This is a pointer to current parsed element */
	slim_int lastElementStatus; /*!< This field holds information about type of last parsed element. Therefore parser can ignore text which appears after closing element <el1><el2>...</el2>IGNORED_TEXT</el1>*/
	slim_int returnValue; /*!< This field holds information what kind of error appeared while parsing xml file. Avaliable values are xmlParsingInfo. */
};


/*!
\brief <h2>Cleaning function</h2>

This function frees memory. 

\param startElement it is a pointer to first element of list.

*/

void AITXMLparsingClean(xsdlistitem* startElement){

	xsdlistitem* temp;
	xsdlistitem* temp2;
	slim_int i=0;
	if(!startElement){
		return;
	}

	temp=startElement;
	while(temp){
		if(temp->name){
			slim_memory_free(temp->name);
		}
		if(temp->text){
			slim_memory_free(temp->text);
		}
		for(i=0; i< temp->no_atrr; i++){
			slim_memory_free(temp->attrNameTable[i]);
			slim_memory_free(temp->attrValueTable[i]);
		}
		if(temp->no_atrr){
			slim_memory_free(temp->attrNameTable);
			slim_memory_free(temp->attrValueTable);
		}
		if(temp->next_element){
			temp2=temp->next_element;

		}else{
			temp2=slim_nil;
		}
		slim_memory_free(temp);
		temp=temp2;
	}
}


/*!
\brief <h2>Finds next token as a child of given parent</h2>
Finds next token as a child of given parent, which type is XMLELOPEN.
Searching starts from start point (field next of starting point). Therefore calling this function

AITXMLfindNextTokenChild(parent, startPoint, searchToken)
returns pointer to second searchToken.
<parent><searchToken></searchToken><startPoint></stratPoint><searchToken></searchToken></parent>

\param parent This is a pointer to parent element
\param startPoint This is a searching start point
\param token This is a token, which is being searched. Token is an element name.

\return Returns pointer to found element on list. If token is not found returns slim_nil.

*/
xsdlistitem * AITXMLfindNextTokenChild(xsdlistitem * parent, xsdlistitem * startPoint, slim_char * token){
	xsdlistitem * temp=slim_nil;
	
	if(!parent||!startPoint||!token){
		return slim_nil;
	}
	temp=startPoint->next_element; 
	
	while (temp){
		if(slim_strcmp_nocase(parent->name, temp->name)==0){
			return slim_nil;
		}
		if(slim_strcmp_nocase(token, temp->name)==0&&temp->type==XMLELOPEN){
			return (temp);
		}
		temp=temp->next_element;
	}
	return slim_nil;
}

/*!

\brief <h2>Finds token as a child of given parent</h2>

Finds token as a child of given parent
Returns pointer to xsdlistitem which name is token and type XMLELOPEN

<parent><searchToken></searchToken></parent> searchToken is found
<parent></parent><searchToken></searchToken> slim_nil is returned

\param parent This is a pointer to parent element
\param token This is a token, which is being searched. Token is an element name.

\return Returns pointer to found element on list. If token is not found returns slim_nil.

*/

xsdlistitem * AITXMLfindTokenChild(xsdlistitem * parent, slim_char * token){
	xsdlistitem * temp=slim_nil;

	if(!parent||!token){
		return slim_nil;
	}
	temp=parent->next_element; 

	while (temp){
		if(slim_strcmp_nocase(parent->name, temp->name)==0){
			return slim_nil;
		}
		if(slim_strcmp_nocase(token, temp->name)==0&&temp->type==XMLELOPEN){
			return (temp);
		}
		temp=temp->next_element;
	}
	return slim_nil;
}


/*!
\brief <h2>Finds token on list</h2>

Finds token on list, which type is the same as given in input parameter. 
Searching starts from start point (field next of this element). 

\param startPoint This is searching start point.
\param token This is a token, which is being searched. Token is an element name.
\param type This defines type of element, which is being searched. Values are defined in xmlElementInfo.

\return Returns pointer to found element. Returns slim_nil if the element was not found.
*/
xsdlistitem *  AITXMLfindNextToken(xsdlistitem* startPoint, slim_char* token, slim_int type){
	
	xsdlistitem* temp=slim_nil; 
	if(!startPoint||!token){
		return slim_nil;
	}
	temp=startPoint->next_element;
	while (temp){
		if(0==slim_strcmp_nocase(temp->name, token) && type==temp->type){
			return (temp);
		}
		temp=temp->next_element;
	}
	return slim_nil;
}

/*!
\brief <h2>Counts elements on list</h2>

Counts elements on list, which name is token and type is the same as given in input parameter. 

\param startPoint This is searching start point.
\param token This is a token, which is being searched. Token is an element name.
\param type This defines type of element, which is being searched. Values are defined in xmlElementInfo.

\return Returns number of found elements. 

*/
slim_int AITXMLcountToken(xsdlistitem* startPoint, slim_char* token, slim_int type){
	
	xsdlistitem* temp=slim_nil; 
	slim_int i=0;
	if(!startPoint||!token){
		return 0;
	}
	temp=startPoint;
	while (temp){
		if(0==slim_strcmp_nocase(temp->name, token) && type==temp->type){
			i++;
		}
		temp=temp->next_element;
	}
	return i;
}

/*!
\brief <h2>Counts children of parent element</h2>

Counts children of given parent element. Name of counted element is token, and type is XMLELOPEN.

Calling AITXMLCountTokenChildren(parent, token) returns 1 for: 

<parent><token></token></parent><token></token> 

\param parent This is a pointer to parent element.
\parem token This is a token, which is being searched. Token is an element name.

*/
slim_int AITXMLCountTokenChildren(xsdlistitem * parent, slim_char * token){
	
	xsdlistitem* temp;
	slim_int count=0;

	if(!parent||!token){
		return count;
	}
	temp=AITXMLfindTokenChild(parent, token);
	while(temp){
		count++;
		temp=AITXMLfindNextTokenChild(parent, temp, token);
	}
	return count;
}


/*!
\brief <h2>Frees memory allocated for TDVBApplicationInformation</h2>

Frees memory allocated for TDVBApplicationInformation

\param appInfo TDVBApplicationInformation structure which should be freed
*/
void AITXMLcleanAppInformation(TDVBApplicationInformation * appInfo){
	if(!appInfo){
		return;
	}
	if(appInfo->fIconLocator){
		slim_memory_free(appInfo->fIconLocator);
		appInfo->fIconLocator=slim_nil;
	}
	if(appInfo->fLocation){
		slim_memory_free(appInfo->fLocation);
		appInfo->fLocation=slim_nil;
	}
	if(appInfo->fTransportProtocols){
		slim_int i;
		for (i=0;i<appInfo->fTransportProtocolsCount; i++){
			if(appInfo->fTransportProtocols->fBaseURL){
				slim_memory_free(appInfo->fTransportProtocols->fBaseURL);
				appInfo->fTransportProtocols->fBaseURL=slim_nil;
			}
		}
		slim_memory_free(appInfo->fTransportProtocols);
		appInfo->fTransportProtocols=slim_nil;
		appInfo->fTransportProtocolsCount=0;
	}
	if(appInfo->fBoundaries){
		slim_int i;
		for (i=0;i<appInfo->fBoundariesCount; i++){
			if(appInfo->fBoundaries[i]){
				slim_memory_free(appInfo->fBoundaries[i]);
				appInfo->fBoundaries[i]=slim_nil;
			}
		}
		appInfo->fBoundariesCount=0;
		slim_memory_free(appInfo->fBoundaries);
		appInfo->fBoundaries=slim_nil;
	}
	if(appInfo->fNames){
		slim_int i;
		for(i=0;i<appInfo->fNamesCount; i++){
			if(appInfo->fNames[i].fName){
				slim_memory_free(appInfo->fNames[i].fName);
				appInfo->fNames[i].fName=slim_nil;
			}
		}
		slim_memory_free(appInfo->fNames);
		appInfo->fNames=slim_nil;
		appInfo->fNamesCount=0;
	}	
}

/*! 
\brief <h2>Fills TDVBApplicationInformation structure with paresed information</h2>

  This function fills TDVBApplicationInformation structure (in_out_app parameter) with information parsed from AITXML file. 
  This parsed information is stored in context parameter. If an error occurred function returns slim_false and error code is stored in context->returnValue.

\param appPointer Pointer to application, which should be parsed, note that context can have more than one application
\param in_out_app Pointer to allocated memory for TDVBApplicationInformation 
\param context Pointer to parsed information from AITXML file

\return slim_false if an error occured, otherwise return slim_true
*/
slim_bool AITXMLfillApp(xsdlistitem * appPointer, TDVBApplicationInformation * in_out_app, struct UserContext * context){
	
	xsdlistitem * temp=slim_nil;
	xsdlistitem * temp2=slim_nil;
	xsdlistitem * temp3=slim_nil;
	slim_int elCount=0;

	if(!appPointer || !in_out_app || !context){
		SLIM_DP(("Wrong input parameters"));
		return slim_false;
	}

	/* MANDATORY FIELDS */

	temp=AITXMLfindTokenChild(appPointer, aitTokensLevel3[5]); /* applicationIdentifier */
	
	if(temp){
		temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[0]); /* orgId */
		if(temp2){
			in_out_app->fOrganisationID=slim_ss_atoui(temp2->text, slim_strlen(temp2->text), slim_nil, slim_nil);
		}else{
			SLIM_DP(("AITXML Error missing applicationIdentifier - orgId"));
			context->returnValue=XMLPARSING_MISSING_PARAMETER;
			goto error;
		}
		temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[1]); /* appId */
		if(temp2){
			in_out_app->fApplicationID=slim_ss_atoui(temp2->text, slim_strlen(temp2->text), slim_nil, slim_nil);
		}else{
			SLIM_DP(("AITXML Error missing applicationIdentifier - appId"));
			context->returnValue=XMLPARSING_MISSING_PARAMETER;
			goto error;
		}		
	}else{
		SLIM_DP(("AITXML Error missing applicationIdentifier"));
		context->returnValue=XMLPARSING_MISSING_PARAMETER;
		goto error;
	}

	temp=AITXMLfindTokenChild(appPointer, aitTokensLevel3[4]); /* applicationLocation */
	
	if(temp&&temp->text){
		in_out_app->fLocation=slim_memory_zeroalloc(sizeof(slim_char)*(slim_strlen(temp->text)+1));
		if(!(in_out_app->fLocation)){
			context->returnValue=XMLPARSING_NO_MEM;
			goto error;
		}
		slim_strcpy(in_out_app->fLocation, temp->text);
	}else{
		SLIM_DP(("AITXML Error missing applicationLocation"));
		context->returnValue=XMLPARSING_MISSING_PARAMETER;
		goto error;
	}

	temp=AITXMLfindTokenChild(appPointer, aitTokensLevel3[2]); /* applicationDescriptor */
	
	if(temp){

		/*temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[2]); /* type * /
		if(temp2){
			/* TYPE IS MISSING IN TDVBApplicationInformation * /
		}else{
			SLIM_DP(("AITXML Error missing applicationDescriptor - type"));
			goto error;
		}*/

		temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[3]); /* controlCode */
		if(temp2&&temp2->text){ 
			if(0==slim_strcmp_nocase(temp2->text, AIT_AUTOSTART)){
				in_out_app->fControlCode=DVBAPPLICATION_CONTROLCODE_AUTOSTART;
			}else if(0==slim_strcmp_nocase(temp2->text, AIT_PRESENT)){
				in_out_app->fControlCode=DVBAPPLICATION_CONTROLCODE_PRESENT;
			}else if (0==slim_strcmp_nocase(temp2->text, AIT_KILL)){
				in_out_app->fControlCode=DVBAPPLICATION_CONTROLCODE_KILL;
			}else if(0==slim_strcmp_nocase(temp2->text, AIT_DISABLED)){
				in_out_app->fControlCode=DVBAPPLICATION_CONTROLCODE_DISABLED;
			}else{
				SLIM_DP(("AITXML Error applicationDescriptor - controlCode - unknown value"));
				context->returnValue=XMLPARSING_WRONG_XML_FORMAT;
				goto error;
			}
		}else{
			SLIM_DP(("AITXML Error missing applicationDescriptor - controlCode"));
			context->returnValue=XMLPARSING_MISSING_PARAMETER;
			goto error;
		}

		/*temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[8]); /* version * /
		if(temp2&&temp2->text){
			/* VERSION MISSING IN TDVBApplicationInformation* /

		}else{
			SLIM_DP(("AITXML Error missing applicationDescriptor - version"));
			goto error;
		}*/

		temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[7]); /* priority */
		if(temp2&&temp2->text){
			in_out_app->fPriority=slim_ss_atoui(temp2->text, slim_strlen(temp2->text), slim_nil, slim_nil);
		}else{
			SLIM_DP(("AITXML Error missing applicationDescriptor - priority"));
			context->returnValue=XMLPARSING_MISSING_PARAMETER;
			goto error;
		}

		/*OPTIONAL */
		temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[5]); /* visibility */
		if(temp2&&temp2->text){
			if(0==slim_strcmp_nocase(temp2->text, AIT_VISIBLE_ALL)){
				in_out_app->fVisibility=DVB_VISIBLE_ALL;
			}else if (0==slim_strcmp_nocase(temp2->text, AIT_NOT_VISIBLE_ALL)){
				in_out_app->fVisibility=DVB_NOT_VISIBLE_ALL;
			}else if(0==slim_strcmp_nocase(temp2->text, AIT_NOT_VISIBLE_USERS)){
				in_out_app->fVisibility=DVB_NOT_VISIBLE_USERS;
			}else{
				SLIM_DP(("AITXML Error applicationDescriptor - visibility - unknown value"));
				context->returnValue=XMLPARSING_NO_MEM;
			}
		}

		temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[5]); /* serviceBound*/
		if(temp2&&temp2->text){
			if(0==slim_strcmp_nocase(temp2->text, AIT_TRUE)){
				in_out_app->fIsServiceBound=slim_true;
			}else{
				in_out_app->fIsServiceBound=slim_false;
			}
		}

		/*temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[4]);/*mhpVersion* /
		if(temp2){
			/* MISSING mhpVersion IN TDVBApplicationInformation * /
		}
		temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[10]);/*StorageCapabilities* /
		if(temp2){
			/* MISSING StorageCapabilities IN TDVBApplicationInformation * /
		}
		*/

		temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[9]);/*icon*/
		if(temp2){
			slim_int z, shift, icon_name_flag, ratio;
			shift=0;
			icon_name_flag=0;
			ratio=0;
			for(z=0;z<temp2->no_atrr; z++){

				if(0==slim_strcmp_nocase(temp2->attrNameTable[z], AIT_FILENAME)){
					slim_int length=slim_strlen(temp2->attrValueTable[z]);

					in_out_app->fIconLocator=slim_memory_zeroalloc(sizeof(slim_char)* (length+1));
					if(!in_out_app->fIconLocator){
						context->returnValue=XMLPARSING_NO_MEM;
						goto error;
					}

					slim_strcpy(in_out_app->fIconLocator, temp2->attrValueTable[z]);
					if(length>5){
						slim_char * flag=temp2->attrValueTable[z];
						if(*(flag+length-(AIT_ICON_FLAG_N+1))=='.'){ /* .0001 */
							icon_name_flag=slim_ss_strtoi((flag+length-AIT_ICON_FLAG_N),AIT_ICON_FLAG_N,slim_nil,slim_nil, 16);
						}	
					}
				}else if(0==slim_strcmp_nocase(temp2->attrNameTable[z], AIT_RATIO)){
					if(0==slim_strcmp_nocase(temp2->attrValueTable[z], AIT_RATIO_1_1)){
						ratio=1;

					}else if(0==slim_strcmp_nocase(temp2->attrValueTable[z], AIT_RATIO_4_3)){
						ratio=2;

					}else if(0==slim_strcmp_nocase(temp2->attrValueTable[z], AIT_RATIO_16_9)){
						ratio=4;
					}
				}else if(0==slim_strcmp_nocase(temp2->attrNameTable[z], AIT_SIZE)){

					switch (slim_ss_strtoi(temp2->attrValueTable[z],slim_strlen(temp2->attrValueTable[z]),slim_nil,slim_nil, 10))
					{
						case AIT_ICON_SIZE_32:
						case AIT_ICON_SIZE_24:
							shift=0;
							break;
						case AIT_ICON_SIZE_64:
						case AIT_ICON_SIZE_48:
							shift=3;
							break;
						case AIT_ICON_SIZE_128:
						case AIT_ICON_SIZE_96:
							shift=6;
							break;
						case AIT_ICON_SIZE_256:
						case AIT_ICON_SIZE_192:
							shift=9;
							break;
						default:
							SLIM_DP(("Wrong icon size: - use default: 32"));
							shift=0;
							break;
					}
				}
			}
			/* If flag is set in file name we skip AIT_RATIO and AIT_SIZE */
			if(icon_name_flag){
				in_out_app->fIconFlags=icon_name_flag;
			}else{
				in_out_app->fIconFlags=ratio<<shift;
			}
		}

	}else{
		SLIM_DP(("AITXML Error missing applicationDescriptor"));
		context->returnValue=XMLPARSING_MISSING_PARAMETER;
		goto error;
	}

	elCount=AITXMLCountTokenChildren(appPointer, aitTokensLevel3[9]); /* applicationTransport */
	if(elCount){
		/* COUNT URLEXTENSIONS IF MORE THAN ONE FOR EACH PROTOCOL CREATE ANOTHER ONE */
		slim_int i,j, urlExt;
		temp=appPointer;
		urlExt=0;
		for(i=0;i<elCount;i++){
			temp=AITXMLfindNextTokenChild(appPointer,temp, aitTokensLevel3[9]);
			j=AITXMLCountTokenChildren(temp, aitTokensLevel4[16]);
			if(j>1){
				urlExt=urlExt+j-1;
			}
		}
		i=0;
		in_out_app->fTransportProtocolsCount=elCount+urlExt;
		in_out_app->fTransportProtocols=slim_memory_zeroalloc(sizeof(TDVBApplicationTransportProtocol)*(elCount+urlExt));
		if(!in_out_app->fTransportProtocols){
			context->returnValue=XMLPARSING_NO_MEM;
			goto error;
		} 
		temp=AITXMLfindTokenChild(appPointer, aitTokensLevel3[9]);
		elCount=0;
		while(temp){
			/* According to ts_102796v010101p Table 7 type of this protocol can be only HTTP, type is stored in attributes */
			
			if(temp->no_atrr==0){
				SLIM_DP(("Missing type for applicationTransport"));
				context->returnValue=XMLPARSING_MISSING_PARAMETER;
				goto error;
			}
			for(i=0;i<temp->no_atrr;i++){
				if(slim_strcmp_nocase(temp->attrNameTable[i], AIT_TYPE) ==0){
					if(slim_strcmp_nocase(temp->attrValueTable[i], AIT_HTTP_TYPE )==0 || slim_strcmp_nocase(temp->attrValueTable[i], AIT_HTTP_TYPE_FULL)==0){
						in_out_app->fTransportProtocols[elCount].fProtocolID=DVBAPPLICATION_PROTOCOL_HTTP;
						break;
					}

				}
			}
			if(in_out_app->fTransportProtocols[elCount].fProtocolID!=DVBAPPLICATION_PROTOCOL_HTTP){
				SLIM_DP(("Wrong transport type"));
				context->returnValue=XMLPARSING_WRONG_XML_FORMAT;
				goto error;
			}
			temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[15]);/* URLBase */ 
			if(temp2&&temp2->text){
				urlExt=AITXMLCountTokenChildren(temp, aitTokensLevel4[16]);
				if(!urlExt){
					in_out_app->fTransportProtocols[elCount].fBaseURL=slim_memory_zeroalloc(sizeof(slim_char)* (slim_strlen(temp2->text)+1));
					if(!in_out_app->fTransportProtocols[elCount].fBaseURL){
						context->returnValue=XMLPARSING_NO_MEM;
						goto error;
					}
					slim_strcpy(in_out_app->fTransportProtocols[elCount].fBaseURL, temp2->text);
				}else{
					temp3=AITXMLfindTokenChild(temp, aitTokensLevel4[16]); /* URLExtension */
					if(temp3->text){
						in_out_app->fTransportProtocols[elCount].fBaseURL=slim_memory_zeroalloc(sizeof(slim_char)* (slim_strlen(temp2->text)+(slim_strlen(temp3->text))+1));
						if(!in_out_app->fTransportProtocols[elCount].fBaseURL){
							context->returnValue=XMLPARSING_NO_MEM;
							goto error;
						}
						slim_strcpy(in_out_app->fTransportProtocols[elCount].fBaseURL, temp2->text);
						slim_strcat(in_out_app->fTransportProtocols[elCount].fBaseURL, temp3->text);
					}else{
						SLIM_DP(("AITXML Error missing URLExtension"));
						context->returnValue=XMLPARSING_MISSING_PARAMETER;
						goto error;
					}
					if(urlExt>1){
						for(j=1;j<urlExt;j++){
							temp3=AITXMLfindNextTokenChild(temp, temp3, aitTokensLevel4[16]); /* URLExtension */
							if(temp3->text){
								in_out_app->fTransportProtocols[elCount+j].fProtocolID=DVBAPPLICATION_PROTOCOL_HTTP;
								in_out_app->fTransportProtocols[elCount+j].fBaseURL=slim_memory_zeroalloc(sizeof(slim_char)* (slim_strlen(temp2->text)+(slim_strlen(temp3->text))+1));
								if(!in_out_app->fTransportProtocols[elCount+j].fBaseURL){
									context->returnValue=XMLPARSING_NO_MEM;
									goto error;
								}
								slim_strcpy(in_out_app->fTransportProtocols[elCount+j].fBaseURL, temp2->text);
								slim_strcat(in_out_app->fTransportProtocols[elCount+j].fBaseURL, temp3->text);
							}else{
								SLIM_DP(("AITXML Error missing URLExtension"));
								context->returnValue=XMLPARSING_MISSING_PARAMETER;
								goto error;
							}
						}
						elCount=elCount+(urlExt-1);
					}
				}
			}else{
				SLIM_DP(("AITXML Error missing URLBase"));
				context->returnValue=XMLPARSING_MISSING_PARAMETER;
				goto error;
			}
			elCount++;
			temp=AITXMLfindNextTokenChild(appPointer, temp, aitTokensLevel3[9]);
			/* MISSING FIELD FOR URLExtension in TDVBApplicationInformation or in TDVBApplicationTransportProtocol*/
		}
	}else{
		SLIM_DP(("AITXML Error missing applicationTransport"));
		context->returnValue=XMLPARSING_MISSING_PARAMETER;
		goto error;
	}

	/* OPTIONAL FIELDS*/
	elCount=AITXMLCountTokenChildren(appPointer, aitTokensLevel3[3]);/* appName */

	in_out_app->fNamesCount=elCount;

	if(elCount){
		in_out_app->fNames=slim_memory_zeroalloc(sizeof(TDVBApplicationName)*elCount);
		if(!in_out_app->fNames){
			context->returnValue=XMLPARSING_NO_MEM;
			goto error;
		}
		if(in_out_app){
			slim_int j=0;
			elCount=0;
			temp=AITXMLfindTokenChild(appPointer, aitTokensLevel3[3]);/* appName */
			while(temp){
				
				if(temp->text){
					in_out_app->fNames[elCount].fName=slim_memory_zeroalloc(sizeof(slim_char)* slim_strlen(temp->text)+1);
					if(!in_out_app->fNames[elCount].fName){
						context->returnValue=XMLPARSING_NO_MEM;
						goto error;
					}
					slim_strcpy(in_out_app->fNames[elCount].fName, temp->text);
				}
				for(j=0;j<temp->no_atrr; j++){
					if(0==slim_strcmp_nocase(temp->attrNameTable[j], AIT_LANGUAGE)){
						slim_int s=slim_strlen(temp->attrValueTable[j]);
						if(s>3){
							s=3;
						}
						slim_strncpy(in_out_app->fNames[elCount].fISO639Code, temp->attrValueTable[j], s);
						j=temp->no_atrr;
					}
				}
				elCount++;
				temp=AITXMLfindNextTokenChild(appPointer, temp, aitTokensLevel3[3]);
			}
		}
	}
	

	temp=AITXMLfindTokenChild(appPointer, aitTokensLevel3[8]); /*applicationBoundary */
	if(temp){
		elCount=AITXMLCountTokenChildren(temp, aitTokensLevel4[14]); /*BoundaryExtension */
		in_out_app->fBoundariesCount=elCount;
		if(elCount){
			in_out_app->fBoundaries=slim_memory_zeroalloc(sizeof(slim_char *) * elCount);
			if(!in_out_app->fBoundaries){
				context->returnValue=XMLPARSING_NO_MEM;
				goto error;
			}
			temp2=AITXMLfindTokenChild(temp, aitTokensLevel4[14]);
			elCount=0;
			while(temp2){
				if(!temp2->text){
					context->returnValue=XMLPARSING_MISSING_PARAMETER;
					goto error;
				}
				in_out_app->fBoundaries[elCount]=slim_memory_zeroalloc(sizeof(slim_char)*(slim_strlen(temp2->text)+1));
				if(!in_out_app->fBoundaries[elCount]){
					context->returnValue=XMLPARSING_NO_MEM;
					goto error;
				}
				slim_strcpy(in_out_app->fBoundaries[elCount], temp2->text);
				temp2=AITXMLfindNextTokenChild(temp, temp2, aitTokensLevel4[14]);
				elCount++;
			}
		}
	}

	return slim_true;
error:
	SLIM_DP(("AITXMLfillApp Error!!"));
	return slim_false;
}

/*!
\brief <h2>Called after parsing is done</h2>
This function is called when parsing is done. 
It should be called when closing ApplicationList tag is parsed. 
It creates application list from parsed xml file. The input parameter is UserContext where parsed information is stored.
Created Application list is stored in input UserContext->applist. 

  \param UserContext holds information from parsed AIT XML file. 

*/

void AITXMLparsingDone(struct UserContext * context){
	if(context->machine_state==XMLELSTATE_AIT_ERROR){
		/*drop all elements*/
		if(context->firstEl){
			AITXMLparsingClean(context->firstEl);
			context->firstEl=slim_nil;
			context->currentEl=slim_nil;
		}
		SLIM_DP(("AITXMLparsingDone entered with XMLELSTATE_AIT_ERROR"));
		return;
	}else{
		xsdlistitem * applicationPointer;
		slim_int appCount=0;
		slim_int i=0;

		xsdlistitem * temp=slim_nil;

	
		applicationPointer=context->firstEl;
		appCount=AITXMLcountToken(applicationPointer, aitTokensLevel2[1], XMLELOPEN); /* Searching number of applications */
		if(appCount==0){
			AITXMLparsingClean(context->firstEl);
			context->firstEl=slim_nil;
			context->currentEl=slim_nil;
			context->returnValue=XMLPARSING_NO_MEM;
			return;
		}
		context->app_count=appCount;
		context->applist=slim_memory_zeroalloc(sizeof(TDVBApplicationInformation)*appCount);
		if(!context->applist){
			AITXMLparsingClean(context->firstEl);
			context->firstEl=slim_nil;
			context->currentEl=slim_nil;
			context->returnValue=XMLPARSING_NO_MEM;
			return;
		}
		for(i=0;i<appCount; i++){
			applicationPointer=AITXMLfindNextToken(applicationPointer, aitTokensLevel2[1], XMLELOPEN);
			context->applist[i].fApplicationID=0;
			context->applist[i].fOrganisationID=0;
			context->applist[i].fVisibility=DVB_NOT_VISIBLE_ALL;
			context->applist[i].fPriority =0;
			context->applist[i].fControlCode=DVBAPPLICATION_CONTROLCODE_AUTOSTART;
			context->applist[i].fTransportProtocolsCount=0;
			context->applist[i].fTransportProtocols=slim_nil;
			context->applist[i].fIsServiceBound=slim_false;
			context->applist[i].fLocation=slim_nil;
			context->applist[i].fBoundariesCount=0;
			context->applist[i].fBoundaries=slim_nil;
			context->applist[i].fNamesCount=0;
			context->applist[i].fNames=slim_nil;
			context->applist[i].fIconLocator=slim_nil;
			context->applist[i].fIconFlags=0;
			if(!AITXMLfillApp(applicationPointer, &(context->applist[i]), context)){ /* If error delete all information */
				slim_int z=0;
				for(z=0;z<=i;z++){
					AITXMLcleanAppInformation(&(context->applist[z]));
				}
				slim_memory_free(context->applist);
				context->applist=slim_nil;
				break;
			}
		}
/* HERE appList is filled with info from xml. appList should be deleted when not needed */
	AITXMLparsingClean(context->firstEl); /* removing parsed list */
	context->firstEl=slim_nil;
	context->currentEl=slim_nil;
	/*{
		slim_int z=0;
		for(z=0;z<i;z++){
			AITXMLcleanAppInformation(&(context->applist[z]));
		}
		slim_memory_free(applist);
				applist=slim_nil;

	}*/
	}
	
}

/*!
\brief <h2>Creates xsdlistitem and adds it to list</h2>

Creates xsdlistitem based on input data. Created element is added to list (in_currentElement).
If an error occurred slim_nil is returned. 

\param in_name  Name of the element (token)
\param in_attr Attributes of the element
\param in_type Type of the element (allowed values are defined in xmlElementInfo 
\param in_currentElement Pointer to current element of list (slim_nil if created element is first in list)

\return slim_nil if an error occured, otherwise return created element
*/
static xsdlistitem * AITXMLaddElement(slim_char* in_name,  TXMLAttributes * in_attr, slim_int in_type, xsdlistitem* in_currentElement){
	xsdlistitem * returnItem=slim_nil;

	returnItem=slim_memory_zeroalloc(sizeof(xsdlistitem));
	if(!returnItem){
		return returnItem;
	}
	
	returnItem->next_element=slim_nil;
	returnItem->text=slim_nil;
	returnItem->name=slim_nil;
	returnItem->no_atrr=0;
	returnItem->attrNameTable=slim_nil;
	returnItem->attrValueTable=slim_nil;
	returnItem->next_element=slim_nil;
	returnItem->type=in_type;

	if(in_name){
		returnItem->name=slim_memory_zeroalloc(sizeof(slim_char) * (slim_strlen(in_name)+1));
		if(!returnItem->name){
			return slim_nil;
		}
		slim_strcpy(returnItem->name, in_name);
	}/*else{
		SLIM_DP(("AITXMLaddElement in_name null"));
	}*/
	if(in_attr){
		slim_char * in_outN;
		slim_char * in_outV;
		slim_int len;	
		slim_int i;

		TXMLAttributes_StartRead(in_attr);
		returnItem->no_atrr=TXMLAttributes_GetLength(in_attr);
		if(returnItem->no_atrr){
			returnItem->attrNameTable=slim_memory_zeroalloc(sizeof(slim_char*)*(returnItem->no_atrr));
			returnItem->attrValueTable=slim_memory_zeroalloc(sizeof(slim_char*)*(returnItem->no_atrr));
			if(!(returnItem->attrNameTable) || !(returnItem->attrValueTable)){
				/* HERE WE SHOULD RELEASE MEMORY */
				slim_memory_free(returnItem->name);
				slim_memory_free(returnItem);
				return slim_nil;
			}
		}
		for(i=0; i<(returnItem->no_atrr); i++){
			TXMLAttributes_GetLocalName(in_attr, i, &in_outN, &len); 
			((returnItem->attrNameTable)[i])=slim_memory_zeroalloc(sizeof(slim_char) * (len+1));
			if(!((returnItem->attrNameTable)[i])){
				/* FREE MEMORY*/
				slim_int k=0;
				for(k=0;k<i;k++){
					slim_memory_free((returnItem->attrNameTable)[k]);
					slim_memory_free((returnItem->attrValueTable)[k]);
				}
				slim_memory_free(returnItem->attrNameTable);
				slim_memory_free(returnItem->attrValueTable);
				slim_memory_free(returnItem->name);
				slim_memory_free(returnItem);
				return slim_nil;
			}

			slim_strncpy((returnItem->attrNameTable)[i], in_outN,len);
			TXMLAttributes_GetValue(in_attr, i, &in_outV, &len);

			((returnItem->attrValueTable)[i])=slim_memory_zeroalloc(sizeof(slim_char) * (len+1));
			if(!((returnItem->attrValueTable)[i])){
				/* FREE MEMORY*/
				slim_int k=0;
				for(k=0;k<i;k++){
					slim_memory_free((returnItem->attrNameTable)[k]);
					slim_memory_free((returnItem->attrValueTable)[k]);
				}
				slim_memory_free((returnItem->attrNameTable)[i]);
				slim_memory_free(returnItem->attrNameTable);
				slim_memory_free(returnItem->attrValueTable);
				slim_memory_free(returnItem->name);
				slim_memory_free(returnItem);
				return slim_nil;
			}
			slim_strncpy((returnItem->attrValueTable)[i], in_outV,len);
		}

		TXMLAttributes_EndRead(in_attr);
				
	}

	if(in_currentElement){
		in_currentElement->next_element=returnItem;
		returnItem->prev_element=in_currentElement;
	}/*else{
		SLIM_DP(("AITXMLaddElement: in_currentElement null"));
	}*/
	return returnItem;

 }

/*!
\brief <h2>Appends text to given element</h2>

Appends text to given element. 

\param in_element The element to which text should be appended
\param in_text Text which should be appended to the element

 \retrun slim_false if an error occured, otherwise return slim_true
*/
static slim_bool AITXMLappendTextToElement(xsdlistitem* in_element, slim_char* in_text){
	
	slim_int len;
	if(!in_text || !in_element){
		return slim_false;
	}
	len = slim_strlen(in_text);
	if(len==0){
		return slim_false;
	}

	if(in_element->text){
		slim_memory_free(in_element->text);
	}
	in_element->text=slim_memory_zeroalloc(sizeof(slim_char)*(len+1));
	if(!in_element->text){
		return slim_false; 
	}
	slim_strcpy(in_element->text, in_text);
	return slim_true;
}


/*!
\brief <h2>Searches token in config tables</h2>

Searches token in config table. Returns the level of token (xmlTokenInfo).
Config tables are defined in source file e.g.in aitTokensLevel1[]. 
According to find_on_next searching starts from currentState or from next level.

\param token Token name
\param currentState It is current state of machine (xmlelstate_ait)
\param find_on_next If set to slim_true (for opening tags) searching starts from next level, otherwise from currentState

\return Return the level of the element according to configuration table. If the element is not found in any table returns XMLEL_AIT_TOKEN_UNDEFINED.

*/
static slim_int AITTokenSearch(slim_char * token, slim_int currentState, slim_bool find_on_next){
	
	slim_int counter=0;
	slim_int checkLevel = currentState;
	slim_char ** checkTable = slim_nil;
	slim_int innerCounter;
	slim_int size=0;
	slim_int returnValue=0;


	if(currentState<0||currentState>XMLEL_AIT_LEVELS || token==slim_nil){
		SLIM_DP(("Wrong input parameters in AITTokenSearch"));
		return (AITXMLEL_ERROR);
	}
	if(find_on_next){
		checkLevel++;
	}
	for (counter=0; counter<XMLEL_AIT_LEVELS; counter++){
		switch ((checkLevel+counter)%(XMLEL_AIT_LEVELS+1)){ /* + 1 since we should start searching in next state (not in current) if current is the last level we should start searching form beginning*/
		case 	XMLELSTATE_AIT_INIT:
			checkLevel++;
		case	XMLELSTATE_AIT_LEVEL1:
			checkTable=aitTokensLevel1;
			size=sizeof(aitTokensLevel1)/sizeof(aitTokensLevel1[0]);
			returnValue=XMLEL_AIT_TOKEN_LEVEL1;
			break;
		case 	XMLELSTATE_AIT_LEVEL2:
			checkTable=aitTokensLevel2;
			size=sizeof(aitTokensLevel2)/sizeof(aitTokensLevel2[0]);
			returnValue=XMLEL_AIT_TOKEN_LEVEL2;
			break;
		case	XMLELSTATE_AIT_LEVEL3:
			checkTable=aitTokensLevel3;
			size=sizeof(aitTokensLevel3)/sizeof(aitTokensLevel3[0]);
			returnValue=XMLEL_AIT_TOKEN_LEVEL3;
			break;
		case	XMLELSTATE_AIT_LEVEL4:
			checkTable=aitTokensLevel4;
			size=sizeof(aitTokensLevel4)/sizeof(aitTokensLevel4[0]);
			returnValue=XMLEL_AIT_TOKEN_LEVEL4;
			break;
		case	XMLELSTATE_AIT_LEVEL5:
			checkTable=aitTokensLevel5;
			size=sizeof(aitTokensLevel5)/sizeof(aitTokensLevel5[0]);
			returnValue=XMLEL_AIT_TOKEN_LEVEL5;
			break;
		default:
			SLIM_DP(("wrong state in ait xml parser (AITTokenSearch Returned)"));
		}
		/*SLIM_DP(("%d %s", size, checkTable[0] ));*/
		for (innerCounter=0; innerCounter<size;innerCounter++){
			if(0==slim_strcmp_nocase(checkTable[innerCounter], token)){
				/*SLIM_DP(("FOUND on LEVEL %d", returnValue));*/
				return (returnValue);
			}	
		}
	} 
	return(XMLEL_AIT_TOKEN_UNDEFINED);

}
/* struct UserContext is the context information used in an application */

/*! Handler for open tag from AITXML file*/
static slim_int
THbbTvXMLContentHandler_StartElement(TXMLContentHandler *in_self,
									  slim_split_ss *in_namespaceURI, slim_split_ss *in_localname,
									  slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	struct UserContext *context =(struct UserContext *)TXMLContentHandler_GetUserData(in_self);
	if(context->machine_state!=XMLELSTATE_AIT_ERROR&&context->parserIsActive){
		slim_int value=0;
		slim_char * token=slim_nil;

		token=slim_memory_zeroalloc(sizeof(slim_char)*((in_localname->len)+1));
		if(!token){
			context->machine_state=XMLELSTATE_AIT_ERROR;
			context->returnValue=XMLPARSING_NO_MEM;
			context->parserIsActive=slim_false;
			return SLIM_SAXHNDL_E_NOMEM;
		}
		slim_strncpy(token, in_localname->s,in_localname->len);

		value=AITTokenSearch(token, context->machine_state, slim_true);
		if(value!=XMLEL_AIT_TOKEN_UNDEFINED){

			if(AIT_NEXT_LEVEL(context->machine_state)==value){ /* +1 to check if it is next LEVEL */
				xsdlistitem * temp=slim_nil;

				context->machine_state=value;
				context->lastElementStatus=XMLELOPEN;
				temp=AITXMLaddElement(token, in_attr, context->lastElementStatus, context->currentEl);
				if(temp){
					context->currentEl=temp;
					if(context->firstElFlag){
						context->firstElFlag=slim_false;
						context->firstEl=context->currentEl;
					}
				}else{
					context->machine_state=XMLELSTATE_AIT_ERROR;
					context->returnValue=XMLPARSING_NO_MEM;
					context->parserIsActive=slim_false;
					AITXMLparsingDone(context);
					slim_memory_free(token);
					return SLIM_SAXHNDL_E_NOMEM;
				}

				/*SLIM_DP(("OPEN LEVEL %d WITH TOKEN %s", value, token));*/

			}else{
				context->machine_state=XMLELSTATE_AIT_ERROR;
				context->returnValue=XMLPARSING_WRONG_XML_FORMAT;
				context->lastElementStatus=XMLELCLOSED; /* if there is an error there is no point in using text */
				context->parserIsActive=slim_false;
				SLIM_DP(("Open Error %s", token));
				AITXMLparsingDone(context);
				return XMLPARSING_WRONG_XML_FORMAT;
			}

		}else{
			context->lastElementStatus=XMLELCLOSED; /* to avoid copying text from undefined elements */
			/*SLIM_DP(("UNDEFINED: %s", token));*/
		}

		slim_memory_free(token);
	}
	/* Process when an element starts */
	return SLIM_SAXHNDL_E_OK;
}

/*!
Handler for closing tag from AITXML file.
*/
static slim_int
THbbTvXMLContentHandler_EndElement(TXMLContentHandler *in_self,
									slim_split_ss *in_namespaceURI, slim_split_ss *in_localname,
									slim_split_ss *in_qname)
{
	struct UserContext *context =(struct UserContext *)TXMLContentHandler_GetUserData(in_self);
	if(context->machine_state!=XMLELSTATE_AIT_ERROR&&context->parserIsActive){

		slim_int value=0;
		slim_char * token=slim_nil;
		struct UserContext *context =(struct UserContext *)TXMLContentHandler_GetUserData(in_self);

		context->lastElementStatus=XMLELCLOSED; /* if we closed an element we should ignore text */

		token=slim_memory_zeroalloc(sizeof(slim_char)*((in_localname->len)+1));
		if(!token){
			context->machine_state=XMLELSTATE_AIT_ERROR;
			context->returnValue=XMLPARSING_NO_MEM;
			context->parserIsActive=slim_false;
			return SLIM_SAXHNDL_E_NOMEM;
		}

		slim_strncpy(token, in_localname->s,in_localname->len);
		
		value=AITTokenSearch(token, context->machine_state, slim_false);
		
		if(value!=XMLEL_AIT_TOKEN_UNDEFINED){

			if(context->machine_state==value && !context->firstElFlag){ /* firstElFlag means that some other element was open */
			
				xsdlistitem * temp=slim_nil;
				
				temp=AITXMLaddElement(token, slim_nil, context->lastElementStatus, context->currentEl);
				context->machine_state=AIT_PREV_LEVEL(value);

				/*SLIM_DP(("CLOSED LEVEL %d WITH TOKEN %s", value, token));*/

				if(temp){
					context->currentEl=temp;
				}else{
					context->machine_state=XMLELSTATE_AIT_ERROR;
					context->returnValue=XMLPARSING_NO_MEM;
					context->parserIsActive=slim_false;
					AITXMLparsingDone(context);
					return SLIM_SAXHNDL_E_NOMEM;
				}
				if(context->machine_state==XMLELSTATE_AIT_INIT){ /* Since just one applist is allowed*/
					context->parserIsActive=slim_false;
					AITXMLparsingDone(context);
					SLIM_DP(("END PARSING"));

				}
			}else{
				context->machine_state=XMLELSTATE_AIT_ERROR;
				context->parserIsActive=slim_false;
				context->returnValue=XMLPARSING_WRONG_XML_FORMAT;

				AITXMLparsingDone(context);
				SLIM_DP(("Close Error %s", token));
				return SLIM_SAXHNDL_E_NOTFOUND;

			}
		}/*else{
			SLIM_DP(("UNDEFINED: %s", token));
		}*/
		slim_memory_free(token);
	}
	return SLIM_SAXHNDL_E_OK;
}

/*!
Handler for text element from AITXML file.
*/
static slim_int
THbbTvXMLContentHandler_Characters(TXMLContentHandler *in_self,
									slim_char *in_str, slim_int in_off, slim_int in_len )
{
	struct UserContext *context =(struct UserContext *)TXMLContentHandler_GetUserData(in_self);
	/* Process when a string appears */

	if(context->machine_state!=XMLELSTATE_AIT_ERROR && context->lastElementStatus==XMLELOPEN && context->parserIsActive){
		slim_char * token=slim_nil;
		token=slim_memory_zeroalloc(sizeof(slim_char)*(in_len+1));
		
		if(!token){
			context->machine_state=XMLELSTATE_AIT_ERROR;
			context->returnValue=XMLPARSING_NO_MEM;
			context->parserIsActive=slim_false;
			return SLIM_SAXHNDL_E_NOMEM;
		}

		slim_strncpy(token, in_str, in_len);
		if(!AITXMLappendTextToElement(context->currentEl, token)){
			slim_memory_free(token);
			context->machine_state=XMLELSTATE_AIT_ERROR;
			context->returnValue=XMLPARSING_NO_MEM;
			return SLIM_SAXHNDL_E_NOMEM;
		}
		slim_memory_free(token);
	}

	return SLIM_SAXHNDL_E_OK;
}

/* Initializes an instance object */
void
THbbTvXMLContentHandler_Init(THbbTvXMLContentHandler *self,
							  THbbTvXMLContentHandlerClass *in_class, slim_opaque in_userdata)
{
	/* Initializes a base class instance */
	TXMLContentHandler_Init(&self->fBase, &in_class->fBase, in_userdata);
}
/* Initializes a class object */
void
HbbTvXMLContentHandler_Initialize(THbbTvXMLContentHandlerClass *in_class)
{
	/* Initializes a base class */
	XMLContentHandler_Initialize(&in_class->fBase);
	/* Methods overriding*/
	in_class->fBase.fStartElement = THbbTvXMLContentHandler_StartElement;
	in_class->fBase.fEndElement = THbbTvXMLContentHandler_EndElement;
	in_class->fBase.fCharacters = THbbTvXMLContentHandler_Characters;
}

/* Allocates a class object */
THbbTvXMLContentHandlerClass ContentHandlerClass;
TTextXMLReaderClass XMLReaderClass;
TXMLTokenizerClass TokenizerClass;
void
init_classes(void)
{
	/* Initializes a class object of WBXMLTokenResolver concrete class */
	HbbTvXMLContentHandler_Initialize(&ContentHandlerClass);
	/* Initializes a class object of WBXMLTokenizer class used in TextXMLReader */
	XMLTokenizer_Initialize(&TokenizerClass);
	/* Initializes a class object of XMLReader concrete class */
	TextXMLReader_Initialize(&XMLReaderClass, &TokenizerClass);
}

slim_int
parse_xml(slim_vhandle stringhandle, slim_int length, TDVBApplicationInformation ** in_out, slim_int * appCount)
{
	TXMLReaderInput Input;
	slim_char *string;
	slim_int  encoding;
	struct UserContext UserContext_;
	THbbTvXMLContentHandler ContentHandler;
	TTextXMLReader XMLReader;
	

	string = slim_vhandle_lock(stringhandle);

	encoding = SLIM_CHARSET_UTF_8;

	/* init */
	UserContext_.machine_state=XMLELSTATE_AIT_INIT;
	UserContext_.firstElFlag=slim_true;
	UserContext_.currentEl=slim_nil;
	UserContext_.parserIsActive=slim_true;
	UserContext_.firstEl=slim_nil;
	UserContext_.applist=slim_nil;
	UserContext_.lastElementStatus=XMLELCLOSED;

	/* Initializes an instance object of XMLContentHandler concrete class */
	THbbTvXMLContentHandler_Init(&ContentHandler, &ContentHandlerClass,
		(slim_opaque)&UserContext_);
	/* Initializes an instance object of XMLReader concrete class */
	TTextXMLReader_Init(&XMLReader, &XMLReaderClass,
		(slim_opaque)&UserContext_);
	/* Registers XMLContentHandler to XMLReader */
	TXMLReader_SetContentHandler(&XMLReader.fBase, &ContentHandler.fBase);
	/* Assumes that the external string data is read into the string, and that the
	data length and Charset are specified for length and encoding respectively */
	/* Initializes an XMLReaderInput object */
	TXMLReaderInput_Initialize(&Input, string, length, encoding,
		slim_true);
	/* Calls the Parse method */
	switch(TXMLReader_Parse(&XMLReader.fBase, &Input, SLIM_INT_MAX)){
	case SLIM_READER_E_OK:
	case SLIM_READER_E_EOF:
		/* Successful termination */
		break;
	case SLIM_READER_E_NOMEM:
		/* Insufficient memory */
		break;
	case SLIM_READER_E_WOULDBLOCK:
		/* The case where there it is still retaining data to process */
		break;
	case SLIM_READER_E_GENERIC:
	default:
		/* Other errors */
		break;
	}

	slim_vhandle_unlock(stringhandle);
	*in_out=UserContext_.applist;
	*appCount=UserContext_.app_count;
	/* Discards the XMLReaderInput object */
	TXMLReaderInput_Finalize(&Input);
	/* Discards the instance of XMLReader concrete class */
	TXMLReader_Tidy(&XMLReader.fBase);
	/* Discards the instance of XMLContentHandler concrete class */
	TXMLContentHandler_Tidy((TXMLContentHandler*)&ContentHandler);
	return UserContext_.returnValue;
}

void
finalize_classes(void)
{
	/* Discards the class object of XMLContentHandler concrete class */
	TextXMLReader_Finalize(&XMLReaderClass);
	/* Discards the class object of WBXMLTokenizer class */
	XMLTokenizer_Finalize(&TokenizerClass);
	/* Discards the class object of XMLContentHandler concrete class */
	XMLContentHandler_Finalize((TXMLContentHandlerClass*)&ContentHandlerClass);
}

slim_int parse_xmlfile (slim_vhandle stringhandle, slim_int length, TDVBApplicationInformation ** in_out, slim_int * appCount)
{
	TDVBApplicationInformation** temp = in_out;
	slim_int tempCount;
	slim_int returnValue;
	init_classes();

	returnValue=parse_xml(stringhandle, length, temp, &tempCount);
	*appCount=tempCount;
	finalize_classes();
	return returnValue;
}

#endif
