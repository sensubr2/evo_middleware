#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>

extern void HbbTVProgramme_SetValuePeer(slim_int in_duration, slim_int in_starttime,
    slim_char*  in_channelid, slim_char* in_description ,slim_char* in_name);

void HbbTVProgramme_SetValuePeer(slim_int in_duration, slim_int in_starttime,
    slim_char*  in_channelid, slim_char* in_description ,slim_char* in_name)
{
    SLIM_DP(("Peer API call: HbbTVProgramme_SetValuePeer"));
}

#if 0
struct _programme_
{
	slim_char* fId;
	slim_char* fName; /*!< name */
	slim_char* fDescription; /*!< description */
	slim_int fStartTime; /*!< seconds since the epoch, midnight 1/1/1970 */
	slim_int fDuration; /*!< duration in seconds */
	slim_char* fChannelID; /*!< channeld ID, either ccid or ipBroadcastID */
	slim_char* fParentalRatingCollectionId; /*! identifier of the collection of parental ratings for this programme*/
};

SLIM_ROM struct _programme_ _PROGRAMMES_[] =
{
	{SLIM_T("PID:1"), SLIM_T("TVP1"), SLIM_T("DescriptionTVP1"), 412341, 4234,
		SLIM_T("channel1"), SLIM_T("parentalcollection1") },
	{SLIM_T("PID:2"), SLIM_T("ZDF"), SLIM_T("DescriptionZDF"), 9898, 4234,
		SLIM_T("channel2"), SLIM_T("parentalcollection2") },
	{SLIM_T("PID:3"), SLIM_T("ARD"), SLIM_T("DescriptionARD"), 423, 4234,
		SLIM_T("channel3"), SLIM_T("parentalcollection1") },
};

#define PROGRAMME_MAX SLIM_ARRAYSIZE(_PROGRAMMES_)
#endif

slim_int OIPFProgrammeCollection_GetNumProgrammesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	return 0;
}

slim_int OIPFProgrammeCollection_GetProgrammeIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index, OIPFString *out_programmeid)
{
#if 0
	slim_int i = in_index;
	if ((i>=0) && (i<PROGRAMME_MAX))
	{
		*out_programmeid = OIPF_AllocateString(_PROGRAMMES_[i].fId, slim_strlen(_PROGRAMMES_[i].fId));
		return SLIM_E_OK;
	}
    #endif
	return SLIM_E_GENERIC;

}

slim_int OIPFProgramme_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_programmeid, TOIPFProgrammeProperty *inout_property)
{
#if 0
	slim_int i;
	slim_char* pid;
	slim_char* pPropertyProgrammeId;
	slim_bool found = slim_false;

	pPropertyProgrammeId = in_programmeid;
	for(i=0;i<PROGRAMME_MAX; i++)
	{
		pid = _PROGRAMMES_[i].fId;
		if (slim_strcmp(pid, pPropertyProgrammeId) == 0)
		{
			switch(inout_property->fPropertyType)
			{
			case PROGRAMME_PROPERTY_NAME:
				inout_property->fPropertyValue.fName = OIPF_AllocateString(_PROGRAMMES_[i].fName, slim_strlen(_PROGRAMMES_[i].fName));
				found = slim_true;
				break;
			case PROGRAMME_PROPERTY_DESCRIPTION:
				inout_property->fPropertyValue.fDescription = OIPF_AllocateString(_PROGRAMMES_[i].fDescription, slim_strlen(_PROGRAMMES_[i].fDescription));
				found = slim_true;
				break;
			case PROGRAMME_PROPERTY_STARTTIME:
				inout_property->fPropertyValue.fStartTime = _PROGRAMMES_[i].fStartTime;
				found = slim_true;
				break;
			case PROGRAMME_PROPERTY_DURATION:
				inout_property->fPropertyValue.fDuration = _PROGRAMMES_[i].fDuration;
				found = slim_true;
				break;
			case PROGRAMME_PROPERTY_CHANNELID:
				inout_property->fPropertyValue.fChannelID = OIPF_AllocateString(_PROGRAMMES_[i].fChannelID, slim_strlen(_PROGRAMMES_[i].fChannelID));
				found = slim_true;
				break;
			case PROGRAMME_PROPERTY_PARENTALRATINGCOLLECTIONID:
				inout_property->fPropertyValue.fParentalRatingCollectionId = OIPF_AllocateString(_PROGRAMMES_[i].fParentalRatingCollectionId, slim_strlen(_PROGRAMMES_[i].fParentalRatingCollectionId));
				found = slim_true;
				break;
			}
		}
	}
	if (found)
		return SLIM_E_OK;
    #endif
	return SLIM_E_GENERIC;


}
#endif /*SLIM_CONFIG_USE_HBBTV*/
