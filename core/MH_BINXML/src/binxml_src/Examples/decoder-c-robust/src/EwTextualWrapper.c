/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */

/** XMLWriter.
 *  This implementation of EwDecoderPayloadListener() that creates 
 *  an XML file from the decoder's events.
 */
#include <stdlib.h>
#include <string.h>
#include "EwDecoderPayloadListener.h"
#include "EwTextualWrapper.h"
#include "EwOffsetResolver.h"

/* Standard declaration in the start of an XML file.
   The decoded data is serialized in UTF-8 format. */
#define HEADER "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
/* Prefix mapping declaration. See 'startElement' function.
 */
#define XSI_DECLARATION " xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\""

FILE *fOut;/* in this file the decoded data should be serialized.*/

/* flag 'in-element' indicates that XMLWriter is in mode 'element' - 
	the description of the element tag is not finished, and the attributes and 
	prefix mapping declarations should be interpreted as a part of declaration
	of this element.
 */
static EwByte in_element	=false;
/* flag 'in_attribute' indicates that XMLWriter is in mode 'attribute' - 
 tha data, received in this mode, is interpreted as the value of the attribute.
 */
static EwByte in_attribute	=false;
/* flag 'in_list' indicates that XMLWriter is in mode 'list' - 
 the data, received in this mode, is interpreted as a part of the list of 
 the typed value. */
static EwByte in_list		=false;
static EwByte in_data		=false;

/* Element qualified names stack. These qualified names must be saved 
 * by 'startElement' function until corresponding 'endElement' event is generated.*/
/* In the actual version, number of nested elements is limited to EW_MAX_XML_DEPTH.
 * This is not a restriction of the decoder!
 */
static EwInt string_stack[EW_MAX_XML_DEPTH];
/* the number of actual nested elements.*/
static EwInt string_stack_depth;

static EwChar*	binary;	/* prefix. */

/* Prefix mapping stack */
static EwChar*	prefixs[256];	/* prefix. */
static EwInt	schemaIDs[256]; /* index of the namespace, corresponding to the prefix. */
static int nbMap;				/* number of prefix mappings in the stack. */
/* Temporary variables. */
static int k;					/* index.*/
static EwChar* szQName;			/* qualified name temporary pointer. */
static EwBool bPretty;		/* pretty-print(true)/single line(false) flag*/
/*
char *IntToStr(EwU32 myInt) {
	char *str;
	str = (char*)malloc(16);
	memset(str, 0, 16);
	str[0] = '_' ;
	itoa(myInt, &str[1], 10);;
	return str;
}*/



/** Initializes XML writer with the file where the reconstructed XML data
 * will be serialized.
 */
void XMLWriterInit(FILE *f, EwBool bPrettyPrint) {
	fOut=f;
	in_element=false;
	in_attribute=false;
	string_stack_depth=0;
	bPretty = bPrettyPrint;
}
void ctnr_startFU(EwInt FUIndex, EwDecoderHandler handler, char *szOutputFile){
	char* szOut;
	in_element=false;
	in_attribute=false;
	string_stack_depth=0;

	szOut = (char*)malloc(strlen(szOutputFile) + 20);
	if (FUIndex > 0)
		sprintf(szOut, "%s_FU%d.xml", szOutputFile, FUIndex);
	else
		sprintf(szOut, "%s.xml", szOutputFile);
	fOut = fopen(szOut,"wt");
	free(szOut);

	//fprintf(fOut,HEADER);
}

void ctnr_endFU(EwInt FUIndex, EwDecoderHandler handler){
	fclose(fOut);
}
/** Frees resources allocated by XML Writer.
 */
void XMLWriterRelease() {
}

/** Leaves 'attribute' mode. 
 * Finishes attribute's declaration.
 */
void finishAttribute() {
	if (in_attribute) {
		fprintf(fOut,"\"");
		in_attribute=false;
	}
}

/** Leaves 'element' mode. 
 * Finishes element's opening tag.
 */
void finishElement() {
	finishAttribute();
	if (in_element) {
		fprintf(fOut,">");
		in_element=false;
	}
}

/** Start Payload.
 * The event 'startPayload' indicates that the decoder is starting to decode a new payload. 
 * This function should initialize the output document.
 */
void tw_startPayload(EwDecoderHandler handler) {
	nbMap = 0;
	if(fOut!= NULL)
		fprintf(fOut,HEADER);
	else {
		printf("output not initilised (payload listener.\n");
		exit(-1);
	}
		
}

