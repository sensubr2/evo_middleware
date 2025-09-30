#ifndef _OIPFPEER_DOWNLOAD_H_
#define _OIPFPEER_DOWNLOAD_H_

#include <slim/hbbtv/oipfpeer_types.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*!
\addtogroup oipfDownload
@{
*/

/*! Registers a download by Content Access Descriptor 

(as defined in 7.4.1.1 [OIPF])
Called when the HbbTV application requires to enqueue a download via a previously retrieved content access descriptor.
This function is called only when the CAD was previously retrieved. HbbTV applications may call 
\ref OIPFDownloadTrigger_RegisterDownloadURLPeer with content type application/vnd.oipf.ContentAccessDownload+xml 
to trigger a CAD-controlled download, for which the CAD is to be retrieved first from the specified URL.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadTrigger in this case.
\param in_CADescriptor a buffer containing the content access descriptor
\param in_downloadStart a start date for the download, or 0 if download should start as soon as possible
\param out_downloadID the download id to identify the download when querying the oipfDownloadManager, allocated through \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC if the download could not be registered
*/
slim_int OIPFDownloadTrigger_RegisterDownloadCADPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_CADescriptor, slim_time in_downloadStart, OIPFString *out_downloadID);

/*! Registers a download by specifying a URL

(as defined in 7.4.1.1 [OIPF])
Called when the HbbTV application requires to enqueue a download via URL, either as a direct download
or through downloading a content descriptor first, then queuing for download the content specified in the descriptor. 
The latter is valid if the content type is specified as "application/vnd.oipf.ContentAccessDownload+xml"

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadTrigger in this case.
\param in_URL the URL of the content to be enqueued for download, or in case of in_contentType being "application/vnd.oipf.ContentAccessDownload+xml" an download identifier. In latter case peer may call \ref OIPFDownloadTrigger_RegisterDownloadCADPeer with this.
\param in_contentType the content type identifies the mime type of the content being downloaded. If this type is not being supported by the download manager, this method may return SLIM_E_NOTSUPPORTED. It is possible that the content type is "application/vnd.oipf.ContentAccessDownload+xml", in this case peer should call \ref OIPFDownloadTrigger_RegisterDownloadCADPeer and use param in_URL as in_CADescriptor.
\param in_downloadStart a start date for the download, or 0 if download should start as soon as possible
\param out_downloadID the download id to identify the download when querying the oipfDownloadManager, allocated through \ref OIPF_AllocateString

\return SLIM_E_OK if everything is okay, SLIM_E_NOTSUPPORTED if in_contentType is not supported by platform, or SLIM_E_GENERIC if the download could not be registered
*/
slim_int OIPFDownloadTrigger_RegisterDownloadURLPeer(TOIPFContext in_ctx, 
													 TOIPFInstanceID *in_instance, 
													 slim_char *in_URL, 
													 slim_char *in_contentType, 
													 slim_time in_downloadStart, 
													 OIPFString *out_downloadID);

/*!
Pauses a download, equivalent to 7.4.3.3 "pause" of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadManager in this case.
\param in_downloadid the identifier of the download to be paused

\return slim_false for completed or failed downloads, slim_true when successful.
*/
slim_bool OIPFDownloadManager_PausePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid);

/*!
Resumes a download, equivalent to 7.4.3.3 "resume" of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadManager in this case.
\param in_downloadid the identifier of the download to be resumed

\return slim_false if the download was not paused, slim_true when successful
*/
slim_bool OIPFDownloadManager_ResumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid);

/*!
Removes a download from the DownloadManager.
Corresponds to 7.4.3.3 remove() of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadManager in this case.
\param in_downloadid the identifier of the download to be removed

\return slim_false if the download was not paused, slim_true when successful
*/
slim_bool OIPFDownloadManager_RemovePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid);

/*! Retrieves the number of downloads enqueued in the download manager for the specified ID. 
This function is called when the HbbTV application calls getDownloads. This function is meant to return the number of downloads
for the ID. After that, the browser will call \ref OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeer in a loop from 0 to the value returned, and 
the platform is requested to fill in the download information. This function exists due to the fact the result of getDownloads() can be
a DownloadCollection according to [OIPF].

Corresponds to "getDownloads" of 7.4.3.3 of [OIPF]

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadManager in this case.
\param in_queryid the specified id

\return the number of managed downloads available for the specified id
*/
slim_int OIPFDownloadCollection_GetNumDownloadsForQueryIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_queryid);

/*! Retrieves the unique ID for a download specified by in_index and in_queryid.
OIPFString properties need to be instantiated by \ref OIPF_AllocateString. in_index ranges from zero to the value previously returned by 
\ref OIPFDownloadCollection_GetNumDownloadsForQueryIDPeer minus 1. This function exists due to the fact the result of getDownloads() can be
a DownloadCollection according to [OIPF]. In subsequent operations, a Download object as defined in [OIPF] is referenced by its downloadId.

Corresponds to "getDownloads" of 7.4.3.3 of [OIPF]

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadManager in this case.
\param in_queryid the id specified for the call to getDownloads (see 7.4.3.3 of [OIPF]
\param in_index the index of the download, in the range from 0 to what was returned from \ref OIPFDownloadCollection_GetNumDownloadsForQueryIDPeer minus 1
\param out_downloadid identifier of the download that is retrieved, needs to be allocated by \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occurs
*/
slim_int OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  slim_char *in_queryid, slim_int in_index, OIPFString* out_downloadid);


