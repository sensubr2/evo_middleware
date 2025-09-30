#ifndef _OIPFPEER_PARENTALCONTROL_H_
#define _OIPFPEER_PARENTALCONTROL_H_

#ifdef SLIM_CONFIG_USE_HBBTV

#ifdef __cplusplus
extern "C"
{
#endif

/*!
\addtogroup oipfParentalControl
@{
*/

/*!
Enumeration for possible results of operations that require a PIN parameter, as specified in 7.3.2.2 of [OIPF], "setParentalControlPin".
*/
typedef enum OIPFParentalControlPINResult_ {
	OIPF_PARENTALCONTROL_PINRESULT_CORRECT = 0,
	OIPF_PARENTALCONTROL_PINRESULT_INCORRECT = 1,
	OIPF_PARENTALCONTROL_PINRESULT_LOCKED = 2
} OIPFParentalControlPINResult;


/*! 
Equivalent to 7.3.2.2 of [OIPF] "setParentalControlPIN". This peer function is called when an HbbTV application requests to change the system PIN.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfConfiguration in this case
\param in_oldPcPIN the old parental control PIN that is use to authorize the change
\param in_newPcPIN the new parantal control PIN that is to be set

\return success of the operation, one of \ref OIPFParentalControlPINResult
*/
OIPFParentalControlPINResult OIPFConfiguration_SetParentalControlPINPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_oldPcPIN, slim_char *in_newPcPIN);

/*!
Equivalent to 7.3.2.2 of [OIPF] "setParentalControlPINEnable". This peer function is called when an HbbTV application requests to enable or disable the parental control PIN.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfConfiguration in this case
\param in_enable flag to indicate whether PIN should be enabled (slim_true) or disabled (slim_false)
\param in_PcPIN parental control pin to authorize changing the setting
*/
OIPFParentalControlPINResult OIPFConfiguration_EnablePcPINPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_bool in_enable, slim_char *in_PcPIN);

/*!
Equivalent to 7.3.2.2 of [OIPF] "getParentalControlPINEnable". This peer functions is called when an HbbTV application requests the system wide status of the PIN protection.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfConfiguration in this case

\return status of PIN protection, slim_true for enabled
*/
slim_bool OIPFConfiguration_GetPcPINEnabledPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance);

/*! Retrieves the PIN entry locked status of the platform.
Corresponds to property isPINEntryLocked of OIPF Configuration, as defined in 7.3.2.1 [OIPF]

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfConfiguration in this case

\return status of PIN protection, slim_true for enabled, slim_false for not locked or unimplemented
*/
slim_bool OIPFConfiguration_GetPINEntryLockedPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance);

/*!
Equivalent to 7.3.2.2 to [OIPF] unlockWithParentalControlPIN. 
This peer function is called when an HbbTV application requires to unlock a Channel.

The unlocked object is specified by a platform unique ID for a Download, a Channel, a Recording - any object that can be locked by the parental rating mechanism.
The platform unique id denoting the specific object is the same ID that is used to retrieve the properties of such object, e.g. \ref OIPFDownload_GetPropertyForIDPeer, \ref OIPFProgramme_GetPropertyForIDPeer etc.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfConfiguration in this case
\param in_id the platform unique id of the target object to be unlocked
\param in_PcPIN the Parental Control PIN used for unlocking
\param in_duration period of time in seconds for which the channel should stay unlocked

\return unlock result, as one value of \ref OIPFParentalControlPINResult
*/
OIPFParentalControlPINResult OIPFConfiguration_UnlockWithParentalControlPINPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_id, slim_char* in_PcPIN, slim_int in_duration);

/*!
Equivalent to 7.3.2.2 of [OIPF] "verifyParentalControlPIN". This peer function is called when an HbbTV application wants to test whether a specified string is in fact the same as the system's parental Control PIN.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfConfiguration in this case
\param in_PcPIN the PIN to be verified

\return result of the verification, one of OIPFParentalControlPINResult
*/
OIPFParentalControlPINResult OIPFConfiguration_VerifyPcPINPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_PcPIN);