/** End Payload.
 * The event 'endPayload' indicates that the decoder has finished decoding.
 * In this function you can free all resources, allocated to generate the current document.
 */
void tw_endPayload(EwDecoderHandler handler) {
}

/** Start Element.
 *  Starts writing an opening tag for the new element.
 */
void tw_startElement(EwInt expectedElementNameOffset, EwInt expectedSchemaTypeOffset, 
					EwInt substElementNameOffset, EwInt castSchemaTypeOffset,
					EwInt flags, EwDecoderHandler handler){
	/* New element declaration */
	if (in_element) { finishElement();}

	if (bPretty){
		fprintf(fOut,"\n");
		for (k = 0; k < string_stack_depth; k++)
			fprintf(fOut,"\t");
	}

	fprintf(fOut,"<");
	/* Inserts into the stack of elements the qualified name of the element, and
	 writes it to a file. */
	string_stack[string_stack_depth] = expectedElementNameOffset;
	EwDecoderGetQNameFromOffset(handler, EW_ELEMENT_NAMES, expectedElementNameOffset);
		//IntToStr(expectedElementNameOffset);
	if(string_stack[string_stack_depth])
		fprintf(fOut, EwDecoderGetQNameFromOffset(handler, EW_ELEMENT_NAMES, expectedElementNameOffset));
		//fprintf(fOut, (char*)string_stack[string_stack_depth]);
	string_stack_depth++;
	/* Looks for the new declaration of the prefix mapping, and writes it to the file in the form of an attribute.*/
	for (k = 0; k < nbMap; k++){
		//memcpy(str, "namespacefromindex", 18);
		if (strlen((char*)prefixs[k]) == 0)
			fprintf(fOut, " xmlns=\"%s\"", EwDecoderGetNamespaceNameFromIndex(handler, schemaIDs[k]));
			//fprintf(fOut, " xmlns=\"%s\"", IntToStr(k));
		else
			fprintf(fOut, " xmlns:%s=\"%s\"", prefixs[k], EwDecoderGetNamespaceNameFromIndex(handler, schemaIDs[k]));
			//fprintf(fOut, " xmlns:%s=\"%s\"", IntToStr(k));
		free(prefixs[k]);
	}
	nbMap = 0;

	/* Sets this flag to correctly interpret the data that follows. 
	   See function 'newData'.*/
	in_element=true;
	
	/* if there is a cast of the element type, defines a new attribute 'xs:type' that declares the type. */
	if (castSchemaTypeOffset != EW_NO_CAST){
		fprintf(fOut, " %s", XSI_DECLARATION);
		fprintf(fOut, " xsi:type=\"");
		/* Declares new prefix mapping for the prefix 'xsi'.*/
		//szQName = EwDecoderGetQNameFromOffset(handler, EW_TYPE_NAMES, castSchemaTypeOffset);
		fprintf(fOut, EwDecoderGetQNameFromOffset(handler, EW_TYPE_NAMES, castSchemaTypeOffset));
		//if(szQName)
		//	fprintf(fOut, (char*)szQName);
		//free(szQName);
		fprintf(fOut, "\"");
	}
	
	fflush(fOut);
}

/** End element.
 * Writes a closing tag for the element.
 */
//clean : no need of handler or offsetname resolution
void tw_endElement(EwDecoderHandler handler) {
	finishElement();
	if (bPretty){
		if (!in_data){
			fprintf(fOut,"\n");
			for (k = 1; k < string_stack_depth; k++)
				fprintf(fOut,"\t");
		}
		else
			in_data = false;
	}
	fprintf(fOut,"</");
	/* Gets the qualified name of the current element from the stack,
	 and writes it the file.*/
	string_stack_depth--;
	//if(string_stack[string_stack_depth])
	//	fprintf(fOut,(char*)string_stack[string_stack_depth]);
	fprintf(fOut,EwDecoderGetQNameFromOffset(handler, EW_ELEMENT_NAMES, string_stack[string_stack_depth]));


	/* Releases memory blocks allocated previously by 
	 method EwDecoderGetQNameFromOffset(). See startElement().*/
	//free((char*)string_stack[string_stack_depth]);
	fprintf(fOut, ">");

	fflush(fOut);
	EwDecoderPause(handler);

}

/** New Attribute.
 * This function writes a attribute's name.
 */
