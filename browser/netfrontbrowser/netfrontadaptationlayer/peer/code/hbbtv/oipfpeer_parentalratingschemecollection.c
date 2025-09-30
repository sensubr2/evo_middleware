
#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>

/*TOIPFParentalRatingScheme gschemes[]=
{
		{"BBFC", "Universal, Parental Guidance, Restricted 18, 18, 15, 12, 12A",{"18","BBFC","UK",3,0}},
		{"MPAA", "G, PG, R, NC-17, PG-13",{"PG","MPAA","US",1,0}},
		{"urn:oipf:GermanyFSKCS", "0, 18, 16, 12, 6",{"16","urn:oipf:GermanyFSKCS","GR",2,0}}

};*/


#if 0

struct _parentalrating_
{
	slim_int fLabels;
	slim_char *fName;
	slim_char *fRegion;
	slim_char *fScheme;
	slim_int fValue;
};


struct _parentalratingschemeitem_
{
	slim_char *fIconUri;
	slim_char *fRatingValue;
};

struct _parentalratingscheme_
{
	slim_char *fName;
	slim_int fItemsCount;
	const struct _parentalratingschemeitem_ *fItems;  /* remove const if this becomes dynamic */
	const struct _parentalrating_ *fThreshold; /* remove const if this becomes dynamic */
};

SLIM_ROM struct _parentalrating_ _PARENTALRATINGCOLLECTION1_[] =
{
	{546, SLIM_T("RatingName1"), SLIM_T("Region1"), SLIM_T("Scheme1"), 1} ,
	{767, SLIM_T("RatingName2"), SLIM_T("Region2"), SLIM_T("Scheme1"), 1} ,
	{123, SLIM_T("RatingName3"), SLIM_T("Region3"), SLIM_T("Scheme2"), 1} ,
	{9878, SLIM_T("RatingName4"), SLIM_T("Region4"), SLIM_T("Scheme2"), 1} ,
	{1235, SLIM_T("RatingName5"), SLIM_T("Region5"), SLIM_T("Scheme3"), 1} ,
};

SLIM_ROM struct _parentalrating_ _PARENTALRATINGCOLLECTION2_[] =
{
	{546, SLIM_T("Rating2Name1"), SLIM_T("2Region1"), SLIM_T("Scheme1"), 1} ,
	{767, SLIM_T("Rating2Name2"), SLIM_T("2Region2"), SLIM_T("Scheme1"), 1} ,
	{123, SLIM_T("Rating2Name3"), SLIM_T("2Region3"), SLIM_T("Scheme2"), 1} ,
	{9878, SLIM_T("Rating2Name4"), SLIM_T("2Region4"), SLIM_T("Scheme2"), 1} ,
	{1235, SLIM_T("Rating2Name5"), SLIM_T("2Region5"), SLIM_T("Scheme3"), 1} ,
};

SLIM_ROM struct _parentalratingschemeitem_ _PARENTALRATINGSCHEMEITEMS_[] =
{
	{ SLIM_T("ICONURI1"), SLIM_T("RATINGVALUE1") },
	{ SLIM_T("ICONURI2"), SLIM_T("RATINGVALUE2") },
	{ SLIM_T("ICONURI3"), SLIM_T("RATINGVALUE3") }
};

#define PARENTALRATING_MAX SLIM_ARRAYSIZE(_PARENTALRATINGSCHEMEITEMS_)

SLIM_ROM struct _parentalratingscheme_ _PARENTALRATINGSCHEMES_[] =
{
	{ SLIM_T("SCHEME1"), PARENTALRATING_MAX,
		_PARENTALRATINGSCHEMEITEMS_, &_PARENTALRATINGCOLLECTION2_[3]}
};

#define PARENTALRATINGSCHEME_MAX SLIM_ARRAYSIZE(_PARENTALRATINGSCHEMES_)

#endif

slim_bool OIPFParentalRatingSchemeCollection_VerifyRatingSchemeNamePeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_name)
{
    return slim_false;
}

slim_int OIPFParentalRatingScheme_GetPropertyForNamePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_name, TOIPFParentalRatingSchemeProperty *inout_property)
{
	return SLIM_E_GENERIC;
}

slim_int OIPFParentalRatingScheme_GetValueByKeyForNamePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_name, TOIPFParentalRatingSchemeItemProperty *inout_property)
{
	return SLIM_E_GENERIC;
}

slim_int OIPFParentalRatingCollection_GetNumRatingsForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_id)
{
	return 0;
}

slim_int OIPFParentalRatingCollection_GetRatingForIDIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_int in_index, slim_char* in_id, OIPFString *out_id)
{
	return SLIM_E_GENERIC;
}

slim_int OIPFParentalRating_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_id, TOIPFParentalRatingProperty *inout_property)
{
    return SLIM_E_GENERIC;
}


slim_int OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance)
{
	return 0;

}

slim_int OIPFParentalRatingSchemeCollection_GetRatingSchemeNameForIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_int in_index, OIPFString* out_name)
{
	return SLIM_E_GENERIC;
}
#endif /*SLIM_CONFIG_USE_HBBTV*/
