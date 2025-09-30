#ifndef _OIPFPEER_METADATA_H_
#define _OIPFPEER_METADATA_H_

#include <slim/hbbtv/oipfpeer_types.h>
#include <slim/slim.h>
#include <libwww/dom/slim_dom_ext_private.h>

#ifdef __cplusplus
extern "C"
{
#endif


/*!
	\addtogroup OIPFSearchManagerPeer
	@{
*/

/*! Create a MetadataSearch object that can be used to search the metadata.

Corresponds to the MetadataSearch createSearch( Integer searchTarget ) method of application/oipfSearchManager.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - Search Manager in this case
\param out_id Id of MetadataSearch object
\param in_searchTarget correspond to the searchTarget

\return SLIM_E_OK, or SLIM_E_GENERIC on failure
*/
slim_int OIPFSearchManager_createSearchPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int* out_id ,slim_int in_searchTarget);

/*! The number of days for which guide data is available. A value of -1 means that the amount of guide
	data available is unknown. This information is derived from the start and end attributes of the
	Schedule entry in the Programme Location Table.

  Corresponds to the guideDaysAvailable attribute of application/oipfSearchManager.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param out_days correspond to guideDaysAvailable
	
	  \return SLIM_E_OK, or SLIM_E_GENERIC on failure
*/
slim_int OIPFSearchManager_getGuideDaysAvailablePeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int out_days);

/*! Constrain the search to only include results whose parental rating value is below the
	specified threshold.

  Corresponds to the void addRatingConstraint( ParentalRatingScheme scheme, Integer threshold ) method of MetadataSearch.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_id Id of MetadataSearch object
	\param in_prs correspond to the ParentalRatingScheme
	\param in_threshold correspond to threshold
	
	  \return void
*/
void OIPFMetadataSearch_addRatingConstraintPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id, OIPFString *in_prs,slim_int in_threshold);

/*! Constrain the search to only include results whose parental rating value is below the
threshold currently set by the user.

  Corresponds to the void addCurrentRatingConstraint() method of MetadataSearch.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_id Id of MetadataSearch object
	
	  \return void
*/
void OIPFMetadataSearch_addCurrentRatingConstraintPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id);

/*! Constrain the search to only include results from the specified channel. If a channel
	constraint has already been set, subsequent calls to addChannelConstraint()
	SHALL add the specified channel to the list of channels from which results should be
	returned.

  Corresponds to the void addChannelConstraint( Channel channel ) method of MetadataSearch.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_id Id of MetadataSearch object
	\param in_Ccid channel ID
	
	  \return void
*/
void OIPFMetadataSearch_addChannelConstraintPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id, OIPFString in_Ccid);

/*! Set the order in which results SHOULD be returned. Repeated calls to orderBy()
	allow more complex orderings to be set.

  Corresponds to the void orderBy( String field, Boolean ascending ) method of MetadataSearch.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Application Manager in this case - whose lifecycle is controlled by the channel's AIT
	\param in_id Id of MetadataSearch object
	\param in_field correspond to field
	\param in_ascending correspond to ascending
	
	  \return void
*/
void OIPFMetadataSearch_orderByPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id,OIPFString in_field,slim_bool in_ascending);

/*! Retrieve guide data for a specified number of programmes from a given channel from
	metadata contained in the stream as defined in section 4.1.3 of [META]. Searches
	made using this method will implicitly remove any existing constraints, ordering or
	queries created by prior calls to methods on this object.

  Corresponds to the Boolean findProgrammesFromStream( Channel channel, Integer startTime, Integer count ) method of MetadataSearch.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Application Manager in this case - whose lifecycle is controlled by the channel's AIT
	\param in_id Id of MetadataSearch object
	\param in_Ccid channel ID
	\param in_startTime correspond to startTime
	\param in_count correspond to count
	
	  \return Boolean If findProgrammesFromStream() returns
	  false, results are not available until the notification events have been returned and
	  result.update() has been called. If findProgrammesFromStream() returns true,
	  results are available immediately, and the application need not wait for COMPLETE
	  events or call result.update() to obtain the results.
*/
slim_bool OIPFMetadataSearch_findProgrammesFromStreamPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id,OIPFString in_Ccid,slim_int in_startTime,slim_int in_count);

/*!
	Asks the platform to fill in property information on the MetadataSearch specified by the parameter in_id.
	The MetadataSearch structure is zero initialized, platform only needs to fill relevant values.

	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the OIPF object (SearchManager)
	\param in_id MetadataSearch Id.
	\param inout_property pointer to a \ref TOIPFMetadataSearchProperty that is to be filled, fPropertyType indicates which property value is requested, 
		prepare OIPFString members with \ref OIPF_AllocateString

		\return SLIM_E_OK if info was successfully filled, or SLIM_E_GENERIC on failure
*/
slim_int OIPFMetadataSearch_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id, TOIPFMetadataSearchProperty  *inout_property);

/*!
Asks the platform to set property on the MetadataSearch specified by the parameter in_id.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the OIPF object (SearchManager)
\param in_id MetadataSearch Id.
\param inout_property pointer to a \ref TOIPFMetadataSearchProperty that is with information, fPropertyType indicates which property value is requested to be set, 

\return void
*/
void OIPFMetadataSearch_SetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id, TOIPFMetadataSearchProperty  *inout_property);

/*! Create a metadata query for a specific value in a specific field within the metadata.

  Corresponds to the Query createQuery( String field, Integer comparison, String value ) method of MetadataSearch.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_parentId MetadataSearch Id
	\param in_field correspond to field
	\param in_comparision correspond to comparision
	\param in_value correspond to value
	\param out_id Id of created Query object
	
	  \return SLIM_E_OK, or SLIM_E_GENERIC on failure
*/
slim_int OIPFMetadataSearch_createQueryPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_parentId,OIPFString in_field,slim_int in_comparision,OIPFString in_value,slim_int * out_id);