void tw_newAttribute(EwInt attributeNameOffset, EwInt schemaTypeOffset, EwDecoderHandler handler) {
	finishAttribute();
	fprintf(fOut," ");
	/* Write the name of the attribute. */
	//szQName = EwDecoderGetQNameFromOffset(handler, EW_ATTRIBUTE_NAMES, attributeNameOffset);
	//if(szQName)
	//	fprintf(fOut, (char*)szQName);
	//free(szQName);
	fprintf(fOut, EwDecoderGetQNameFromOffset(handler, EW_ATTRIBUTE_NAMES, attributeNameOffset));


	fprintf(fOut,"=\"");
	/* Set the flag 'in_attribute' to true to interprete correctly the data in 'newData' event.
	 See newData(). */
	in_attribute=true;

	fflush(fOut);
}

/** New Data.
 * This transferred data can be the content of an element or the value of an attribute.
 * It depends on the previously generated event. 
 * See the events sequence in the BinXML documentation.
 */
void tw_newData(void* pData, EwNativeType eNativeType, EwDecoderHandler handler) {
	int i = 0;
	int iNamespace;
	int iDVBLocatorTextualDescSize;
	/* if the element declaration continues and its attributes declaration is finished,
	 you need to finish element declaration before serialization of the value data. */
	if (in_element&!in_attribute) finishElement();
	in_data = true;
	/* The serialization method depends on the type of data. */
	switch (eNativeType) {
		/* Integer value. */
		case EW_INT:				fprintf(fOut,"%d",*(int *)(pData));	break;
		/* Integer value. */
		case EW_UINT:				fprintf(fOut,"%u",*(unsigned int *)(pData));	break;
		/* Float value. */
		case EW_FLOAT:				fprintf(fOut,"%.8G",*(float *)(pData));	break;
		/* Double value. */
		case EW_DOUBLE:				fprintf(fOut,"%.17G",*(double *)(pData));	break;
		/* Boolean data(true or false). */
		case EW_BOOLEAN:			fprintf(fOut,"%s",(*(EwInt *)(pData))?"true":"false"); break;
		/* Qualified name. */
		case EW_QNAME:
				/* write the prefix */
				iNamespace = *(((unsigned char*)pData) - 1);
				if (iNamespace != 0)
					fprintf(fOut, "%s:", EwDecoderGetPrefixFromNamespaceIndex(handler, iNamespace)); 
				/* no break : write the local name (pData) */
		/* String data encoded in the UTF-8 format. */
		case EW_STRING_UTF8:		
			while(((char*)pData)[i]){
				/*The following characters should be serialized as XML entities. */
				switch(((char*)pData)[i]){
					case '<':
						fprintf(fOut, "&lt;");
						break;
					case '>':
						fprintf(fOut, "&gt;");
						break;
					case '&':
						fprintf(fOut, "&amp;");
						break;
					case '\"':
						fprintf(fOut, "&quot;");
						break;
					case 10:
						if (in_attribute)
							fprintf(fOut, "&#10;");
						else
							fprintf(fOut, "%c", ((char*)pData)[i]);
						break;
					default:
						fprintf(fOut, "%c", ((char*)pData)[i]);
						break;
				}
				i++;
			}
			break;

		/* Binary type is not supported in this version. */
		case EW_BINARY_WITH_LENGTH:	fprintf(fOut,"<Binary>");				break;
		default:					fprintf(fOut,"<Unknown NativeType>");	break;
	}
	if (in_list)
		/* If the data is a part of a list of values, the delimiter ' ' should be inserted. */
		fprintf(fOut," ");
	else{
		if (in_element&in_attribute) 
			/* If the data is a value of an attribute and this value isn't part of the list,
			   finish the attribute declaration. */
			finishAttribute();
	}

	fflush(fOut);
}

/** Start List.
 * The value of an attribute can be represented as a list of values of the same type.
 * To take into consideration this kind of attribute value, the flag 'in-list' is set to true.
 */
void tw_startList(EwInt nbElements, EwInt itemSchemaTypeOffset, EwDecoderHandler handler) {
	in_list = 1;
}

/** End List.
 * This function finishes to process the value of the attribute because all values from the list have
 * been registered.
 */
void tw_endList(EwDecoderHandler handler) {
	finishAttribute();
	in_list = 0;
}

/** Fatal error.
 * The decoding process is terminated with error 'errCode'.
 */