/*!
Equivalent to 7.3.2.2 of [OIPF] "setBlockUnrated". 
This peer function is called when the HbbTV application requests to set all unrated programmes to be blocked.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfConfiguration in this case
\param in_PcPIN the PIN to be verified
\param in_blocked boolean which indicates whether the programmes should be blocked, slim_true for blocking, slim_false for unblocking

\return result of the configuration change, one of OIPFParentalControlPINResult
*/
OIPFParentalControlPINResult OIPFConfiguration_SetBlockUnratedPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_PcPIN, slim_bool in_blocked);

/*!
Equivalent to 7.3.2.2 of [OIPF] "getBlockUnrated". This peer function is called when an HbbTV application requests the blocked/unblocked status of unrated programmes.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfConfiguration in this case

\return slim_true if programmes are blocked, slim_false otherwise
*/
slim_bool OIPFConfiguration_GetBlockUnratedPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance);


/*!
This function is part of the peer calls for implementing the parentalRatingSchemes property of oipfParentalControlManager.
Corresponds to 7.9.1.1 of [OIPF].

It is called when an HbbTV application tries to read this parentalRatingSchemes property. First, 
the number of parental rating schemes is requested by calling this function, which returns say n, 
then \ref OIPFParentalRatingSchemeCollection_GetRatingSchemeNameForIndexPeer will be called n times for each rating scheme, i.e with an index from 0 to n-1.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfParentalControlManager in this case

\return the number of parental rating schemes available on the platform.
*/
slim_int OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance);

/*! 
This function is part of the peer calls for implementing the parentalRatingSchemes property of oipfParentalControlManager.
Corresponds to 7.9.1.1 of [OIPF].

It is called for each scheme available on the platform, as returned by \ref OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeer.
The out_name parameter returns the unique name for the rating denoted by the index. Properties of the rating scheme will then be retrieved by
calling \ref OIPFParentalRatingScheme_GetPropertyForNamePeer.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfParentalControlManager in this case
\param in_index index of the parental rating scheme from 0 to what was returned by \ref OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeer
\param out_name unique name of the parentalRating scheme as defined by 7.9.2.1 of [OIPF]. OIPFStrings need to be allocated by \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occurs
*/
slim_int OIPFParentalRatingSchemeCollection_GetRatingSchemeNameForIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_int in_index, OIPFString* out_name);

/*! 
Verifies whether a rating by the specified name exists on the platform. 
Corresponds to 7.9.3.2 of [OIPF] getParentalRatingScheme(). 
The browser calls this function when the getParentalRatingScheme() function is called by the HbbTV application.
It allows the browser to create an ParentalRatingScheme instance by name, and query for its properties through 
\ref OIPFParentalRatingScheme_GetPropertyForNamePeer.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfParentalControlManager in this case
\param in_name name of the parental rating scheme to be checked for existence

\return slim_true if name is valid, or slim_false otherwise
*/
slim_bool OIPFParentalRatingSchemeCollection_VerifyRatingSchemeNamePeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_name);


/*!
Queries properties length and threshold of a ParentalRatingScheme.
Corresponds to 7.9.2.1 of [OIPF].

The platform needs to fill the value identified by OIPFParentalRatingSchemePropertyEnum into the inout_property structure, whose 
uTOIPFParentalRatingSchemeProperty field is zero initialized by the browser before passing it to the platform.

When the browser queries for length, the platform puts the integer length (i.e. number of ParentalRatings) of the ParentalRatingScheme into the 
fPropertyOutValue of inout_property.

When the browser queries for length in order to retrieve the number of parental ratings, the platform is required to put the string representation
of a parental rating, as defined in 7.9.2.2 of [OIPF] into the fItem field of fPropertyOutValue of of inout_property. 
The OIPFString fItem needs to be allocated by using \ref OIPF_AllocateString.

The item() and iconUri() functions of the ParentalRatingScheme are implemented by calls to
\ref OIPFParentalRatingScheme_GetValueByKeyForNamePeer and 
specifying a ParentalRatingScheme name and an index from 0 to the property length minus 1.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfParentalControlManager in this case
\param in_name unique name of a ParentalRatingScheme as defined by the name property in 7.9.2.1 of [OIPF]
\param inout_property data exchange structure, the fPropertyType identifies the 
properties to be retrieved (one of \ref OIPFParentalRatingSchemePropertyEnum), 
the requested information is to be filled into fPropertyValue (which is zero initialized by the browser). 
When retrieving the threshold property of ParentalRatingScheme (using key PARENTALRATINGSCHEME_PROPERTY_THRESHOLD_PARENTALRATINGID), the platform needs to allocate a ParentalRatingId 
that can be used as the in_ratingid argument to \ref OIPFParentalRating_GetPropertyForIDPeer for retrieving the properties of that 
threshold rating.

\return SLIM_E_OK if the platform was able to fill in the requested information, SLIM_E_GENERIC on error
*/
slim_int OIPFParentalRatingScheme_GetPropertyForNamePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_name, TOIPFParentalRatingSchemeProperty *inout_property);

