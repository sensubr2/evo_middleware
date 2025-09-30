#include "vgc_rp.h"
#ifndef IN_ARRAY
#define IN_ARRAY
#endif

#ifndef OUT_ARRAY
#define OUT_ARRAY
#endif

#ifndef IN_OUT_ARRAY
#define IN_OUT_ARRAY
#endif

#ifndef IN
#define IN
#endif

#ifndef IN_OUT
#define IN_OUT
#endif

#ifdef RNC_SPECIAL_STUB_DEFINITIONS
// from ups/inc/vgs_rp.h
typedef enum {
    VGC_CA_SCHEME,
    VGC_DRM_SCHEME                
}VGC_RP_AUTHENTICATION_SCHEME;
VGC_RP_STATUS VGC_RP_BackChannel_IsAuthenticationSchemeSupported (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_SCHEME scheme, uint8_t *is_supported);
VGC_RP_STATUS VGC_RP_BackChannel_SetAuthenticationScheme (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_SCHEME scheme);
#endif

/** @brief Gets the STB id and the chipset unique Id.
 *  @param[out] NUID CAK unique Id.
 *  @param[out] STBID Stb Id.
 *  @retval #NGC_STATUS_OK on success.
 *  @retval #NGC_STATUS_NOT_OK if request fails.
 *  @pre CA Proxy should be initialized.
 *
 */
/*VGC stubs*/
#define VGC_DEFAULT_OBJECT_VALUE (123456)
static int vgc_initialization_count = 0;
static VGC_RP_HANDLE   vgv_handle = 0;
static int set_authentication = 0;