void tw_fatal(EwInt errCode, EwDecoderHandler handler){
	switch(errCode){
		case EW_FATAL_STACK_OVERFLOW:
			printf("Depth of XML document is too large.\n");
			printf("Decoder needs more memory for the stack, but system memory resources are not sufficient.\n");
			printf("Try to provide more memory resources for decoding.\n");
			break;
		case EW_FATAL_STACK_UNDERFLOW:
			printf("Stack control error. Internal decoder error - please contact Expway's technical support.\n");
			break;
		case EW_FATAL_UNKNOWN_COMMAND:
			printf("Unknown operational code.\n");
			printf("Decoder cannot process this command of precompiled schema.\n");
			printf("Decoder is not compatible with this precompiled schema, or the precompiled schema is not correct.\n");
			break;
		case EW_FATAL_UNKNOWN_CODEC:
			printf("Unknown codec. The bitstream contains an unknown data type. \n");
			break;
		case EW_FATAL_UNSUPPORTED_DECODING_MODE:
			printf("Decoder does not support a feature that is required by the precompiled schema.\n");
			printf("Decoder is not compatible with this precompiled schema, or the precompiled schema is not correct.\n");
			break;
		case EW_FATAL_ALL_SCHEMAS_UNKNOWN:
            printf("Init Buffer specifies XML Schemas that are all unknown in the current Precompiled Schema.\n");
            printf("Decoding is not possible, and 'parse' operation is blocked.\n");
			break;
		case EW_FATAL_INVALID_PRECOMPILED_SCHEMA:
			printf("Precompiled schema is not correct, or its version is not valid.\n");
			break;
		default:
			break;
	}
	printf("(Fatal error code : %d)\n", errCode);
}

/** Warning.
 * While decoding, a potentially dangerous operation has been executed. For example, 
 * allocation of memory block. To react to this event apropriately, see the list of possible warnings.
 */
void tw_warning(EwInt errCode, EwDecoderHandler handler){
	switch(errCode){
	case EW_WARNING_MEMORY_NOT_AVAILABLE:
		printf("Not enough memory, string data will be truncated. (Warning code : %d.)\n", errCode);
		break;
	case EW_WARNING_STACK_MEMORY_ALLOCATED:
		printf("Memory reallocation because of high XML depth.(Warning code : %d.)\n", errCode);
		printf("For best performance, you can use EwDecoderSetStackSize() method to start decoding with a bigger maximal XML depth, without reallocation.\n");
		printf("To obtain the current internal stack size, use  EwDecoderGetStackSize().\n");
		break;
	case EW_WARNING_STRING_BUFFER_MEMORY_ALLOCATED:
		printf("Memory reallocation because of a long character string.(Warning code : %d.)\n", errCode);
		printf("For best performance, you can se EwDecoderSetStringBufferSize() method to start decoding with a bigger maximal string length, without reallocation.\n");
		printf("To obtain the current string buffer size, use  EwDecoderGetStringBufferSize().\n");
		break;
	case EW_WARNING_SCHEMA_UNKNOWN:
		printf("Init Buffer specifies XML Schemas that are unknown in the current Precompiled Schema.\n");
        printf("Unknown data will be lost.(Warning code = %d)\n", errCode);
		break;
	case EW_WARNING_PATH_SCHEMA_ID_NOT_RECOGNIZED:
        printf("Current Precompiled Schema does not contain the information needed to decode the current FU context path.\n");
        printf("Decoding this FU is not possible. (Warning code = %d)\n", errCode);
		break;
	default:
		printf("Unknown warning code : %d.\n", errCode);
	}
}

/** Start of prefix mapping.
 * New declared prefix and its namespace are inserted in a stack of prefix mappings to be 
 * declared later in the following element. See the function 'startElement()'.
 */
void tw_startPrefixMapping(EwChar* prefix, EwInt schemaID, EwDecoderHandler handler){
	if (prefix != 0){
		prefixs[nbMap] = (EwChar*)malloc(strlen((char*)prefix) + 1);
		strcpy((char*)prefixs[nbMap], (char*)prefix);
	}
	else{
		prefixs[nbMap] = (EwChar*)malloc(1);
		strcpy((char*)prefixs[nbMap], " ");
	}
	schemaIDs[nbMap] = schemaID;
	nbMap++;
}
/** End prefix mapping.
 */
void tw_endPrefixMapping(EwChar* prefix, EwDecoderHandler handler){
}

/** The structure 'XMLWriter' is a set of function pointers where each function transforms
 * a decoder event to a corresponding part of an XML file. All together, these functions 
 * reconstruct the original XML file in the end of the decoding process.
 */
EwDecoderPayloadListener XMLWriter = {
	&tw_startPayload,
	&tw_endPayload,
	&tw_startElement,
	&tw_endElement,
	&tw_newAttribute,
	&tw_newData,
	&tw_startList,
	&tw_endList,
	&tw_fatal,
	&tw_warning,
	&tw_startPrefixMapping,
	&tw_endPrefixMapping,
};