/*!
Combined peer function to realize item(), iconURI() and indexOf() functions of ParentalRatingScheme as defined in 7.9.2.2 [OIPF].

The browser calls this functions in the following situations using the arguments described below:
<ol>
<li>For the item() function:
<ul>
<li>The browser uses PARENTALRATINGSCHEMEITEM_ITEM_BYINDEX for the fPropertyType of inout_property</li>
<li>The browser puts the requested item's index into the fIndex field of fPropertyInValue, 
i.e. 0 - length property of ParentalRatingScheme as retrieved through \ref OIPFParentalRatingScheme_GetPropertyForNamePeer</li>
<li>The browser expects the platform to put the string representation of the ParentalRating into the fItem field of fPropertyOutValue, 
this OIPFString needs to be allocated through \ref OIPF_AllocateString</li>
</ul>
</li>
<li>For the iconURI() function:
<ul>
<li>The browser uses PARENTALRATINGSCHEMEITEM_ICONURI_BYINDEX for the fPropertyType of inout_property</li>
<li>The browser puts the requested item's index into the fIndex field of fPropertyInValue, 
i.e. 0 - length property of ParentalRatingScheme as retrieved through \ref OIPFParentalRatingScheme_GetPropertyForNamePeer</li>
<li>The browser expects the platform to put the icon URI into the fIconURI field of fPropertyOutValue, 
this OIPFString needs to be allocated through \ref OIPF_AllocateString</li>
</ul>
</li>
<li>For the indexOf() function:
<ul>
<li>The browser uses PARENTALRATINGSCHEMEITEM_INDEXOFRATINGVALUE for the fPropertyType of inout_property</li>
<li>The browser puts the requested item's name into the fRatingValue field of fPropertyInValue, 
i.e. a rating value as returned by the item() function of ParentalRatingScheme
<li>The browser expects the platform to put the corresponding index value into the fIndexOf field of fPropertyOutValue
</ul>
</li>
</ol>

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfParentalControlManager in this case
\param in_name unique name of the ParentalRatingScheme
\param inout_property two way data exchange structure, that indicates which function's return value is to be retrieved and reserves space for the corresponding return value. 


\return SLIM_E_OK if property was successfully placed into fPropertyOutValue, SLIM_E_GENERIC otherwise
*/
slim_int OIPFParentalRatingScheme_GetValueByKeyForNamePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_name, TOIPFParentalRatingSchemeItemProperty *inout_property);

/*! Retrieves the number of items in a ParentalRatingCollection.
Corresponds to the length property of a ParentalRatingCollection as defined in 7.9.5.1 of [OIPF].

The in_id parameter needs to be a unique ID generated by the platform when - for example - the parentalRatings 
property of a Download, or the parentalRating property of a Programme is retrieved. See \ref OIPFDownload_GetPropertyForIDPeer and \ref OIPFProgramme_GetPropertyForIDPeer for details on how these properties are retrieved.

After the number of ParentalRatings is retrieved, and - say - n was returned, the browser calls 
\ref OIPFParentalRatingCollection_GetRatingForIDIndexPeer n times.

\see OIPFDownload_GetPropertyForIDPeer
\see OIPFProgramme_GetPropertyForIDPeer

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfParentalControlManager in this case
\param in_id platform-unique id of a ParentalRatingCollection

\return the number of parental ratings for the specified ParentalRatingCollection
*/
slim_int OIPFParentalRatingCollection_GetNumRatingsForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_id);


