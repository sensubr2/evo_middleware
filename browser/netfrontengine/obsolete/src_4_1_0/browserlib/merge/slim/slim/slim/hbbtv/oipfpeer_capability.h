#ifndef _OIPFPEER_CAPABILITY_H_
#define _OIPFPEER_CAPABILITY_H_

#ifdef __cplusplus
extern "C"
{
#endif

/*!
	\addtogroup oipfCapabilities
	@{
*/

/*!
	Retrieves a string following the XML systax as described in Annex F of [OIPF] without using any namespace definitions. This 
	XML-string is returned by using the parameter out_xmlCapabilities, wich needs to be instantiated by \ref OIPF_AllocateString, 
	just like all \ref OIPFString properties.

	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object, oipfCapabilities in this case
	\param out_xmlCapabilities string following the XML syntax describing the capabilities of the platform

	\return SLIM_E_OK on success, SLIM_E_GENERIC otherwise

	\see Section 7.15.3.1 of [OIPF]
	\see Syntax: Annex F of [OIPF]
 */
slim_int OIPFCapabilities_GetXMLCapabibitiesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_xmlCapabilities);
/*!
	If the platform has possible additional decodes for HD video this property hold their amount. This may vary depending on
	the current usage of system resources and is likely to be changed if an HD video starts. A value greater than 0 does not
	automatically mean that an A/V object may be added in any case.

	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object, oipfCapabilities in this case
	\param out_amountOfDecodes the number of pissible additional decodes for HD video

	\return SLIM_E_OK on success, SLIM_E_GENERIC otherwise

	\see Section A.2.3 of [HbbTV]
 */
slim_int OIPFCapabilities_GetExtraHDVideoDecodesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes);
/*!
	If the platform has possible additional decodes for SD video this property hold their amount. This may vary depending on
	the current usage of system resources and is likely to be changed if a SD video starts. A value greater than 0 does not
	automatically mean that an A/V object may be added in any case.

	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object, oipfCapabilities in this case
	\param out_amountOfDecodes the number of pissible additional decodes for SD video

	\return SLIM_E_OK on success, SLIM_E_GENERIC otherwise

	\see Section A.2.3 of [HbbTV]
 */
slim_int OIPFCapabilities_GetExtraSDVideoDecodesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes);
/*!
	Query the platform to see if it supports a specific capability (profile). The result will be in out_result and may be true or false.

	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object, oipfCapabilities in this case
	\param in_profileName A profile string or a profile fragment string, e.g. "OITF_HD_UIPROF" or "+PVR"
	\param out_result true, if the platform supports the passed capability, false otherwise.

	\return SLIM_E_OK on success, SLIM_E_GENERIC otherwise

	\see Sections 7.15.3.2 and 9.2 of [OIPF]
 */
slim_int OIPFCapabilities_HasCapabilityPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_profileName, slim_bool *out_result);
/*!
	@}
*/


#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* _OIPFPEER_CAPABILITY_H_ */