/*! Create a query based on the logical AND of the predicates represented by the current
	query and the argument query.

  Corresponds to the Query and( Query query ) method of Query.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_id1 id of Query object on which this method is called
	\param in_id2 id of Query given by parameter
	\param out_newId id of query which is to be returned
	
	  \return SLIM_E_OK, or SLIM_E_GENERIC on failure
*/
slim_int OIPFQuery_andQueryPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id1,slim_int in_id2, slim_int* out_newId);

/*! Create a query based on the logical OR of the predicates represented by the current
	query and the argument query.

  Corresponds to the Query or( Query query ) method of Query.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_id1 id of Query object on which this method is called
	\param in_id2 id of Query given by parameter
	\param out_newId id of query which is to be returned
	
	  \return SLIM_E_OK, or SLIM_E_GENERIC on failure
*/
slim_int OIPFQuery_orQueryPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id1,slim_int in_id2, slim_int* out_newId);

/*! Create a new query that is the logical negation of the current query.

  Corresponds to the Query not( Query query ) method of Query.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_id id of Query object on which this method is called
	\param out_newId id of query which is to be returned
	
	  \return SLIM_E_OK, or SLIM_E_GENERIC on failure
*/
slim_int OIPFQuery_notQueryPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id, slim_int *out_newId);
/*!
Asks the platform to fill in property information on the Query specified by the parameter in_id.
The QueryProperty structure is zero initialized, platform only needs to fill relevant values.

	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the OIPF object (SearchManager)
	\param in_id Query Id.
	\param inout_property pointer to a \ref TOIPFQueryProperty that is to be filled, fPropertyType indicates which property value is requested, 
		prepare OIPFString members with \ref OIPF_AllocateString

\return SLIM_E_OK if info was successfully filled, or SLIM_E_GENERIC on failure
*/
slim_int OIPFQuery_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id, TOIPFQueryProperty  *inout_property);

/*!
Asks the platform to fill in property information on the MetadataSearch specified by the parameter in_id.
The SearchResults structure is zero initialized, platform only needs to fill relevant values.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the OIPF object (SearchManager)
\param in_id SearchResults Id.
\param inout_property pointer to a \ref TOIPFSearchResultsProperty that is to be filled, fPropertyType indicates which property value is requested, 
	prepare OIPFString members with \ref OIPF_AllocateString

\return SLIM_E_OK if info was successfully filled, or SLIM_E_GENERIC on failure
*/
slim_int OIPFSearchResults_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id, TOIPFSearchResultsProperty  *inout_property);
/*! Retrieve a subset of the items that match the query.

  Corresponds to the Boolean getResults( Integer offset, Integer count ) method of SearchResults.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_id id of SearchResults object on which this method is called
	\param in_offset correspond to offset parameter
	\param in_count correspond to count parameter
	\param out_result correspond to returned value
	
	  \return void
*/
void OIPFSearchResults_getResultsPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id, slim_int in_offset,slim_int in_count, slim_bool * out_result);
/*! Abort any outstanding request for results. Items currently in the collection SHALL be
	removed

  Corresponds to the void abort() method of SearchResults.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_id id of SearchResults object on which this method is called
	
	  \return void
*/
void OIPFSearchResults_abortPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id);
/*! Update the results available.

  Corresponds to the void update() method of SearchResults.
  
	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the oipf object - Search Manager in this case
	\param in_id id of SearchResults object on which this method is called
	
	  \return void
*/
void OIPFSearchResults_updatePeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance,slim_int in_id);

enum SearchResult_item_type
{
	SEARCHRESULT_ITEM_UNDEFINED,
	SEARCHRESULT_ITEM_PROGRAMMECOLLECTION
};
/*!
Return the item at position index in the collection of currently available results, or
undefined if no item is present at that position.

	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the OIPF object (SearchManager)
	\param in_id SearchResults Id.
	\param out_id id of returned object
	\param out_type type of returned object. Types which are supported are described by enum SearchResult_item_type
	\return SLIM_E_OK if info was successfully filled, or SLIM_E_GENERIC on failure
*/
void OIPFSearchResults_itemPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_int in_id, slim_int * out_id,slim_int * out_type);


/*!
	Asks the platform to fill in property information on the MetadataSearchEvent specified by the parameter in_id.
	The MetadataSearchEvent structure is zero initialized, platform only needs to fill relevant values.

	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the OIPF object (SearchManager)
	\param inout_property pointer to a \ref TOIPFMetadataSearchEventProperty that is to be filled, fPropertyType indicates which property value is requested, 
		prepare OIPFString members with \ref OIPF_AllocateString

		\return SLIM_E_OK if info was successfully filled, or SLIM_E_GENERIC on failure
*/
slim_int OIPFMetadataSearchEvent_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, TOIPFMetadataSearchEventProperty  *inout_property);

/*!
	Asks the platform to fill in property information on the MetadataUpdateEvent specified by the parameter in_id.
	The MetadataUpdateEvent structure is zero initialized, platform only needs to fill relevant values.

	\param in_ctx the global user-specified context object
	\param in_instance pointer to the instance of the OIPF object (SearchManager)
	\param inout_property pointer to a \ref TOIPFMetadataUpdateEventProperty that is to be filled, fPropertyType indicates which property value is requested, 
		prepare OIPFString members with \ref OIPF_AllocateString

		\return SLIM_E_OK if info was successfully filled, or SLIM_E_GENERIC on failure
*/
slim_int OIPFMetadataUpdateEvent_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, TOIPFMetadataUpdateEventProperty  *inout_property);
/*!
@}
*/



#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* _OIPFPEER_CHANNEL_H_ */