VGC_RP_STATUS VGC_RP_Init(void)
{

	if(vgc_initialization_count!=0)
    {
    }

    vgc_initialization_count = vgc_initialization_count + 1;

    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_Term(void)
{

	if(vgc_initialization_count!=1)
    {
    }

    vgc_initialization_count = vgc_initialization_count - 1;

    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_CreateObject (VGC_RP_HANDLE *obj_handle)
{

	if(vgv_handle!=0)
    {
    }

    set_authentication = 0;
    vgv_handle = VGC_DEFAULT_OBJECT_VALUE;
    *obj_handle = vgv_handle;

    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_DestroyObject (VGC_RP_HANDLE obj_handle)
{

	if(vgv_handle!=VGC_DEFAULT_OBJECT_VALUE)
    {
        return VGC_RP_STATUS_OBJECT_NOT_FOUND;
    }

    set_authentication = 0;
    vgv_handle = 0;

    return VGC_RP_STATUS_OK;
}
#if 0

VGC_RP_STATUS VGC_RP_BackChannel_IsAuthenticationSchemeSupported(VGC_RP_HANDLE					obj_handle,
																 VGC_RP_AUTHENTICATION_SCHEME	scheme,
																 uint8_t						*is_supported)
{

	if(vgv_handle!=VGC_DEFAULT_OBJECT_VALUE)
    {
        return VGC_RP_STATUS_OBJECT_NOT_FOUND;
    }

    if(scheme == VGC_DRM_SCHEME)
        *is_supported = VGC_YES;
    else
        *is_supported = VGC_NO;

    return VGC_RP_STATUS_OK;
}

VGC_RP_STATUS VGC_RP_BackChannel_SetAuthenticationScheme (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_SCHEME scheme)
{


	if(vgv_handle!=VGC_DEFAULT_OBJECT_VALUE)
    {
        return VGC_RP_STATUS_OBJECT_NOT_FOUND;
    }

    if(scheme != VGC_DRM_SCHEME)
        return VGC_RP_STATUS_FAIL;

    set_authentication = 1;

    return VGC_RP_STATUS_OK;
}
#endif
#define OUT
VGC_RP_STATUS VGC_RP_BackChannel_DecryptPackets(VGC_RP_HANDLE           obj_handle,
                                                uint32_t                num_packets,
                                                IN_OUT_ARRAY uint8_t    **packets,
                                                IN_ARRAY uint32_t       *packet_lengths,
                                                IN_ARRAY uint8_t        *security_field,
                                                uint32_t                security_field_size){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_EncryptPackets(VGC_RP_HANDLE           obj_handle,
                                                uint32_t                num_packets,
                                                IN_OUT_ARRAY uint8_t    **packets,
                                                IN_ARRAY uint32_t       *packet_lengths,
                                                OUT_ARRAY uint8_t       *security_field,
                                                uint32_t                *security_field_size) { exit(0); }

VGC_RP_STATUS VGC_RP_BackChannel_EstablishCommunicationSession (VGC_RP_HANDLE obj_handle, IN_ARRAY uint8_t *desc_list, uint32_t desc_list_size){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_GetCommunicationSessionURL (VGC_RP_HANDLE obj_handle,OUT_ARRAY uint8_t *url_buffer, uint32_t *url_buffer_size){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_GetItemsFromSecurityField(VGC_RP_HANDLE obj_handle,
                                                IN_ARRAY uint8_t        *security_field,
                                                uint32_t                security_field_size,
                                                IN_OUT_ARRAY uint32_t   *num_items,
                                                OUT_ARRAY uint8_t       **items,
                                                IN_OUT_ARRAY uint32_t   *item_lengths){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_GetPropertyValue (VGC_RP_HANDLE obj_handle, uint32_t property_id, OUT uint32_t *property_value){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_GetSecurityFieldFromItems (VGC_RP_HANDLE obj_handle,
                                              uint32_t                  num_items,
                                              IN_ARRAY uint8_t          **items,
                                              IN_ARRAY uint32_t         *item_lengths,
                                              OUT_ARRAY uint8_t         *security_field,
                                              uint32_t                  *security_field_size){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_SetAuthenticationScheme (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_SCHEME scheme){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_SetAuthenticationType (VGC_RP_HANDLE obj_handle, VGC_RP_AUTHENTICATION_TYPE authentication){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_SetClientNotify (VGC_RP_HANDLE obj_handle, VGC_RP_ClientNotify *pNotify){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_SetEncryptionType (VGC_RP_HANDLE obj_handle, VGC_RP_ENCRYPTION_TYPE encryption){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_SetSignatureType (VGC_RP_HANDLE obj_handle, VGC_RP_SIGNATURE_TYPE signature){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_SignPackets (VGC_RP_HANDLE         obj_handle,
                                              uint32_t              num_packets,
                                              IN_OUT_ARRAY uint8_t  **packets,
                                              IN_ARRAY uint32_t     *packet_lengths,
                                              OUT_ARRAY uint8_t     *security_field,
                                              uint32_t              *security_field_size){ exit(0); }
VGC_RP_STATUS VGC_RP_BackChannel_SignPacket(VGC_RP_HANDLE			obj_handle,
											uint32_t				num_packets,
											IN_OUT_ARRAY uint8_t	**packets,
											IN_ARRAY uint32_t		*packet_lengths,
											OUT_ARRAY uint8_t		*security_field)
{
	return VGC_RP_STATUS_FAIL;
}
VGC_RP_STATUS VGC_RP_BackChannel_EncryptPacket(VGC_RP_HANDLE		obj_handle,
											   uint32_t				num_packets,
											   IN_OUT_ARRAY uint8_t	**packets,
											   IN_ARRAY uint32_t	*packet_lengths,
											   OUT_ARRAY uint8_t	*security_field)
{
	return VGC_RP_STATUS_FAIL;
}
VGC_RP_STATUS VGC_RP_BackChannel_CheckPacketSignature(VGC_RP_HANDLE			obj_handle,
													  uint32_t				num_packets,
													  IN_OUT_ARRAY uint8_t	**packets,
													  IN_ARRAY uint32_t		*packet_lengths,
													  IN_ARRAY uint8_t		*security_field)
{
	return VGC_RP_STATUS_FAIL;
}
VGC_RP_STATUS VGC_RP_BackChannel_SetApplicationId(VGC_RP_HANDLE		obj_handle,
												  IN VGC_RP_APP_ID	*application_id)
{
	return VGC_RP_STATUS_FAIL;
}
VGC_RP_STATUS VGC_RP_BackChannel_NetworkResponseToChallenge(VGC_RP_HANDLE		obj_handle,
															IN_ARRAY uint8_t	*challenge,
															uint32_t			challenge_size,
															OUT_ARRAY uint8_t	*response,
															IN_OUT uint32_t		*response_size,
															OUT_ARRAY uint8_t	*peer_name)
{
	return VGC_RP_STATUS_FAIL;
}

VGC_RP_STATUS VGC_RP_BackChannel_DecryptPacket(VGC_RP_HANDLE           obj_handle,
											   uint32_t                num_packets,
											   IN_OUT_ARRAY uint8_t    **packets,
											   IN_ARRAY uint32_t       *packet_lengths,
											   IN_ARRAY uint8_t        *security_field)
{
	return VGC_RP_STATUS_FAIL;
}

VGC_RP_STATUS VGC_RP_BackChannel_SetDigestInfo (VGC_RP_HANDLE obj_handle,  uint32_t type,  IN_ARRAY uint8_t *data, uint32_t data_size)
{
	return VGC_RP_STATUS_FAIL;
}

