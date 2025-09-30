#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>


#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>
#include <libwww/dom/private/oipf_application_manager_private.h>
#include <libwww/dom/slim_dom_ext_framework.h>

#include <slim/private/token/xmlaittel.h>


typedef struct xmlparserstackitem_
{
	slim_int tkid;
	slim_int count; /* how many same items on this level did we encounter (maxOccurs must be > 1 to allow this) */
	slim_int state; /* stack item-dependent state, within the above enum ranges identified per tkid */
} xmlparserstackitem; 

typedef void* (*lookupmethod) (slim_char *in_s, slim_int in_slen);

#define XMLELSTATE__NONE 0 

enum xmlelstate_ait_enum {
	XMLELSTATE_AIT__INIT,
	XMLELSTATE_AIT_APPLIST,
	XMLELSTATE_AIT__DONE
};

enum xmlelstate_ait_applist_enum {
	XMLELSTATE_AIT_APPLIST__INIT,
	XMLELSTATE_AIT_APPLIST_APPLICATION,
	XMLELSTATE_AIT_APPLIST__DONE
};

enum xmlelstate_ait_app_enum {
	XMLELSTATE_AIT_APPLICATION__INIT,
	XMLELSTATE_AIT_APPLICATION_NAME,
	XMLELSTATE_AIT_APPLICATION_IDENTIFIER,
	XMLELSTATE_AIT_APPLICATION_DESCRIPTOR,
	XMLELSTATE_AIT_APPLICATION_SPECIFIC_DESCRIPTOR,
	XMLELSTATE_AIT_APPLICATION_USAGE_DESCRIPTOR,
	XMLELSTATE_AIT_APPLICATION_BOUNDARY,
	XMLELSTATE_AIT_APPLICATION_TRANSPORT,
	XMLELSTATE_AIT_APPLICATION_LOCATION,
	XMLELSTATE_AIT_APPLICATION__DONE
};

typedef enum xmlelementtype_ {
	XMLELEMENTTYPE_SIMPLE,
	XMLELEMENTTYPE_SEQUENCE,
	XMLELEMENTTYPE_CHOICE
} xmlelementtype;

typedef struct xsdstackitem_ xsdstackitem;

struct xsdstackitem_
{
	slim_short tkid;
	slim_byte currentstackstateuponstart; 
	slim_byte childstackstateuponfinding; /* does not matter for XMLELEMENTTYPE_SIMPLE */
	slim_byte currentstackstateuponend; 
	slim_byte elementtype; /*xmlelementtype*/
	slim_byte childelementscount;
	const xsdstackitem* childelements;
};

typedef struct xsdsubstack_ xsdsubstack;

struct xsdsubstack_
{
	lookupmethod lum;
	slim_byte subelementscount;
	const xsdstackitem* subelements;
};

typedef struct xsdschema_
{
	slim_byte stackdepth;
	slim_byte elementscount;
	const xsdstackitem* elements;
} xsdschema;

#define STACKARRAY(arr) ((slim_byte) SLIM_ARRAYSIZE(arr)), arr

SLIM_ROM xsdstackitem schemaelementlevel_application [] = {
	{	SLIM_TKID_XMLAITTEL_appName, XMLELSTATE_AIT_APPLICATION_NAME, 
		XMLELSTATE__NONE, XMLELEMENTTYPE_SIMPLE, XMLELSTATE_AIT_APPLICATION_NAME,
		0, slim_nil },
	{	SLIM_TKID_XMLAITTEL_applicationIdentifier, XMLELSTATE_AIT_APPLICATION_IDENTIFIER,
		XMLELSTATE__NONE, XMLELEMENTTYPE_SIMPLE, XMLELSTATE_AIT_APPLICATION_IDENTIFIER,
		0, slim_nil },
	{	SLIM_TKID_XMLAITTEL_applicationDescriptor, XMLELSTATE_AIT_APPLICATION_DESCRIPTOR,
		XMLELSTATE__NONE, XMLELEMENTTYPE_SIMPLE, XMLELSTATE_AIT_APPLICATION_DESCRIPTOR,
		0, slim_nil },
	{	SLIM_TKID_XMLAITTEL_applicationSpecificDescriptor, XMLELSTATE_AIT_APPLICATION_SPECIFIC_DESCRIPTOR,
		XMLELSTATE__NONE, XMLELEMENTTYPE_SIMPLE, XMLELSTATE_AIT_APPLICATION_SPECIFIC_DESCRIPTOR,
		0, slim_nil },
	{	SLIM_TKID_XMLAITTEL_applicationUsageDescriptor, XMLELSTATE_AIT_APPLICATION_USAGE_DESCRIPTOR,
		XMLELSTATE__NONE, XMLELEMENTTYPE_SIMPLE, XMLELSTATE_AIT_APPLICATION_USAGE_DESCRIPTOR,
		0, slim_nil },
	{	SLIM_TKID_XMLAITTEL_applicationBoundary, XMLELSTATE_AIT_APPLICATION_BOUNDARY,
		XMLELSTATE__NONE, XMLELEMENTTYPE_SIMPLE, XMLELSTATE_AIT_APPLICATION_BOUNDARY,
		0, slim_nil },
	{	SLIM_TKID_XMLAITTEL_applicationTransport, XMLELSTATE_AIT_APPLICATION_TRANSPORT,
		XMLELSTATE__NONE, XMLELEMENTTYPE_SIMPLE, XMLELSTATE_AIT_APPLICATION_TRANSPORT,
		0, slim_nil },
	{	SLIM_TKID_XMLAITTEL_applicationLocation, XMLELSTATE_AIT_APPLICATION_LOCATION,
		XMLELSTATE__NONE, XMLELEMENTTYPE_SIMPLE, XMLELSTATE_AIT_APPLICATION_LOCATION,
		0, slim_nil },
};

