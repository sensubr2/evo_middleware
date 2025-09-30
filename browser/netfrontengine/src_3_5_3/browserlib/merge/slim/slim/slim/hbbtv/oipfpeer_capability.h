#ifndef _OIPFPEER_CAPABILITY_H_
#define _OIPFPEER_CAPABILITY_H_

#ifdef SLIM_CONFIG_USE_HBBTV

#ifdef __cplusplus
extern "C"
{
#endif


/*!
	Check if the OITP support the passed capability.
	Returns true if the OITF supports the passed capability, false otherwise.

	\param in_capability is An OIPF base UI profile string or a UI Profile name fragment string as
	defined in Section 9.2. of OIPF Release 1 Specification Volume 5 - Declarative Application Environment

	\return Valid values are
		- true
		- false
 */
slim_bool HbbTVCapabilities_HasCapabilityCheckPeer(slim_char* in_capability);


/*!
	Get the OITF's capability description as a string using the syntax as an XML Document.

	\param **out_str is the capability description string.
 */
void HbbTVCapabilities_getCapabilitiesXMLStringPeer(slim_char** out_str);

/*!
	free the xml format capability description string.

	\param in_xmlstr is the capability description string.
 */
void HbbTVCapabilities_freeXMLStringPeer(slim_char* in_xmlstr);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /*SLIM_CONFIG_USE_HBBTV*/

#endif /* _OIPFPEER_CAPABILITY_H_ */
