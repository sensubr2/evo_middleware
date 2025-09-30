#ifndef IVG_RM
#define IVG_RM

#ifdef __cplusplus
extern "C" {
#endif


/*resource types */
enum{
	
	IVG_INTERNAL_NAME_SERVER,
	IVG_CONFIG_OBJECT,
	IVG_NO_RESOURCE
};

#define IVG_CONFIG_OBJECT_PREFIX               "IVG"
#define IVG_INTERNAL_NAME_SERVER_PREFIX       "INS"
#define IVG_INTERNAL_NAME_SERVER_NP_TYPE       "iVGNP"
#define IVG_INTERNAL_NAME_SERVER_SSF_TYPE      "iVGSSF"

/* examples of the supported URI:
----CONFIG OBJECT QUERIES----
1. "IVG:\my_uri" 
    will search ICO object for URI descriptor (IVG_URI_DESC_TAG) 
    or ECM descriptor (IVG_IECM_EXT_DESC_TAG,IVG_IECM_BINDING_DESC_TAG)  with URI "my_uri" 
    and return its payload
2. "IVG:\my_uri&version" 
    will search ICO object for ECM descriptor (IVG_IECM_EXT_DESC_TAG,IVG_IECM_BINDING_DESC_TAG)  
    with URI "my_uri" 
    and return it's version
3. "IVG:\my_uri?component_id=2" 
    will search ICO object for ECM descriptor (IVG_IECM_EXT_DESC_TAG,IVG_IECM_BINDING_DESC_TAG)  
    with URI "my_uri" and component_id equal 2
    and return its payload
4.  "IVG:\my_uri?component_id=2&version" 
    will search ICO object for ECM descriptor (IVG_IECM_EXT_DESC_TAG,IVG_IECM_BINDING_DESC_TAG)  
    with URI "my_uri" and component_id equal 2
    and return it's version

----INTERNAL NAME SERVER QUERIES----
1. "INS:\iVGNP\16" 
    will query the named parameter for name 16 (0x10) and usage group 2 (IVGSSF)" 
    and return its data
2. "INS:\iVGSSF\media_supported
    will query the ssfapi for a list of media supported for the stb
    it will return an ASCII string, each media type will consist of two characters
    for example, "01020306" means RAM,NVRAM,FLASH,HDD supported.  These enums are defined in ssftypes.h
    the enum value is translated to its ascii representation.
        01 = RAM
        02 = NVRAM
        03 = FLASH
        06 = Hard Disk (HDD)
*/

int iVGN_AttachResource		(int type, char *app_id_desc, char *resource);
int iVGN_DetachResource		(int type, char *app_id_desc);
int iVGN_GetDescriptor		(char *app_id_desc, char desc_tag, int index, char **desc);
int iVGN_GetURIDescriptor	(char *app_id_desc, char *uri, char **desc);
int iVGN_GetURIData			(char *app_id_desc, char *uri, int *length, char *data);



/* known IVG CONFIG OBJECT descriptor tags */
#define IVG_SRP_CERTIFICATE_DESC_TAG		0x20
#define IVG_SSF_CERTIFICATE_DESC_TAG		0x21
#define IVG_SSF_FILE_DESC_TAG				0x22
#define IVG_IECM_BINDING_DESC_TAG			0x23
#define IVG_APPLICATION_PERMISSION_DESC_TAG	0x24
#define IVG_URI_DESC_TAG					0x26
#define IVG_SIGNATURE_DESC_TAG				0x27
#define IVG_IECM_EXT_DESC_TAG				0x28

/* descriptors built by IVG RM */
#define IVG_FECM_PAYLOAD_DESC_TAG			0x70
#define IVG_FECM_REF_DESC_TAG				0x71
#define IVG_FECM_VERSION_DESC_TAG			0x72

/* Return values*/
enum{
    IVG_RM_STATUS_OK,
    IVG_RM_INSUFFICIENT_BUFFER_SIZE,
    IVG_RM_DATA_NOT_FOUND,
    IVG_RM_AMBIGIOUS_URI,
    IVG_RM_INVALID_RESOURCE,
    IVG_RM_INVALID_RESOURCE_TYPE,
    IVG_RM_OUT_OF_RESOURCES,
    IVG_RM_STATUS_FAIL
};

/* these values defined for backward compatibility and are obsolete*/
#define IVG_NP_STATIC_PREFIX       IVG_INTERNAL_NAME_SERVER_PREFIX
#define IVG_NP_DYNAMIC_PREFIX      IVG_CONFIG_OBJECT_PREFIX
#define IVG_NP_STATIC_TYPE         IVG_INTERNAL_NAME_SERVER_NP_TYPE

#define IVG_APPLICATION_SPECIFIC_ITEM IVG_CONFIG_OBJECT
/* end of obsolete declarations*/

#ifdef __cplusplus
}
#endif


#endif