SLIM_ROM xsdsubstack schemasubstack_application = {
	(lookupmethod)AITXMLElementInfo_CaseFindSS, STACKARRAY(schemaelementlevel_application) };

SLIM_ROM xsdstackitem schemastacklevel_applist [] = {
	{	SLIM_TKID_XMLAITTEL_application, XMLELSTATE_AIT_APPLIST_APPLICATION, XMLELSTATE_AIT_APPLICATION__INIT,
		XMLELEMENTTYPE_SEQUENCE, XMLELSTATE_AIT_APPLIST_APPLICATION, STACKARRAY(schemaelementlevel_application) }
};

SLIM_ROM xsdsubstack schemasubstack_applist = {
	(lookupmethod)AITXMLElementInfo_CaseFindSS, STACKARRAY(schemastacklevel_applist) };

SLIM_ROM xsdstackitem schemastacklevel_root [] = {
	{	SLIM_TKID_XMLAITTEL_applicationList, XMLELSTATE_AIT_APPLIST, XMLELSTATE_AIT_APPLIST__INIT,
		XMLELEMENTTYPE_SIMPLE, XMLELSTATE_AIT_APPLIST, STACKARRAY(schemastacklevel_applist) }
};

SLIM_ROM xsdsubstack schemasubstack_root = {
	(lookupmethod)AITXMLElementInfo_CaseFindSS, STACKARRAY(schemastacklevel_root) };
	

SLIM_ROM xsdschema schema = {
	3, /* stackdepth */
	STACKARRAY(schemastacklevel_root) 
};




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

struct UserContext {
	slim_int dummy;
};
/* struct UserContext is the context information used in an application */
static slim_int
THbbTvXMLContentHandler_StartElement(TXMLContentHandler *in_self,
									  slim_split_ss *in_namespaceURI, slim_split_ss *in_localname,
									  slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	struct UserContext *context =
		(struct UserContext*)TXMLContentHandler_GetUserData(in_self);
	/* Process when an element starts */
	return SLIM_SAXHNDL_E_OK;
}
static slim_int
THbbTvXMLContentHandler_EndElement(TXMLContentHandler *in_self,
									slim_split_ss *in_namespaceURI, slim_split_ss *in_localname,
									slim_split_ss *in_qname)
{
	struct UserContext *context =
		(struct UserContext *)TXMLContentHandler_GetUserData(in_self);
	/* Process when an element ends */
	return SLIM_SAXHNDL_E_OK;
}
static slim_int
THbbTvXMLContentHandler_Characters(TXMLContentHandler *in_self,
									slim_char *in_str, slim_int in_off, slim_int in_len )
{
	struct UserContext *context =(struct UserContext *)TXMLContentHandler_GetUserData(in_self);
	/* Process when a string appears */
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

void
parse_xml()
{
	slim_char *string;
	slim_int length, encoding;
	struct UserContext UserContext_;
	THbbTvXMLContentHandler ContentHandler;
	TTextXMLReader XMLReader;
	TXMLReaderInput Input;
	slim_int file;
	slim_int filesize;
	slim_handle stringhandle;
	file = slimFileOpenPeer(SLIM_T("z:\\00000051.xml"), SLIM_STREAM_READ);
	if (file == -1)
		return;
	filesize = slimFileSeekPeer(file, 0, SLIM_SEEK_END);
	if (filesize < 0)
	{
		slimFileClosePeer(file);
		return;
	}
	slimFileSeekPeer(file, 0, SLIM_SEEK_SET);
	stringhandle = slim_handle_alloc(filesize);
	if (stringhandle == slim_nil)
	{
		slimFileClosePeer(file);
		return;
	}
	string = slim_handle_lock(stringhandle);

	length = slimFileReadPeer(file, string, filesize);
	if (length != filesize)
	{
		slim_handle_unlock(stringhandle);
		slim_handle_free(stringhandle);
		slimFileClosePeer(file);
		return;

	}
	encoding = SLIM_CHARSET_UTF_8;
	UserContext_.dummy = 456;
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
	slim_handle_unlock(stringhandle);
	slim_handle_free(stringhandle);
	/* Discards the XMLReaderInput object */
	TXMLReaderInput_Finalize(&Input);
	/* Discards the instance of XMLReader concrete class */
	TXMLReader_Tidy(&XMLReader.fBase);
	/* Discards the instance of XMLContentHandler concrete class */
	TXMLContentHandler_Tidy((TXMLContentHandler*)&ContentHandler);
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

void parse_xmlfile (void)
{
	init_classes();
	parse_xml();
	finalize_classes();
}

#endif