/*! Adds another parental rating to the ParentalRatingCollection specified by in_id.
Corresponds to function addParentalRating as defined in 7.9.5.2 of [OIPF].

This function needs to be implemented if PVR functionality is supported, see Annex A.1 of [HbbTV] section Parental access control APIs.
If the integrator choses not to implement this function, a stub needs to be provided that return SLIM_E_NOTSUPPORTED

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfParentalControlManager in this case
\param in_id platform-unique id of a ParentalRatingCollection
\param in_scheme the scheme of the rating, as defined in function addParentalRating as defined in 7.9.5.2 of [OIPF]
\param in_name the name of the rating, as defined in function addParentalRating as defined in 7.9.5.2 of [OIPF]
\param in_value the value of the rating as integer, as defined in function addParentalRating as defined in 7.9.5.2 of [OIPF]
\param in_labels the labels of the rating, as defined in function addParentalRating as defined in 7.9.5.2 of [OIPF]
\param in_region the region code for this rating, as defined in function addParentalRating as defined in 7.9.5.2 of [OIPF], slim_nil if not specified

\return SLIM_E_OK if rating was added successfully, SLIM_E_GENERIC on failure, SLIM_E_NOTSUPPORTED if not implemented
*/
slim_int OIPFParentalRatingCollection_AddRatingForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_id, slim_char* in_scheme, slim_char* in_name, slim_int in_value, slim_int in_labels, slim_char *in_region);

/*! Retrieves the platform-unique id for a ParentalRating that is part of a ParentalRating collection. 
This function is called n times where n is the number of ratings in a ParentalRatingCollection as retrieved by 
\ref OIPFParentalRatingCollection_GetNumRatingsForIDPeer.
Corresponds to the item function as defined in 7.9.5.2 of [OIPF].

The in_collectionid parameter needs to be a unique ID generated by the platform when - for example - the parentalRatings 
property of a Download, or the parentalRating property of a Programme is retrieved. See \ref OIPFDownload_GetPropertyForIDPeer and \ref OIPFProgramme_GetPropertyForIDPeer for details on how these properties are retrieved.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfParentalControlManager in this case
\param in_index index of the parental rating scheme from 0 to what was returned by \ref OIPFParentalRatingCollection_GetNumRatingsForIDPeer
\param in_id platform-unique id of a ParentalRatingCollection
\param out_id identifier containing a unique id for the ParentalRating that is part of this ParentalRatingCollection, this identifier will be used by querying properties of a ParentalRating, see \ref OIPFParentalRating_GetPropertyForIDPeer

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occurs
*/
slim_int OIPFParentalRatingCollection_GetRatingForIDIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_int in_index, slim_char* in_id, OIPFString *out_id);

/*!
Asks the platform to fill in property information of the ParentalRating specified by the parameter in_ratingId
The channel structure is zero initialized, platform only needs to fill relevant values.
Corresponds to 7.9.4.1 (Properties of ParentalRaing) of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - download manager in this case
\param in_ratingid an ID as returned by \ref OIPFParentalRatingCollection_GetRatingForIDIndexPeer
\param inout_property pointer to a \ref TOIPFParentalRatingProperty that is to be filled, fPropertyType indicates which property value is requested, 
requested value to be placed in fPropertyValue, prepare OIPFString members with \ref OIPF_AllocateString

\return SLIM_E_OK if info was successfully filled, or SLIM_E_GENERIC on error
*/
slim_int OIPFParentalRating_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ratingid, TOIPFParentalRatingProperty *inout_property);

/*!@}*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /*SLIM_CONFIG_USE_HBBTV*/
#endif /* _OIPFPEER_PARENTALCONTROL_H_ */