/*!
Retrieves the number of downloads available for current domain, external domain or all, and a state specification. 
Corresponds to 7.4.3.3 "createFilteredList" of [OIPF].
When an HbbTV application calls createFilteredList, the browser will first call this funciton, 
then \ref OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeer in a loop to retrieve each download's identifier.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadManager in this case.
\param in_domain the domain filter criterion, according to the OIPF specification for createFilteredList
\param in_statesMask a OR'ed list of possible states for the downloads to be returned

\return SLIM_E_OK on success, SLIM_E_GENERIC otherwise
*/
slim_int OIPFDownloadCollection_GetNumFilterMatchesForDomainAndStatesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFDownloadDomainEnum in_domain, slim_int in_statesMask);

/*!
Retrieves a single download by index from a list of downloads that match the filter. 
Corresponds to 7.4.3.3 "createFilteredList" of [OIPF].
When an HbbTV application calls createFilteredList, first \ref OIPFDownloadCollection_GetNumFilterMatchesForDomainAndStatesPeer is called 
to retrieve the number of downloads that match the filter,
then this function is called in a loop to retrieve downloadIds for each single download. 
The index ranges from 0 to the number returned by \ref OIPFDownloadCollection_GetNumFilterMatchesForDomainAndStatesPeer minus 1.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadManager in this case.
\param in_index the index of the download that is to be retrieved from the platform side's list of filter matches
\param in_domain the domain filter criterion, according to the OIPF specification for createFilteredList
\param in_statesMask a OR'ed list of possible states for the downloads to be returned
\param out_downloadid identifier of the download that is to be retrieved, needs to be allocated by \ref OIPF_AllocateString

\return SLIM_E_OK on success, SLIM_E_GENERIC otherwise
*/
slim_int OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index, OIPFDownloadDomainEnum in_domain, slim_int in_statesMask, OIPFString* out_downloadid);


/*!
Asks the platform to fill in property information of the download specified by the parameter in_downloadid.
Corresponds to 7.4.4.1 of [OIPF].

The TOIPFDownloadProperty structure is zero initialized, platform only needs to fill relevant values.
This function is called, whenever a property of a OIPF Download object is accessed.

The drmControl property is retrieved in a two-stage way. First, the number of items in the drmControl collection is retrieved 
by calling this function with DOWNLOAD_PROPERTY_NUM_DRMCONTROLINFO to retrieve the number of items in that collection.
Then the browser will call \ref OIPFDownload_GetDrmControlInformationForIndexPeer to retrieve the drm information for each item.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - download manager in this case
\param in_downloadid download ID as returned by \ref OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeer or \ref OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeer
\param inout_property pointer to a \ref TOIPFDownloadProperty that is to be filled, fPropertyType indicates which property value is requested, 
	prepare OIPFString members with \ref OIPF_AllocateString. When retrieving the DOWNLOAD_PROPERTY_PARENTALRATINGS property, the platform should allocate and fill 
	in an id for a collection of parental ratings that can be used as an argument for  \ref OIPFParentalRatingCollection_GetNumRatingsForIDPeer and \ref OIPFParentalRatingCollection_GetRatingForIDIndexPeer.

\return SLIM_E_OK if inout_property was successfully filled, or SLIM_E_GENERIC on failure
*/
slim_int OIPFDownload_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid, TOIPFDownloadProperty *inout_property);

/*! 
Retrieves a single DRMControlInformation object that is associated with a download. This function is called multiple times, 
depending on how many items are in the drmControl property of the download, see \ref OIPFDownload_GetPropertyForIDPeer.

\ref OIPFString members of the TOIPFDRMControlInfo need to be allocated using \ref OIPF_AllocateString.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - download manager in this case
\param in_downloadid download ID as returned by \ref OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeer or \ref OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeer
\param in_index index of the DRMControlInformation object, from zero to the value retrieved via \ref OIPFDownload_GetPropertyForIDPeer and property type DOWNLOAD_PROPERTY_NUM_DRMCONTROLINFO minus 1
\param out_drmControlInfo a zero-initialized \ref TOIPFDRMControlInfo structure that needs to be filled by the platform, \ref OIPFString members allocated through \ref OIPF_AllocateString.

  \return SLIM_E_OK if out_drmControlInfo was successfully filled, or SLIM_E_GENERIC on failure
*/
slim_int OIPFDownload_GetDrmControlInformationForIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid, slim_int in_index, TOIPFDRMControlInfo *out_drmControlInfo);

/*!
Retrieves the DiscInfo information according to 7.4.3.2 of [OIPF]
The \ref TOIPFDiscInfoProperty is zero initialized except carrying a OIPFDiscInfoPropertyEnum member 
that identifies the property to be retrieved. Platform only needs to fill in the appropriate value.

This function is not part of [HbbTV]. If this function is provided without a complete implementation on the platform side, 
please return SLIM_E_NOTSUPPORTED.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDownloadManager in this case.
\param inout_discInfo pointer to a \ref TOIPFDiscInfoProperty whose \ref OIPFDiscInfoPropertyEnum identifies the property to be retrieved.

\return SLIM_E_OK on success, SLIM_E_GENERIC otherwise, or SLIM_E_NOTSUPPORTED
*/
slim_int OIPFDownloadManager_GetDiscInfoPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, TOIPFDiscInfoProperty *inout_discInfo);
/*! @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* _OIPFPEER_DOWNLOAD_H_ */
